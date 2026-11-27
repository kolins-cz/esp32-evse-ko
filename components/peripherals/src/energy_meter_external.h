#ifndef ENERGY_METER_EXTERNAL_H_
#define ENERGY_METER_EXTERNAL_H_

#include "energy_meter.h"

typedef enum {
    ENERGY_METER_EXTERNAL_IDLE,
    ENERGY_METER_EXTERNAL_ACTIVE,
    ENERGY_METER_EXTERNAL_SETTLING
} energy_meter_external_session_t;

typedef struct {
    energy_meter_reading_t reading;
    int64_t sampled_at;
    bool received;
    bool counter_fault;
    energy_meter_external_session_t session;
    double baseline_wh;
    double consumption_wh;
    int64_t stopped_at;
} energy_meter_external_t;

bool energy_meter_external_update(energy_meter_external_t* meter, const energy_meter_reading_t* reading, int64_t now);
bool energy_meter_external_ready(const energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout);
bool energy_meter_external_error(const energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout);
bool energy_meter_external_start(energy_meter_external_t* meter);
void energy_meter_external_stop(energy_meter_external_t* meter, int64_t now);
bool energy_meter_external_process(energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout);

#endif