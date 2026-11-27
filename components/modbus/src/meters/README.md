# Adding A Modbus Meter

Each meter's register layout belongs in a named header in this directory.
Start with [pro380-mod.h](pro380-mod.h). It contains the PRO380-specific
function code, word order, addresses, register offsets and unit conversions.
The shared polling task contains no PRO380 addresses or fixed PRO380 buffer
size. Register maps remain compiled into the firmware, not supplied by YAML.

## Supported Profile Shape

The shared implementation supports three-phase meters using FP32 registers:

- Function `3` for holding registers or `4` for input registers.
- High-word-first or low-word-first FP32; bytes inside each word are big-endian.
- One contiguous instantaneous block, at most 125 registers, containing the
  three voltages, three currents and the meter's total active power.
- One separate two-register FP32 imported-energy counter, using the same
  function code and word order as the instantaneous block.
- Explicit scaling to watts and watt-hours. Power must be the meter's actual
  active power; energy must be its cumulative imported-energy measurement.

Integer/FP64 energy, different function codes per block or scattered values
that cannot be read together need an extension to the shared profile/decoder.
Do not disguise an unsupported layout as FP32 or substitute calculated energy.

## Profile Fields

The type is in [energy_meter_modbus_profile.h](../energy_meter_modbus_profile.h).

| Field | Meaning |
| --- | --- |
| `function` | Modbus read function, `3` or `4`. |
| `word_order` | `ENERGY_METER_MODBUS_HIGH_WORD_FIRST` or `ENERGY_METER_MODBUS_LOW_WORD_FIRST`. |
| `measurements_address` | Raw protocol address of the first instantaneous register. |
| `measurements_count` | Number of 16-bit registers to read, including gaps. |
| `energy_address` | Raw address of the first word of imported energy. |
| `voltage_offset[3]` | L1/L2/L3 register offsets from `measurements_address`. |
| `current_offset[3]` | L1/L2/L3 register offsets from `measurements_address`. |
| `power_offset` | Register offset of total active power. |
| `power_scale` | Meter power units to W: `1` for W, `1000` for kW. |
| `energy_scale` | Meter energy units to Wh: `1` for Wh, `1000` for kWh. |

Offsets are **16-bit register offsets, not byte offsets**. FP32 takes two
registers. A value at `0x500C` in a block beginning at `0x5002` has offset `10`.
Validation rejects out-of-block offsets, unsupported functions/word order,
invalid scales and address/count overflow. Confirm that the meter permits
reading intervening unused registers.

## Registration Recipe

1. Copy [pro380-mod.h](pro380-mod.h) to a header named for the new meter. Change
   its include guard and static profile symbol, then replace the fields using
   the manufacturer's register map. Do not edit the shared polling loop.
2. Add a model identifier before `BOARD_CFG_ENERGY_METER_MODEL_MAX` in
   [board_config.h](../../../config/include/board_config.h), preserving existing
   identifiers.
3. Include the header in
   [energy_meter_modbus_profile.c](../energy_meter_modbus_profile.c) and add a
   case to `energy_meter_modbus_profile_get()` returning the new profile.
4. Register the YAML name in the `KEY_MODEL` branch of
   `set_external_meter_value()` in
   [board_config_parser.c](../../../config/src/board_config_parser.c). Match each
   known name to its model identifier; return `false` only if no name matches.
5. Add that name to `ExternalEnergyMeter.properties.model.enum` in
   [board-config-schema-1.json](../../../../board-config/board-config-schema-1.json).
   These configuration edits expose a compiled model, not its register layout.
6. Add fixtures to the existing
   [meter tests](../../../../test_app/main/test_energy_meter.c) and a selection
   case to [configuration tests](../../../../test_app/main/test_config.c).
   Check units, word order, invalid values and power that differs from voltage
   times current.
7. Document the protocol revision/map source, run the tests and firmware builds,
   and record physical acceptance before calling the model supported.

An SDM630-family meter with a suitable FP32 layout should require a model header,
registration and tests, **not changes to UART, CRC, session accounting, faults,
HTTP or Lua**. Verify the exact variant first; no SDM630 model is currently
registered. The `input_register_profile` test exercises a synthetic 54-register
function-04 layout with watts and kWh, including both FP32 word orders. It is
an extension-path test, not hardware evidence for a particular SDM model.

## Validation

Using the project's ESP-IDF version:

```sh
cd test_app
idf.py build
idf.py qemu
```

Stop QEMU after Unity's summary, or use the existing pytest/Wokwi workflow or
a connected board. Build production firmware for `esp32`, `esp32s2` and
`esp32s3`, then check the meter on real hardware.