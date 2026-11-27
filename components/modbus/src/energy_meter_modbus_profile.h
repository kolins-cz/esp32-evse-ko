#ifndef ENERGY_METER_MODBUS_PROFILE_H_
#define ENERGY_METER_MODBUS_PROFILE_H_

#include <stddef.h>

#include "board_config.h"
#include "energy_meter.h"

#define ENERGY_METER_MODBUS_MAX_REGISTERS 125

typedef enum {
    ENERGY_METER_MODBUS_HIGH_WORD_FIRST,
    ENERGY_METER_MODBUS_LOW_WORD_FIRST
} energy_meter_modbus_word_order_t;

typedef struct {
    uint8_t function;
    energy_meter_modbus_word_order_t word_order;
    uint16_t measurements_address;
    uint16_t measurements_count;
    uint16_t energy_address;
    uint16_t voltage_offset[3];
    uint16_t current_offset[3];
    uint16_t power_offset;
    double power_scale;
    double energy_scale;
} energy_meter_modbus_profile_t;

const energy_meter_modbus_profile_t* energy_meter_modbus_profile_get(board_cfg_energy_meter_model_t model);
bool energy_meter_modbus_profile_valid(const energy_meter_modbus_profile_t* profile);
void energy_meter_modbus_request(uint8_t address, uint8_t function, uint16_t reg, uint16_t count, uint8_t request[8]);
bool energy_meter_modbus_response(const uint8_t* response, size_t length, uint8_t address, uint8_t function, uint16_t count);
bool energy_meter_modbus_decode(const energy_meter_modbus_profile_t* profile,
                                const uint8_t* measurements,
                                size_t measurements_length,
                                const uint8_t* energy,
                                size_t energy_length,
                                energy_meter_reading_t* reading);

#endif