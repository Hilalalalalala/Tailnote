// Single-request location service. No network identifiers in logs or telemetry.
#include "location.h"
#include "app_config.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_event.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbedtls/platform_util.h"
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <ctype.h>

static atomic_int state;
static atomic_bool conserve;
void scene_save_power(bool active){atomic_store(&conserve,active);}
static int latitude,longitude;
static bool connected_driver;
static atomic_int detected;
int scene_network_count(void){return atomic_load(&detected);}
static esp_netif_t *station;
static bool start_network(void) {
    if(connected_driver)return true;
    esp_err_t res=esp_netif_init();
    if(res!=ESP_OK&&res!=ESP_ERR_INVALID_STATE)return false;
    res=esp_event_loop_create_default();
    if(res!=ESP_OK&&res!=ESP_ERR_INVALID_STATE)return false;
    if(!station)station=esp_netif_create_default_wifi_sta();
    if(!station)return false;
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable=0;
    if(esp_wifi_init(&init)!=ESP_OK)return false;
    if(esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK||esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK){
        esp_wifi_deinit();return false;
    }
    connected_driver=true;
    return true;
}
static bool sync_clock(void){
    if(time(NULL)>1735689600)return true;
    esp_sntp_config_t config=ESP_NETIF_SNTP_DEFAULT_CONFIG("ntp.aliyun.com");
    if(esp_netif_sntp_init(&config)!=ESP_OK)return false;
    esp_err_t result=esp_netif_sntp_sync_wait(pdMS_TO_TICKS(6500));
    esp_netif_sntp_deinit();
    return result==ESP_OK&&time(NULL)>1735689600;
}
static bool field(const char *s,const char *name,double max_val,int *out){
    const char *p=strstr(s,name);
    if(!p)return false;
    p+=strlen(name);
    while(isspace((unsigned char)*p))p++;
    if(*p++!=':')return false;
    char *end=NULL;
    double v=strtod(p,&end);
    if(p==end||!isfinite(v)||fabs(v)>max_val)return false;
    while(isspace((unsigned char)*end))end++;
    if(*end!=','&&*end!='}')return false;
    *out=(int)round(v*100);
    return true;
}
static bool lookup(void){
    const esp_http_client_config_t conf={
        .url="https://ipwho.is/?fields=success,latitude,longitude",
        .crt_bundle_attach=esp_crt_bundle_attach,
        .timeout_ms=6500,.disable_auto_redirect=true,.buffer_size=1536
    };
    esp_http_client_handle_t h=esp_http_client_init(&conf);
    if(!h)return false;
    char text[640]={0}; bool ok=false;
    if(esp_http_client_open(h,0)==ESP_OK){
        if(esp_http_client_fetch_headers(h)>=0&&esp_http_client_get_status_code(h)==200){
            int n=esp_http_client_read_response(h,text,sizeof(text)-1);
            const char *flag=strstr(text,"\"success\"");
            if(flag)flag=strchr(flag,':');
            if(flag){flag++;while(isspace((unsigned char)*flag))flag++;}
            ok=n>0&&n<(int)sizeof(text)-1&&flag&&!strncmp(flag,"true",4)
                &&field(text,"\"latitude\"",90,&latitude)&&field(text,"\"longitude\"",180,&longitude);
        }
        esp_http_client_close(h);
    }
    esp_http_client_cleanup(h);
    mbedtls_platform_zeroize(text,sizeof text);
    return ok;
}
static void scan_task(void *ctx){
    (void)ctx;
    app_config_wifi_t prefs={0};
    wifi_config_t cfg={0};
    LocationStatus result=LOC_CONFIG;
    if(app_config_load_wifi(&prefs)!=ESP_OK){
        // No credentials. Count nearby radios, discard the list, and never join an open AP.
        result=LOC_OFFLINE;
        if(atomic_load(&conserve)||!start_network()||esp_wifi_start()!=ESP_OK)goto finish;
        wifi_scan_config_t passive_scan={.scan_type=WIFI_SCAN_TYPE_PASSIVE};
        uint16_t count=0;
        if(esp_wifi_scan_start(&passive_scan,true)==ESP_OK&&esp_wifi_scan_get_ap_num(&count)==ESP_OK){
            atomic_store(&detected,count);
            result=LOC_CONFIG;
        }
        esp_wifi_clear_ap_list();
        goto stop;
    }
    result=LOC_OFFLINE;
    if(atomic_load(&conserve)||!start_network())goto finish;
    memcpy(cfg.sta.ssid,prefs.ssid,sizeof cfg.sta.ssid);
    memcpy(cfg.sta.password,prefs.password,sizeof cfg.sta.password);
    cfg.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
    cfg.sta.pmf_cfg.capable=true;
    mbedtls_platform_zeroize(&prefs,sizeof prefs);
    if(esp_wifi_set_config(WIFI_IF_STA,&cfg)!=ESP_OK)goto finish;
    mbedtls_platform_zeroize(&cfg,sizeof cfg);
    if(atomic_load(&conserve)||esp_wifi_start()!=ESP_OK)goto finish;
    if(esp_wifi_connect()!=ESP_OK)goto stop;
    // The station driver scans for the provisioned network, keeping the AP list local.
    for(int i=0;i<65&&!atomic_load(&conserve);i++){
        vTaskDelay(pdMS_TO_TICKS(200));
        esp_netif_ip_info_t ip={0}; wifi_ap_record_t ap={0};
        if(esp_wifi_sta_get_ap_info(&ap)==ESP_OK&&esp_netif_get_ip_info(station,&ip)==ESP_OK&&ip.ip.addr){
            result=LOC_ERROR;
            atomic_store(&state,LOC_CLOCK);
            if(atomic_load(&conserve)||!sync_clock()||atomic_load(&conserve))break;
            atomic_store(&state,LOC_REQUEST);
            if(lookup())result=LOC_OK;
            break;
        }
    }
stop:
    esp_wifi_disconnect();
    // Keep RX buffer ownership valid until TCP has drained outstanding traffic.
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_wifi_stop();
finish:
    mbedtls_platform_zeroize(&prefs,sizeof prefs);
    mbedtls_platform_zeroize(&cfg,sizeof cfg);
    if(connected_driver){
        esp_wifi_set_config(WIFI_IF_STA,&cfg);
        // Iris and lwIP may still own RX buffers after leaving the AP.
        // Stop the radio, but keep the initialized driver for the next request.
    }
    atomic_store(&state,result);
    vTaskDelete(NULL);
}
void scene_scan_start(void){
    if(atomic_load(&conserve))return;
    int s=atomic_load(&state);
    if(s==LOC_SEARCH||s==LOC_REQUEST||s==LOC_CLOCK)return;
    latitude=longitude=0;
    atomic_store(&detected,0);
    atomic_store(&state,LOC_SEARCH);
    if(xTaskCreate(scan_task,"scene_scan",10240,NULL,4,NULL)!=pdPASS)atomic_store(&state,LOC_ERROR);
}
LocationStatus scene_scan_poll(int *lat,int *lon){
    int s=atomic_load(&state);
    if(s==LOC_OK){*lat=latitude;*lon=longitude;}
    return (LocationStatus)s;
}

