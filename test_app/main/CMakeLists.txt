list(APPEND EXTRA_COMPONENT_DIRS "../mocks")

set(embed_files
    "script.lua"
    "params.yaml"
    "board.yaml")

file(GLOB test_sources "*.c")
list(APPEND test_sources "../../components/modbus/src/energy_meter_modbus_profile.c")
list(APPEND test_sources "../../components/peripherals/src/energy_meter_external.c")

idf_component_register(SRCS "${test_sources}"
                    INCLUDE_DIRS "."
                    PRIV_INCLUDE_DIRS "../mocks/peripherals/include" "../../components/script/src"  "../../components/config/src" "../../components/modbus/src" "../../components/peripherals/src"
                    EMBED_FILES "${embed_files}"
                    REQUIRES cmock evse script config
                    PRIV_REQUIRES nvs_flash esp_netif esp_wifi littlefs vfs cjson mqtt lua
                    WHOLE_ARCHIVE)