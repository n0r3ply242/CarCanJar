idf_component_register(
    SRCS "cc_can.c" "reports.c"
    INCLUDE_DIRS "include"
    REQUIRES cc_core cc_mercedes esp_driver_twai
    PRIV_REQUIRES toca_bsp esp_timer driver esp_partition esp_rom esp_system)
