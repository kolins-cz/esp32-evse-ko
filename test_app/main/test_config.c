#include <soc/uart_pins.h>
#include <sys/stat.h>
#include <unity.h>
#include <unity_fixture.h>

#include "board_config.h"
#include "board_config_parser.h"

#define BOARD_YAML "/usr/board.yaml"

#ifdef CONFIG_IDF_TARGET_ESP32
#define DEVICE_NANE       "ESP32 minimal EVSE"
#define PILOT_GPIO        33
#define PILOT_ADC_CHANNEL 7
#define AC_RELAY_GPIO     32
#define OTA_CHANNEL_PATH  "https://dzurikmiroslav.github.io/esp32-evse/ota/stable/esp32.json"
#endif /* CONFIG_IDF_TARGET_ESP32 */

#ifdef CONFIG_IDF_TARGET_ESP32S2
#define DEVICE_NANE       "ESP32-S2 minimal EVSE"
#define PILOT_GPIO        6
#define PILOT_ADC_CHANNEL 3
#define AC_RELAY_GPIO     5
#define OTA_CHANNEL_PATH  "https://dzurikmiroslav.github.io/esp32-evse/ota/stable/esp32s2.json"
#endif /* CONFIG_IDF_TARGET_ESP32S2 */

#ifdef CONFIG_IDF_TARGET_ESP32S3
#define DEVICE_NANE       "ESP32-S3 minimal EVSE"
#define PILOT_GPIO        6
#define PILOT_ADC_CHANNEL 3
#define AC_RELAY_GPIO     5
#define OTA_CHANNEL_PATH  "https://dzurikmiroslav.github.io/esp32-evse/ota/stable/esp32s3.json"
#endif /* CONFIG_IDF_TARGET_ESP32S3 */

extern const char board_yaml_start[] asm("_binary_board_yaml_start");
extern const char board_yaml_end[] asm("_binary_board_yaml_end");

TEST_GROUP(config);

TEST_SETUP(config)
{}

TEST_TEAR_DOWN(config)
{}

