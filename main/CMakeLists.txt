idf_component_register(SRC_DIRS          "."
                       PRIV_INCLUDE_DIRS  "." "${ESP_MATTER_PATH}/examples/common/utils")

target_compile_options(${COMPONENT_LIB} PRIVATE "-DCHIP_HAVE_CONFIG_H")

# Device identity shown in Matter controllers. CHANGE ME for every new device.
idf_build_set_property(COMPILE_DEFINITIONS "-DCHIP_DEVICE_CONFIG_DEVICE_VENDOR_NAME=\"ChaikaMatter\"" APPEND)
idf_build_set_property(COMPILE_DEFINITIONS "-DCHIP_DEVICE_CONFIG_DEVICE_PRODUCT_NAME=\"Template_Light\"" APPEND)
