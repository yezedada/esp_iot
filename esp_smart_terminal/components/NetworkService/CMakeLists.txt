idf_component_register(
        SRCS
                "src/wifi_sta.cpp"
                "src/mqtt_client.cpp"
        INCLUDE_DIRS
                "include"
        REQUIRES
                common
                esp_wifi
                spiffs
                freertos
                lwip
                json
                mqtt
)

target_compile_options(${COMPONENT_LIB} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>
)