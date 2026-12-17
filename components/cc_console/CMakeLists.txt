idf_component_register(
    SRCS "cc_console.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES console cc_can cc_storage cc_core esp_driver_usb_serial_jtag)
