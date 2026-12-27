idf_component_register(SRCS "app_hello.c" "location.c" "power_board.c"
    INCLUDE_DIRS "include"
    EMBED_FILES "pictures.bin" PRIV_REQUIRES esp-mosaico-bsp esp_driver_i2c esp_tinyusb esp_hw_support esp_rom nvs_flash app_config esp_http_client esp_wifi esp_netif esp_event esp_timer lwip mbedtls REQUIRES esp-gsp)
include("${MOSAICO_UTILS_ROOT}/mosaico-tools/cmake/gsp_bundle.cmake")
mosaico_gsp_add_ui_bundle(${COMPONENT_LIB} "ui/main.json")


# Optional one-time scene lookup, enabled only for a requested local deployment.
if("$ENV{TAILNOTE_SCAN_ONCE}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TAILNOTE_SCAN_ONCE=1)
endif()

# Disabled for normal builds. Used only for a requested reset of local test records.
if("$ENV{TAILNOTE_CLEAR_TEST_ONCE}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TAILNOTE_CLEAR_TEST_ONCE=1)
endif()
