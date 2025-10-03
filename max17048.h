#ifndef __MAX17048_H__
#define __MAX17048_H__

/*
 * MAX17048 Fuel Gauge Driver for GAP9
 *
 * This driver provides functions to initialize the MAX17048 fuel gauge
 * and read battery state information including voltage and state of charge.
 */

typedef struct {
    float voltage;
    float soc;
} BatteryGaugeStats;

void getBatteryGaugeStatsCallback(void *arg);

uint8_t max17048_init(uint8_t itf);
uint8_t max17048_get_voltage(float *voltage);
uint8_t max17048_get_soc(float *soc);
void max17048_close(void);
uint8_t isMax17048Initialized(void);

#endif // __MAX17048_H__
