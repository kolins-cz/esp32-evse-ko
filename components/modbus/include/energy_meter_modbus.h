#ifndef ENERGY_METER_MODBUS_H_
#define ENERGY_METER_MODBUS_H_

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

TaskHandle_t energy_meter_modbus_start(int port);
void energy_meter_modbus_stop(TaskHandle_t task);

#endif