TEST(config, minimal)
{
    remove(BOARD_YAML);

    board_config_load(false);

    TEST_ASSERT_EQUAL_STRING(DEVICE_NANE, board_config.device_name);

    TEST_ASSERT_EQUAL(-1, board_config.leds.charging_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.leds.error_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.leds.wifi_gpio);
    TEST_ASSERT_EQUAL(0, board_config.button.gpio);

    TEST_ASSERT_EQUAL(PILOT_GPIO, board_config.pilot.gpio);
    TEST_ASSERT_EQUAL(PILOT_ADC_CHANNEL, board_config.pilot.adc_channel);
    TEST_ASSERT_EQUAL(2410, board_config.pilot.levels[0]);
    TEST_ASSERT_EQUAL(2104, board_config.pilot.levels[1]);
    TEST_ASSERT_EQUAL(1797, board_config.pilot.levels[2]);
    TEST_ASSERT_EQUAL(1491, board_config.pilot.levels[3]);
    TEST_ASSERT_EQUAL(265, board_config.pilot.levels[4]);

    TEST_ASSERT_EQUAL(AC_RELAY_GPIO, board_config.ac_relay.gpios[BOARD_CFG_AC_RELAY_GPIO_L1]);
    TEST_ASSERT_EQUAL(-1, board_config.ac_relay.gpios[BOARD_CFG_AC_RELAY_GPIO_L2_L3]);

    TEST_ASSERT_EQUAL(-1, board_config.socket_lock.gpios[BOARD_CFG_SOCKET_LOCK_GPIO_A]);
    TEST_ASSERT_EQUAL(-1, board_config.socket_lock.gpios[BOARD_CFG_SOCKET_LOCK_GPIO_B]);
    TEST_ASSERT_EQUAL(-1, board_config.socket_lock.detection_gpio);
    TEST_ASSERT_EQUAL(0, board_config.socket_lock.detection_delay);
    TEST_ASSERT_EQUAL(0, board_config.socket_lock.min_break_time);
    TEST_ASSERT_EQUAL(BOARD_CFG_SOCKET_LOCK_TYPE_MOTOR, board_config.socket_lock.type);

    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.cur_adc_channel[0]);
    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.cur_adc_channel[1]);
    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.cur_adc_channel[2]);
    TEST_ASSERT_EQUAL_FLOAT(0, board_config.energy_meter.cur_scale);
    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.vlt_adc_channel[0]);
    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.vlt_adc_channel[1]);
    TEST_ASSERT_EQUAL(-1, board_config.energy_meter.vlt_adc_channel[2]);
    TEST_ASSERT_EQUAL_FLOAT(0, board_config.energy_meter.vlt_scale);

    TEST_ASSERT_EQUAL(-1, board_config.rcm.gpio);
    TEST_ASSERT_EQUAL(-1, board_config.rcm.test_gpio);

    TEST_ASSERT_EQUAL(-1, board_config.aux.inputs[0].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.inputs[1].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.inputs[2].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.inputs[3].gpio);

    TEST_ASSERT_EQUAL(-1, board_config.aux.outputs[0].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.outputs[1].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.outputs[2].gpio);
    TEST_ASSERT_EQUAL(-1, board_config.aux.outputs[3].gpio);

    TEST_ASSERT_EQUAL(-1, board_config.aux.analog_inputs[0].adc_channel);
    TEST_ASSERT_EQUAL(-1, board_config.aux.analog_inputs[1].adc_channel);

    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_NONE, board_config.serials[0].type);  // because CONFIG_ESP_CONSOLE_UART
    TEST_ASSERT_EQUAL_STRING("UART via USB", board_config.serials[0].name);
    TEST_ASSERT_EQUAL(U0RXD_GPIO_NUM, board_config.serials[0].rxd_gpio);
    TEST_ASSERT_EQUAL(U0TXD_GPIO_NUM, board_config.serials[0].txd_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.serials[0].rts_gpio);

    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_NONE, board_config.serials[1].type);
    TEST_ASSERT_EQUAL(-1, board_config.serials[1].rxd_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.serials[1].txd_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.serials[1].rts_gpio);

#if BOARD_CFG_SERIAL_COUNT > 2
    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_NONE, board_config.serials[2].type);
    TEST_ASSERT_EQUAL(-1, board_config.serials[2].rxd_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.serials[2].txd_gpio);
    TEST_ASSERT_EQUAL(-1, board_config.serials[2].rts_gpio);
#endif /* BOARD_CFG_SERIAL_COUNT */

    TEST_ASSERT_EQUAL(-1, board_config.onewire.gpio);
    TEST_ASSERT_FALSE(board_config.onewire.temp_sensor);

    TEST_ASSERT_EQUAL_STRING("stable", board_config.ota.channels[0].name);
    TEST_ASSERT_EQUAL_STRING(OTA_CHANNEL_PATH, board_config.ota.channels[0].path);
}

