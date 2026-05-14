idf_component_register(
    INCLUDE_DIRS
        "include"
    REQUIRES
        freertos
)

target_compile_options(${COMPONENT_LIB} INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>
)
