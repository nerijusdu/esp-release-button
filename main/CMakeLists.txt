idf_component_register(SRCS "release_button_main.c"
                       PRIV_REQUIRES spi_flash esp_wifi nvs_flash esp_driver_gpio
                       INCLUDE_DIRS "")