TEST(config, custom)
{
    const char* file_name = "/usr/board1.yaml";

    FILE* config_file = fopen(file_name, "w");
    fwrite(board_yaml_start, sizeof(char), board_yaml_end - board_yaml_start, config_file);

    config_file = freopen(file_name, "r", config_file);

    board_cfg_t config;
    esp_err_t ret = board_config_parse_file(config_file, &config);
    fclose(config_file);

    TEST_ASSERT_EQUAL(ret, ESP_OK);

    TEST_ASSERT_EQUAL_STRING("test", config.device_name);
    TEST_ASSERT_EQUAL(1, config.leds.charging_gpio);
    TEST_ASSERT_EQUAL(2, config.leds.error_gpio);
    TEST_ASSERT_EQUAL(3, config.leds.wifi_gpio);
    TEST_ASSERT_EQUAL(4, config.button.gpio);

    TEST_ASSERT_EQUAL(28, config.pilot.gpio);
    TEST_ASSERT_EQUAL(1, config.pilot.adc_channel);
    TEST_ASSERT_EQUAL(110, config.pilot.levels[0]);
    TEST_ASSERT_EQUAL(120, config.pilot.levels[1]);
    TEST_ASSERT_EQUAL(130, config.pilot.levels[2]);
    TEST_ASSERT_EQUAL(140, config.pilot.levels[3]);
    TEST_ASSERT_EQUAL(150, config.pilot.levels[4]);

    TEST_ASSERT_EQUAL(11, config.ac_relay.gpios[BOARD_CFG_AC_RELAY_GPIO_L1]);
    TEST_ASSERT_EQUAL(12, config.ac_relay.gpios[BOARD_CFG_AC_RELAY_GPIO_L2_L3]);

    TEST_ASSERT_EQUAL(27, config.socket_lock.gpios[BOARD_CFG_SOCKET_LOCK_GPIO_A]);
    TEST_ASSERT_EQUAL(28, config.socket_lock.gpios[BOARD_CFG_SOCKET_LOCK_GPIO_B]);
    TEST_ASSERT_EQUAL(29, config.socket_lock.detection_gpio);
    TEST_ASSERT_EQUAL(1500, config.socket_lock.detection_delay);
    TEST_ASSERT_EQUAL(3000, config.socket_lock.min_break_time);
    TEST_ASSERT_EQUAL(BOARD_CFG_SOCKET_LOCK_TYPE_ELECTROMAGNET, config.socket_lock.type);

    TEST_ASSERT_EQUAL(7, config.energy_meter.cur_adc_channel[0]);
    TEST_ASSERT_EQUAL(8, config.energy_meter.cur_adc_channel[1]);
    TEST_ASSERT_EQUAL(9, config.energy_meter.cur_adc_channel[2]);
    TEST_ASSERT_EQUAL_FLOAT(0.8, config.energy_meter.cur_scale);
    TEST_ASSERT_EQUAL(10, config.energy_meter.vlt_adc_channel[0]);
    TEST_ASSERT_EQUAL(11, config.energy_meter.vlt_adc_channel[1]);
    TEST_ASSERT_EQUAL(12, config.energy_meter.vlt_adc_channel[2]);
    TEST_ASSERT_EQUAL_FLOAT(0.9, config.energy_meter.vlt_scale);

    TEST_ASSERT_EQUAL(30, config.rcm.gpio);
    TEST_ASSERT_EQUAL(31, config.rcm.test_gpio);

    TEST_ASSERT_EQUAL(21, config.aux.inputs[0].gpio);
    TEST_ASSERT_EQUAL_STRING("IN1", config.aux.inputs[0].name);
    TEST_ASSERT_EQUAL(22, config.aux.inputs[1].gpio);
    TEST_ASSERT_EQUAL_STRING("IN2", config.aux.inputs[1].name);
    TEST_ASSERT_EQUAL(-1, config.aux.inputs[2].gpio);
    TEST_ASSERT_EQUAL(-1, config.aux.inputs[3].gpio);

    TEST_ASSERT_EQUAL(23, config.aux.outputs[0].gpio);
    TEST_ASSERT_EQUAL_STRING("OUT1", config.aux.outputs[0].name);
    TEST_ASSERT_EQUAL(-1, config.aux.outputs[1].gpio);
    TEST_ASSERT_EQUAL(-1, config.aux.outputs[2].gpio);
    TEST_ASSERT_EQUAL(-1, config.aux.outputs[3].gpio);

    TEST_ASSERT_EQUAL(2, config.aux.analog_inputs[0].adc_channel);
    TEST_ASSERT_EQUAL_STRING("AIN1", config.aux.analog_inputs[0].name);
    TEST_ASSERT_EQUAL(3, config.aux.analog_inputs[1].adc_channel);
    TEST_ASSERT_EQUAL_STRING("AIN2", config.aux.analog_inputs[1].name);

    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_UART, config.serials[0].type);
    TEST_ASSERT_EQUAL_STRING("UART via USB", config.serials[0].name);
    TEST_ASSERT_EQUAL(3, config.serials[0].rxd_gpio);
    TEST_ASSERT_EQUAL(1, config.serials[0].txd_gpio);
    TEST_ASSERT_EQUAL(-1, config.serials[0].rts_gpio);

    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_RS485, config.serials[1].type);
    TEST_ASSERT_EQUAL_STRING("RS485", config.serials[1].name);
    TEST_ASSERT_EQUAL(32, config.serials[1].rxd_gpio);
    TEST_ASSERT_EQUAL(25, config.serials[1].txd_gpio);
    TEST_ASSERT_EQUAL(33, config.serials[1].rts_gpio);

