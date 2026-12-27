// SPDX-License-Identifier: Apache-2.0
#include "tailnote_power.h"
#include "power_guard.h"
#include "bsp/esp_mosaico.h"
#include "driver/i2c_master.h"
#include "esp_sleep.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#if CONFIG_ESP_IRIS_TRANSPORT_USB
#include "tusb.h"
#endif

static const char *TAG = "tailnote_power";
static i2c_master_dev_handle_t gauge;
static PowerGuard state;
static int64_t next_sample;
static bool saved_latch;

static bool attach(void)
{
    if (gauge) return true;
    if (bsp_i2c_init() != ESP_OK) return false;
    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BSP_BATTERY_I2C_ADDR,
        .scl_speed_hz = BSP_BATTERY_I2C_SPEED_HZ,
    };
    return i2c_master_bus_add_device(bsp_i2c_get_handle(), &config, &gauge) == ESP_OK;
}

// BQ27220 standard commands, little endian. Use the BSP-owned shared bus.
// Read only: do not change calibration, unseal the gauge or rewrite its profile.
// Keep I/O errors separate from a valid 0% reading.
static bool read_word(uint8_t cmd, uint16_t *value)
{
    uint8_t bytes[2];
    esp_err_t err = i2c_master_transmit_receive(gauge, &cmd, 1, bytes, 2, 15);
    if (err != ESP_OK) return false;
    *value = (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
    esp_rom_delay_us(100);
    return true;
}

static bool get_sample(PowerSample *out)
{
    uint16_t soc, mv, ma, flags;
    if (!attach() || !read_word(0x08, &mv) || !read_word(0x0a, &flags) ||
        !read_word(0x0c, &ma) || !read_word(0x2c, &soc) || flags == UINT16_MAX) return false;
    *out = (PowerSample){.percent=soc, .mv=mv, .ma=(int16_t)ma, .discharging=(flags & 1) != 0};
#if CONFIG_ESP_IRIS_TRANSPORT_USB
    out->usb = tud_mounted() && !tud_suspended();
#endif
    return true;
}

// Separate from the journal. Only write at cutoff and after stable recovery.
static void persist_latch(bool value)
{
    if (value == saved_latch) return;
    nvs_handle_t h;
    esp_err_t err = nvs_open("tailnote", NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_u8(h, "low_power", value ? 1 : 0);
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    if (err == ESP_OK) saved_latch = value;
    else ESP_LOGW(TAG, "Low battery flag unavailable: %s", esp_err_to_name(err));
}

static void shut_down(void)
{
    persist_latch(true);
    ESP_LOGW(TAG, "Confirmed low charge, requesting power off");
    // One shutdown request only. Never reboot or periodically wake a flat battery.
    esp_err_t err = bsp_power_set_shutdown(true);
    if (err == ESP_OK) vTaskDelay(pdMS_TO_TICKS(400));
    ESP_LOGW(TAG, "Power still present, sleeping without timed wake");
    (void)bsp_power_prepare_sleep();
    (void)esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_deep_sleep_start();
}

static bool sample_now(bool boot)
{
    const PowerGuard old = state;
    PowerSample reading;
    power_feed(&state, get_sample(&reading) ? &reading : NULL);
    if (boot || old.valid != state.valid || old.charging != state.charging ||
        old.eco != state.eco || old.saying_goodnight != state.saying_goodnight) {
        if (state.valid) ESP_LOGI(TAG, "Gauge %d%%, %d mV, %d mA, USB host %d, eco %d",
                                 state.percent, reading.mv, reading.ma, reading.usb, state.eco);
        else ESP_LOGW(TAG, "Battery unavailable, skipping cutoff");
    }
    if (!state.latched && state.recovery_count >= 3 && old.latched) persist_latch(false);
    if (state.saying_goodnight && (boot || state.low_count >= 4)) shut_down();
    // A final fresh sample after the farewell lets plugging in cancel shutdown.
    int ms = state.saying_goodnight ? 1800 : !state.valid ? 3000 :
             state.percent <= TN_WARN || state.latched ? 1000 : 5000;
    next_sample = esp_timer_get_time() + (int64_t)ms * 1000;
    return old.eco != state.eco || old.saying_goodnight != state.saying_goodnight ||
           ((state.percent <= TN_BADGE || old.percent <= TN_BADGE) &&
            (old.valid != state.valid || old.charging != state.charging ||
             old.percent != state.percent));
}

void tailnote_power_boot(void)
{
    nvs_handle_t h;
    if (nvs_open("tailnote", NVS_READONLY, &h) == ESP_OK) {
        uint8_t flag = 0;
        if (nvs_get_u8(h, "low_power", &flag) == ESP_OK) state.latched = saved_latch = flag == 1;
        nvs_close(h);
    }
    // No OLED image, sprite load or application Wi-Fi before this check.
    if (bsp_power_init() != ESP_OK || bsp_power_set_vcc_3v3(true) != ESP_OK) {
        ESP_LOGW(TAG, "Power rail unavailable at startup");
        return;
    }
    for (int i = 0; i < 3; ++i) {
        if (i) vTaskDelay(pdMS_TO_TICKS(550));
        sample_now(true);
        if (state.valid && !state.low_count) break;
    }
}

const PowerGuard *power_board_state(void) { return &state; }

bool power_board_poll(void)
{
    return esp_timer_get_time() >= next_sample && sample_now(false);
}
