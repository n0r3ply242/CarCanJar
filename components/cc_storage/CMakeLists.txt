idf_component_register(
    SRCS "cc_storage.c"
    INCLUDE_DIRS "include"
    REQUIRES cc_core
    PRIV_REQUIRES toca_bsp cc_can fatfs esp_timer vfs)