#if BOARD_CFG_SERIAL_COUNT > 2
    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_TYPE_NONE, config.serials[2].type);
    TEST_ASSERT_EQUAL(-1, config.serials[2].rxd_gpio);
    TEST_ASSERT_EQUAL(-1, config.serials[2].txd_gpio);
    TEST_ASSERT_EQUAL(-1, config.serials[2].rts_gpio);
#endif /* BOARD_CFG_SERIAL_COUNT */

    TEST_ASSERT_EQUAL(16, config.onewire.gpio);
    TEST_ASSERT_TRUE(config.onewire.temp_sensor);

    TEST_ASSERT_EQUAL_STRING("stable", config.ota.channels[0].name);
    TEST_ASSERT_EQUAL_STRING("https://dzurikmiroslav.github.io/esp32-evse/ota/stable/esp32.json", config.ota.channels[0].path);

    TEST_ASSERT_EQUAL_STRING("testing", config.ota.channels[1].name);
    TEST_ASSERT_EQUAL_STRING("https://dzurikmiroslav.github.io/esp32-evse/ota/testing/esp32.json", config.ota.channels[1].path);
}

static esp_err_t parse_meter_config(const char* yaml, board_cfg_t* config)
{
    FILE* file = fopen("/usr/meter.yaml", "w+");
    TEST_ASSERT_NOT_NULL(file);
    fputs("serials:\n  - type: uart\n  - type: rs485\n    rxdGpio: 32\n    txdGpio: 25\n    rtsGpio: 33\n", file);
    fputs(yaml, file);
    rewind(file);
    esp_err_t result = board_config_parse_file(file, config);
    fclose(file);
    remove("/usr/meter.yaml");
    return result;
}

TEST(config, external_meter)
{
    board_cfg_t config;
    TEST_ASSERT_EQUAL(ESP_OK,
                      parse_meter_config("energyMeter:\n"
                                         "  external:\n"
                                         "    model: inepro-pro380-mod\n"
                                         "    serialPort: 1\n"
                                         "    address: 42\n"
                                         "serials:\n"
                                         "  - type: uart\n"
                                         "  - type: rs485\n"
                                         "    rxdGpio: 32\n"
                                         "    txdGpio: 25\n"
                                         "    rtsGpio: 33\n",
                                         &config));
    TEST_ASSERT_TRUE(board_cfg_is_energy_meter_external(config));
    TEST_ASSERT_FALSE(board_cfg_is_energy_meter_cur(config));
    TEST_ASSERT_EQUAL(BOARD_CFG_ENERGY_METER_MODEL_INEPRO_PRO380_MOD, config.energy_meter.external.model);
    TEST_ASSERT_EQUAL(1, config.energy_meter.external.serial_port);
    TEST_ASSERT_EQUAL(42, config.energy_meter.external.address);
    TEST_ASSERT_EQUAL(9600, config.energy_meter.external.baud_rate);
    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_PARITY_EVEN, config.energy_meter.external.parity);
    TEST_ASSERT_EQUAL(1000, config.energy_meter.external.poll_interval);
    TEST_ASSERT_EQUAL(300, config.energy_meter.external.response_timeout);
    TEST_ASSERT_EQUAL(5000, config.energy_meter.external.stale_timeout);
}

