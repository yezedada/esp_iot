idf_component_register(
        SRCS
                "src/adc_manager.cpp"
                "src/gpio_manager.cpp"
                "src/pwm_manager.cpp"
        INCLUDE_DIRS
                "include"
        REQUIRES
                common
                driver
                esp_adc
)

target_compile_options(${COMPONENT_LIB} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>
)