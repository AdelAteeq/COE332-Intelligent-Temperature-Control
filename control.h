#ifndef CONTROL_H
#define CONTROL_H
#include <stdint.h>

/* Temperature values are in tenths of a degree Celsius. */
#define DEFAULT_SETPOINT 20u
#define MIN_SETPOINT 5u
#define MAX_SETPOINT 50u
#define HYSTERESIS_10 20
#define ADC_REF_MV 1100UL /* nominal; calibrate for physical hardware */

typedef enum { IDLE = 0, HEATING, COOLING } climate_state;

/* LM35: 10 mV/C, so mV equals tenths of a degree Celsius.
 * ATmega328P ADC: 1024 quantization levels. Use bin midpoint for truncating ADC models, then round to 0.1 C. */
static inline uint16_t adc_sum_to_tenths(uint16_t sum, uint8_t samples)
{
    uint32_t denominator = 1024UL * samples;
    if (!sum || !samples) return 0;
    return (uint16_t)(((2UL * sum + samples) * ADC_REF_MV + denominator) / (2UL * denominator));
}

static inline climate_state control_step(climate_state previous,
                                        uint16_t temp10, uint8_t setpoint)
{
    int16_t target = (int16_t)setpoint * 10;
    if ((int16_t)temp10 > target + HYSTERESIS_10) return COOLING;
    if ((int16_t)temp10 < target - HYSTERESIS_10) return HEATING;
    return previous; /* inclusive band: retain the previous state */
}

static inline uint8_t adjust_setpoint(uint8_t current, int8_t direction)
{
    if (direction > 0 && current < MAX_SETPOINT) return current + 1;
    if (direction < 0 && current > MIN_SETPOINT) return current - 1;
    return current;
}
#endif
