#include "energy_meter_external.h"

#include <math.h>

bool energy_meter_external_update(energy_meter_external_t* meter, const energy_meter_reading_t* reading, int64_t now)
{
    if (meter->counter_fault || !isfinite(reading->import_energy_wh) || reading->import_energy_wh < 0) return false;
    if (meter->received && reading->import_energy_wh < meter->reading.import_energy_wh) {
        meter->counter_fault = true;
        return false;
    }
    meter->reading = *reading;
    meter->sampled_at = now;
    meter->received = true;
    return true;
}

bool energy_meter_external_ready(const energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout)
{
    return meter->received && !meter->counter_fault && now - meter->sampled_at < (int64_t)stale_timeout * 1000;
}

bool energy_meter_external_error(const energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout)
{
    // sampled_at stays 0 until the first reading, so startup gets one stale_timeout of grace
    return meter->counter_fault || now - meter->sampled_at >= (int64_t)stale_timeout * 1000;
}

bool energy_meter_external_start(energy_meter_external_t* meter)
{
    if (!meter->received || meter->counter_fault || meter->session != ENERGY_METER_EXTERNAL_IDLE) return false;
    meter->baseline_wh = meter->reading.import_energy_wh;
    meter->consumption_wh = 0;
    meter->session = ENERGY_METER_EXTERNAL_ACTIVE;
    return true;
}

void energy_meter_external_stop(energy_meter_external_t* meter, int64_t now)
{
    if (meter->session == ENERGY_METER_EXTERNAL_ACTIVE) {
        meter->session = ENERGY_METER_EXTERNAL_SETTLING;
        meter->stopped_at = now;
    }
}

bool energy_meter_external_process(energy_meter_external_t* meter, int64_t now, uint16_t stale_timeout)
{
    if (meter->session == ENERGY_METER_EXTERNAL_IDLE) return false;
    meter->consumption_wh = meter->reading.import_energy_wh - meter->baseline_wh;
    if (meter->session != ENERGY_METER_EXTERNAL_SETTLING) return false;
    // a meter that stays silent after the stop is settled on its last known counter value
    if (meter->sampled_at > meter->stopped_at || now - meter->stopped_at >= (int64_t)stale_timeout * 1000) {
        meter->session = ENERGY_METER_EXTERNAL_IDLE;
        return true;
    }
    return false;
}