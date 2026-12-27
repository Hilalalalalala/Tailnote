#pragma once
#ifdef ESP_PLATFORM
#include <stdbool.h>
void scene_save_power(bool active);
#endif
typedef enum {LOC_IDLE,LOC_SEARCH,LOC_CLOCK,LOC_REQUEST,LOC_OK,LOC_CONFIG,LOC_OFFLINE,LOC_ERROR} LocationStatus;
#if defined(ESP_PLATFORM) || defined(TAILNOTE_TEST_LOCATION)
int scene_network_count(void);
void scene_scan_start(void);
LocationStatus scene_scan_poll(int *lat,int *lon);
#else
static inline int scene_network_count(void){return 0;}
static inline void scene_scan_start(void){}
static inline LocationStatus scene_scan_poll(int *lat,int *lon){(void)lat;(void)lon;return LOC_OFFLINE;}
#endif

