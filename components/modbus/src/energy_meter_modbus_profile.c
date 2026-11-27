#include "energy_meter_modbus_profile.h"

#include <math.h>
#include <string.h>

#include "meters/pro380-mod.h"

const energy_meter_modbus_profile_t* energy_meter_modbus_profile_get(board_cfg_energy_meter_model_t model)
{
    switch (model) {
    case BOARD_CFG_ENERGY_METER_MODEL_INEPRO_PRO380_MOD:
        return &inepro_pro380_mod;
    default:
        return NULL;
    }
}

bool energy_meter_modbus_profile_valid(const energy_meter_modbus_profile_t* profile)
{
    if (!profile || (profile->function != 3 && profile->function != 4)) return false;
    if (profile->word_order != ENERGY_METER_MODBUS_HIGH_WORD_FIRST && profile->word_order != ENERGY_METER_MODBUS_LOW_WORD_FIRST) return false;
    if (profile->measurements_count < 2 || profile->measurements_count > ENERGY_METER_MODBUS_MAX_REGISTERS) return false;
    if ((uint32_t)profile->measurements_address + profile->measurements_count > 65536 || profile->energy_address == UINT16_MAX) return false;
    for (size_t phase = 0; phase < 3; phase++) {
        if ((uint32_t)profile->voltage_offset[phase] + 2 > profile->measurements_count) return false;
        if ((uint32_t)profile->current_offset[phase] + 2 > profile->measurements_count) return false;
    }
    if ((uint32_t)profile->power_offset + 2 > profile->measurements_count) return false;
    return isfinite(profile->power_scale) && profile->power_scale > 0 && isfinite(profile->energy_scale) && profile->energy_scale > 0;
}

static uint16_t crc16(const uint8_t* buffer, size_t length)
{
    uint16_t crc = 0xFFFF;
    for (size_t offset = 0; offset < length; offset++) {
        crc ^= buffer[offset];
        for (unsigned bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ ((crc & 1) ? 0xA001 : 0);
        }
    }
    return crc;
}

void energy_meter_modbus_request(uint8_t address, uint8_t function, uint16_t reg, uint16_t count, uint8_t request[8])
{
    request[0] = address;
    request[1] = function;
    request[2] = reg >> 8;
    request[3] = reg & 0xFF;
    request[4] = count >> 8;
    request[5] = count & 0xFF;
    uint16_t crc = crc16(request, 6);
    request[6] = crc & 0xFF;
    request[7] = crc >> 8;
}

bool energy_meter_modbus_response(const uint8_t* response, size_t length, uint8_t address, uint8_t function, uint16_t count)
{
    if (function != 3 && function != 4) return false;
    if (count == 0 || count > ENERGY_METER_MODBUS_MAX_REGISTERS || length != 5 + 2 * (size_t)count) return false;
    if (response[0] != address || response[1] != function || response[2] != 2 * count) return false;
    uint16_t crc = crc16(response, length - 2);
    return response[length - 2] == (crc & 0xFF) && response[length - 1] == (crc >> 8);
}

static float decode_float(const uint8_t* data, energy_meter_modbus_word_order_t word_order)
{
    uint16_t first = ((uint16_t)data[0] << 8) | data[1];
    uint16_t second = ((uint16_t)data[2] << 8) | data[3];
    uint32_t bits = word_order == ENERGY_METER_MODBUS_LOW_WORD_FIRST ? ((uint32_t)second << 16) | first : ((uint32_t)first << 16) | second;
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

bool energy_meter_modbus_decode(const energy_meter_modbus_profile_t* profile,
                                const uint8_t* measurements,
                                size_t measurements_length,
                                const uint8_t* energy,
                                size_t energy_length,
                                energy_meter_reading_t* reading)
{
    if (!energy_meter_modbus_profile_valid(profile) || measurements_length != 2 * profile->measurements_count || energy_length != 4) return false;
    energy_meter_reading_t result = { 0 };
    for (size_t phase = 0; phase < 3; phase++) {
        result.voltage[phase] = decode_float(measurements + 2 * profile->voltage_offset[phase], profile->word_order);
        result.current[phase] = decode_float(measurements + 2 * profile->current_offset[phase], profile->word_order);
        if (!isfinite(result.voltage[phase]) || result.voltage[phase] < 0 || result.voltage[phase] > 400) return false;
        if (!isfinite(result.current[phase]) || result.current[phase] < 0 || result.current[phase] > 1000) return false;
    }
    double power = decode_float(measurements + 2 * profile->power_offset, profile->word_order) * profile->power_scale;
    result.import_energy_wh = decode_float(energy, profile->word_order) * profile->energy_scale;
    if (!isfinite(power) || power > UINT16_MAX) return false;
    if (!isfinite(result.import_energy_wh) || result.import_energy_wh < 0 || result.import_energy_wh > 1e12) return false;
    // the power API is unsigned, so export or a reversed meter reads as 0 W
    result.power = power > 0 ? lround(power) : 0;
    *reading = result;
    return true;
}