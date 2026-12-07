idf_component_register(
    SRCS "blip.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_netif nvs_flash esp_timer esp_event esp_hw_support
)
