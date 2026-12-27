idf_component_register(
    SRCS "sender.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_event esp_http_client esp_hw_support
                  esp_netif esp_wifi freertos json mbedtls nvs_flash
)
