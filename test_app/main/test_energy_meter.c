#include <math.h>
#include <string.h>
#include <unity.h>
#include <unity_fixture.h>

#include "energy_meter_external.h"
#include "energy_meter_modbus_profile.h"

TEST_GROUP(energy_meter);

TEST_SETUP(energy_meter)
{}

TEST_TEAR_DOWN(energy_meter)
{}

static void write_float(uint8_t* buffer, float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    buffer[0] = bits >> 24;
    buffer[1] = bits >> 16;
    buffer[2] = bits >> 8;
    buffer[3] = bits;
}

TEST(energy_meter, pro380_decode)
{
    const energy_meter_modbus_profile_t* profile = energy_meter_modbus_profile_get(BOARD_CFG_ENERGY_METER_MODEL_INEPRO_PRO380_MOD);
    TEST_ASSERT_NOT_NULL(profile);
    TEST_ASSERT_EQUAL_HEX16(0x5002, profile->measurements_address);
    TEST_ASSERT_EQUAL_HEX16(0x600C, profile->energy_address);
    TEST_ASSERT_NULL(energy_meter_modbus_profile_get(BOARD_CFG_ENERGY_METER_MODEL_NONE));
    uint8_t measurements[36] = { 0 };
    uint8_t energy[4];
    for (size_t phase = 0; phase < 3; phase++) {
        write_float(measurements + 2 * profile->voltage_offset[phase], 230 + phase);
        write_float(measurements + 2 * profile->current_offset[phase], 16 + phase);
    }
    write_float(measurements + 2 * profile->power_offset, 7.5f);
    write_float(energy, 1234.5f);
    energy_meter_reading_t reading;
    TEST_ASSERT_TRUE(energy_meter_modbus_decode(profile, measurements, sizeof(measurements), energy, sizeof(energy), &reading));
    TEST_ASSERT_EQUAL(7500, reading.power);
    TEST_ASSERT_EQUAL_DOUBLE(1234500, reading.import_energy_wh);
    TEST_ASSERT_EQUAL_FLOAT(232, reading.voltage[2]);
    TEST_ASSERT_EQUAL_FLOAT(17, reading.current[1]);
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(profile, measurements, 35, energy, 4, &reading));
    write_float(energy, NAN);
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(profile, measurements, 36, energy, 4, &reading));
    write_float(energy, -1);
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(profile, measurements, 36, energy, 4, &reading));
    write_float(energy, 1234.5f);
    write_float(measurements + 32, INFINITY);
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(profile, measurements, 36, energy, 4, &reading));
    write_float(measurements + 32, 66);
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(profile, measurements, 36, energy, 4, &reading));
    write_float(measurements + 32, -0.5f);
    TEST_ASSERT_TRUE(energy_meter_modbus_decode(profile, measurements, 36, energy, 4, &reading));
    TEST_ASSERT_EQUAL(0, reading.power);
}

TEST(energy_meter, rtu_frames)
{
    uint8_t request[8];
    const uint8_t expected[] = { 1, 3, 0, 0, 0, 10, 0xC5, 0xCD };
    energy_meter_modbus_request(1, 3, 0, 10, request);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, request, sizeof(request));
    uint8_t response[] = { 1, 3, 2, 0, 0, 0xB8, 0x44 };
    TEST_ASSERT_TRUE(energy_meter_modbus_response(response, sizeof(response), 1, 3, 1));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response) - 1, 1, 3, 1));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 2, 3, 1));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 1, 3, 2));
    response[3] = 1;
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 1, 3, 1));
    response[1] = 0x83;
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 1, 3, 1));
}

TEST(energy_meter, input_register_profile)
{
    energy_meter_modbus_profile_t profile = {
        .function = 4,
        .word_order = ENERGY_METER_MODBUS_HIGH_WORD_FIRST,
        .measurements_address = 0,
        .measurements_count = 54,
        .energy_address = 72,
        .voltage_offset = { 0, 2, 4 },
        .current_offset = { 6, 8, 10 },
        .power_offset = 52,
        .power_scale = 1,
        .energy_scale = 1000,
    };
    TEST_ASSERT_TRUE(energy_meter_modbus_profile_valid(&profile));
    uint8_t measurements[108] = { 0 };
    uint8_t energy[4];
    for (size_t phase = 0; phase < 3; phase++) {
        write_float(measurements + 2 * profile.voltage_offset[phase], 230);
        write_float(measurements + 2 * profile.current_offset[phase], 16);
    }
    write_float(measurements + 104, 7000);
    write_float(energy, 100.5f);
    energy_meter_reading_t reading;
    TEST_ASSERT_TRUE(energy_meter_modbus_decode(&profile, measurements, sizeof(measurements), energy, sizeof(energy), &reading));
    TEST_ASSERT_EQUAL(7000, reading.power);
    TEST_ASSERT_EQUAL_DOUBLE(100500, reading.import_energy_wh);
    profile.word_order = ENERGY_METER_MODBUS_LOW_WORD_FIRST;
    for (size_t offset = 0; offset < sizeof(measurements); offset += 4) {
        uint8_t first[2] = { measurements[offset], measurements[offset + 1] };
        measurements[offset] = measurements[offset + 2];
        measurements[offset + 1] = measurements[offset + 3];
        measurements[offset + 2] = first[0];
        measurements[offset + 3] = first[1];
    }
    const uint8_t swapped_energy[] = { energy[2], energy[3], energy[0], energy[1] };
    TEST_ASSERT_TRUE(energy_meter_modbus_decode(&profile, measurements, sizeof(measurements), swapped_energy, sizeof(swapped_energy), &reading));
    TEST_ASSERT_EQUAL(7000, reading.power);
    TEST_ASSERT_EQUAL_DOUBLE(100500, reading.import_energy_wh);
    profile.power_offset = 53;
    TEST_ASSERT_FALSE(energy_meter_modbus_profile_valid(&profile));
    TEST_ASSERT_FALSE(energy_meter_modbus_decode(&profile, measurements, sizeof(measurements), energy, sizeof(energy), &reading));
    profile.power_offset = 52;
    profile.function = 6;
    TEST_ASSERT_FALSE(energy_meter_modbus_profile_valid(&profile));
    profile.function = 4;
    profile.measurements_count = 126;
    TEST_ASSERT_FALSE(energy_meter_modbus_profile_valid(&profile));
}