TEST(config, external_meter_ignored)
{
    // every case is a complete block with exactly one defect that makes the meter unusable
    const char* unusable[] = { "energyMeter:\n  external:\n    model: unknown\n    serialPort: 1\n    address: 1\n",
                               "energyMeter:\n  external:\n    serialPort: 1\n    address: 1\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    address: 1\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 0\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 248\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 257\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 1junk\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: -1\n    address: 1\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 0\n    address: 1\n",
                               "energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 1\n    pollInterval: 10000\n",
                               "energyMeter:\n  external: {}\n" };
    board_cfg_t config;
    for (size_t index = 0; index < sizeof(unusable) / sizeof(unusable[0]); index++) {
        TEST_ASSERT_EQUAL(ESP_OK, parse_meter_config(unusable[index], &config));
        TEST_ASSERT_FALSE(board_cfg_is_energy_meter_external(config));
    }

    // an unusable external block leaves the internal meter alone
    TEST_ASSERT_EQUAL(ESP_OK, parse_meter_config("energyMeter:\n  current:\n    adcChannels: [7]\n  external:\n    model: inepro-pro380-mod\n    address: 1\n", &config));
    TEST_ASSERT_FALSE(board_cfg_is_energy_meter_external(config));
    TEST_ASSERT_TRUE(board_cfg_is_energy_meter_cur(config));
}

TEST(config, external_meter_lenient)
{
    board_cfg_t config;

    // bad optional values and unknown keys keep the defaults
    TEST_ASSERT_EQUAL(ESP_OK,
                      parse_meter_config("energyMeter:\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 1\n"
                                         "    parity: invalid\n    pollInterval: 50\n    unexpected: 1\n",
                                         &config));
    TEST_ASSERT_TRUE(board_cfg_is_energy_meter_external(config));
    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_PARITY_EVEN, config.energy_meter.external.parity);
    TEST_ASSERT_EQUAL(1000, config.energy_meter.external.poll_interval);

    // a usable external meter replaces the internal one
    TEST_ASSERT_EQUAL(
        ESP_OK, parse_meter_config("energyMeter:\n  current:\n    adcChannels: [7]\n  external:\n    model: inepro-pro380-mod\n    serialPort: 1\n    address: 1\n", &config));
    TEST_ASSERT_TRUE(board_cfg_is_energy_meter_external(config));
    TEST_ASSERT_FALSE(board_cfg_is_energy_meter_cur(config));
}

TEST(config, external_meter_settings)
{
    board_cfg_t config;
    TEST_ASSERT_EQUAL(ESP_OK,
                      parse_meter_config("energyMeter:\n  external:\n"
                                         "    model: inepro-pro380-mod\n    serialPort: 1\n    address: 247\n"
                                         "    baudRate: 19200\n    parity: none\n    pollInterval: 500\n"
                                         "    responseTimeout: 200\n    staleTimeout: 3000\n",
                                         &config));
    TEST_ASSERT_EQUAL(247, config.energy_meter.external.address);
    TEST_ASSERT_EQUAL(19200, config.energy_meter.external.baud_rate);
    TEST_ASSERT_EQUAL(BOARD_CFG_SERIAL_PARITY_NONE, config.energy_meter.external.parity);
    TEST_ASSERT_EQUAL(500, config.energy_meter.external.poll_interval);
    TEST_ASSERT_EQUAL(200, config.energy_meter.external.response_timeout);
    TEST_ASSERT_EQUAL(3000, config.energy_meter.external.stale_timeout);
}

TEST_GROUP_RUNNER(config)
{
    RUN_TEST_CASE(config, custom);
    RUN_TEST_CASE(config, minimal);
    RUN_TEST_CASE(config, external_meter);
    RUN_TEST_CASE(config, external_meter_ignored);
    RUN_TEST_CASE(config, external_meter_lenient);
    RUN_TEST_CASE(config, external_meter_settings);
}