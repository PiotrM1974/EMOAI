idf_component_register(SRCS "main.cpp" "app_runtime.cpp" "audio_io.cpp" "device_config.cpp" "realtime.cpp" "setup_screen.cpp" "screen_orientation.cpp" "weather.cpp" "news.cpp" "weather_polish_16.c" INCLUDE_DIRS "."
    REQUIRES app_bsp port_bsp pmicpower codec_board esp_timer esp_wifi esp_event nvs_flash esp_netif esp_http_server esp_http_client tcp_transport json mbedtls)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
