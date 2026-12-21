idf_component_register(
    SRCS "main.c" "cc_hal_esp.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES toca_bsp cc_lvgl_port cc_can cc_storage cc_console cc_core cc_ui
                  nvs_flash lwip driver esp_timer spi_flash lvgl)
