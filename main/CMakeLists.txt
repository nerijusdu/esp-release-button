
set(requires spi_flash esp_wifi nvs_flash esp_driver_gpio esp_event esp_http_client esp_netif esp-tls esp_http_server esp_lcd esp_timer)
idf_build_get_property(target IDF_TARGET)

if(${target} STREQUAL "linux")
	list(APPEND requires esp_stubs protocol_examples_common)
else()
	list(APPEND requires esp_eth)
endif()
idf_component_register(SRCS "release_button_main.c"
                       PRIV_REQUIRES ${requires}
                       INCLUDE_DIRS ""
										   EMBED_TXTFILES gh_cert.pem)
