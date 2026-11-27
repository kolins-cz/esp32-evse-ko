#include "energy_meter_modbus.h"

#include <driver/uart.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <string.h>

#include "board_config.h"
#include "energy_meter.h"
#include "energy_meter_modbus_profile.h"

#define RESPONSE_SIZE (5 + 2 * ENERGY_METER_MODBUS_MAX_REGISTERS)
#define TURNAROUND_MS 100

static const char* TAG = "energy_meter_modbus";

static const char* exception_reason(uint8_t code)
{
    switch (code) {
    case 1:
        return "exception 1 (illegal function)";
    case 2:
        return "exception 2 (illegal data address)";
    case 3:
        return "exception 3 (illegal data value)";
    default:
        return "exception response";
    }
}

// returns NULL on success, otherwise the failure reason
static const char* read_registers(uart_port_t port, uint8_t function, uint16_t reg, uint16_t count, uint8_t* data)
{
    const board_cfg_external_energy_meter_t* config = &board_config.energy_meter.external;
    uint8_t request[8];
    uint8_t response[RESPONSE_SIZE];
    energy_meter_modbus_request(config->address, function, reg, count, request);

    if (uart_flush_input(port) != ESP_OK) return "UART error";
    if (uart_write_bytes(port, request, sizeof(request)) != sizeof(request)) return "UART error";
    if (uart_wait_tx_done(port, pdMS_TO_TICKS(config->response_timeout)) != ESP_OK) return "UART error";

    int64_t deadline = esp_timer_get_time() + (int64_t)config->response_timeout * 1000;
    size_t received = 0;
    size_t expected = 3;
    while (received < expected) {
        int64_t remaining_ms = (deadline - esp_timer_get_time()) / 1000;
        if (remaining_ms <= 0) return received ? "incomplete response" : "no response";
        TickType_t timeout = pdMS_TO_TICKS(remaining_ms);
        if (!timeout) timeout = 1;
        int length = uart_read_bytes(port, response + received, expected - received, timeout);
        if (length <= 0) return received ? "incomplete response" : "no response";
        received += length;
        if (received == 3) {
            if (response[0] != config->address) return "unexpected response";
            if (response[1] == (function | 0x80))
                expected = 5;
            else if (response[1] == function && response[2] == 2 * count)
                expected = 5 + 2 * count;
            else
                return "unexpected response";
            if (expected > sizeof(response)) return "unexpected response";
        }
    }

    if (response[1] != function) return exception_reason(response[2]);
    if (!energy_meter_modbus_response(response, received, config->address, function, count)) return "bad CRC";
    memcpy(data, response + 3, 2 * count);
    return NULL;
}

static void energy_meter_modbus_task(void* parameter)
{
    uart_port_t port = (uart_port_t)(intptr_t)parameter;
    const board_cfg_external_energy_meter_t* config = &board_config.energy_meter.external;
    const energy_meter_modbus_profile_t* profile = energy_meter_modbus_profile_get(config->model);
    uint8_t measurements[RESPONSE_SIZE - 5];
    uint8_t energy[4];
    const char* previous_failure = "not polled";

    while (true) {
        const char* failure = read_registers(port, profile->function, profile->measurements_address, profile->measurements_count, measurements);
        vTaskDelay(pdMS_TO_TICKS(TURNAROUND_MS));
        if (!failure) failure = read_registers(port, profile->function, profile->energy_address, 2, energy);
        energy_meter_reading_t reading;
        if (!failure && !energy_meter_modbus_decode(profile, measurements, 2 * profile->measurements_count, energy, sizeof(energy), &reading)) {
            failure = "values out of range";
        }
        if (!failure) {
            energy_meter_update_external(&reading);
            if (previous_failure) ESP_LOGI(TAG, "Meter responding on UART%d, address %u", port, config->address);
        } else if (!previous_failure || strcmp(failure, previous_failure)) {
            ESP_LOGW(TAG, "Meter poll failed on UART%d, address %u: %s", port, config->address, failure);
        }
        previous_failure = failure;
        vTaskDelay(pdMS_TO_TICKS(config->poll_interval));
    }
}

TaskHandle_t energy_meter_modbus_start(int port)
{
    if (!energy_meter_modbus_profile_valid(energy_meter_modbus_profile_get(board_config.energy_meter.external.model))) return NULL;
    TaskHandle_t task = NULL;
    if (xTaskCreate(energy_meter_modbus_task, "energy_meter_rtu", 4096, (void*)(intptr_t)port, 5, &task) != pdPASS) return NULL;
    return task;
}

void energy_meter_modbus_stop(TaskHandle_t task)
{
    vTaskDelete(task);
}