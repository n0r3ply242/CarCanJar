idf_component_register(
    SRCS "cc_lvgl_port.c"
    INCLUDE_DIRS "include"
    REQUIRES lvgl esp_lcd esp_lcd_touch
    PRIV_REQUIRES esp_timer cc_core)
