idf_component_register(
    SRCS "cc_can.c"
    INCLUDE_DIRS "include"
    REQUIRES cc_core esp_driver_twai
    PRIV_REQUIRES toca_bsp esp_timer driver)
