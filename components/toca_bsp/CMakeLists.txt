idf_component_register(
    SRCS "src/toca_bsp.c" "src/toca_sd.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_lcd esp_lcd_touch driver sdmmc fatfs
    PRIV_REQUIRES esp_lcd_touch_gt911 esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_sdspi)