TEST(energy_meter, input_register_frames)
{
    uint8_t request[8];
    const uint8_t expected[] = { 1, 4, 0, 0, 0, 10, 0x70, 0x0D };
    energy_meter_modbus_request(1, 4, 0, 10, request);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, request, sizeof(request));
    const uint8_t response[] = { 1, 4, 2, 0, 0, 0xB9, 0x30 };
    TEST_ASSERT_TRUE(energy_meter_modbus_response(response, sizeof(response), 1, 4, 1));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 1, 3, 1));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(response, sizeof(response), 1, 6, 1));
    const uint8_t exception[] = { 1, 0x84, 2, 0, 0 };
    TEST_ASSERT_FALSE(energy_meter_modbus_response(exception, sizeof(exception), 1, 4, 1));
    uint8_t maximum_response[255] = { 1, 4, 250 };
    maximum_response[253] = 0xF0;
    maximum_response[254] = 0xA3;
    TEST_ASSERT_TRUE(energy_meter_modbus_response(maximum_response, sizeof(maximum_response), 1, 4, 125));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(maximum_response, sizeof(maximum_response), 1, 4, 126));
    TEST_ASSERT_FALSE(energy_meter_modbus_response(maximum_response, sizeof(maximum_response) - 1, 1, 4, 125));
}

TEST(energy_meter, counter_sessions)
{
    energy_meter_external_t meter = { 0 };
    energy_meter_reading_t reading = { .power = 7500, .import_energy_wh = 1234500.25 };
    TEST_ASSERT_FALSE(energy_meter_external_ready(&meter, 0, 5000));
    TEST_ASSERT_FALSE(energy_meter_external_error(&meter, 4999999, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_error(&meter, 5000000, 5000));
    TEST_ASSERT_FALSE(energy_meter_external_start(&meter));
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 1000));
    TEST_ASSERT_TRUE(energy_meter_external_ready(&meter, 4999999, 5000));
    TEST_ASSERT_FALSE(energy_meter_external_error(&meter, 4999999, 5000));
    TEST_ASSERT_FALSE(energy_meter_external_ready(&meter, 5001000, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_error(&meter, 5001000, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_start(&meter));
    reading.import_energy_wh += 12.5;
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 2000));
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 2000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(12.5, meter.consumption_wh);
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 2000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(12.5, meter.consumption_wh);
    reading.power = 0;
    reading.import_energy_wh += 0.25;
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 3000));
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 3000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(12.75, meter.consumption_wh);
    energy_meter_external_stop(&meter, 4000);
    TEST_ASSERT_FALSE(energy_meter_external_start(&meter));
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 4000, 5000));
    reading.import_energy_wh += 0.5;
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_process(&meter, 5000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(13.25, meter.consumption_wh);
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 5000, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_start(&meter));
    TEST_ASSERT_EQUAL_DOUBLE(0, meter.consumption_wh);
    // a meter that goes silent after the stop is settled on its last reading
    reading.import_energy_wh += 2;
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 6000));
    energy_meter_external_stop(&meter, 7000);
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 5006999, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_process(&meter, 5007000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(2, meter.consumption_wh);
}

TEST(energy_meter, counter_rollback)
{
    energy_meter_external_t meter = { 0 };
    energy_meter_reading_t reading = { .import_energy_wh = 1000 };
    TEST_ASSERT_TRUE(energy_meter_external_update(&meter, &reading, 1000));
    TEST_ASSERT_TRUE(energy_meter_external_start(&meter));
    reading.import_energy_wh = 900;
    TEST_ASSERT_FALSE(energy_meter_external_update(&meter, &reading, 2000));
    TEST_ASSERT_TRUE(meter.counter_fault);
    TEST_ASSERT_FALSE(energy_meter_external_ready(&meter, 2000, 5000));
    TEST_ASSERT_TRUE(energy_meter_external_error(&meter, 2000, 5000));
    reading.import_energy_wh = 1100;
    TEST_ASSERT_FALSE(energy_meter_external_update(&meter, &reading, 3000));
    TEST_ASSERT_FALSE(energy_meter_external_process(&meter, 3000, 5000));
    TEST_ASSERT_EQUAL_DOUBLE(0, meter.consumption_wh);
}

TEST_GROUP_RUNNER(energy_meter)
{
    RUN_TEST_CASE(energy_meter, pro380_decode);
    RUN_TEST_CASE(energy_meter, rtu_frames);
    RUN_TEST_CASE(energy_meter, input_register_profile);
    RUN_TEST_CASE(energy_meter, input_register_frames);
    RUN_TEST_CASE(energy_meter, counter_sessions);
    RUN_TEST_CASE(energy_meter, counter_rollback);
}