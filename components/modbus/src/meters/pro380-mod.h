#ifndef MODBUS_METER_PRO380_MOD_H_
#define MODBUS_METER_PRO380_MOD_H_

#include "../energy_meter_modbus_profile.h"

static const energy_meter_modbus_profile_t inepro_pro380_mod = {
    .function = 3,
    .word_order = ENERGY_METER_MODBUS_HIGH_WORD_FIRST,
    .measurements_address = 0x5002,
    .measurements_count = 18,
    .energy_address = 0x600C,
    .voltage_offset = { 0, 2, 4 },
    .current_offset = { 10, 12, 14 },
    .power_offset = 16,
    .power_scale = 1000,
    .energy_scale = 1000,
};

#endif