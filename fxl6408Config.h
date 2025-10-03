#ifndef FXL6408_CONFIG_H
#define FXL6408_CONFIG_H

#include "pmsis.h"

#ifdef __cplusplus
extern "C" {
#endif
#define IS_LEFT_CUP

pi_err_t initFxl6408();
pi_err_t setFxl6408PinState(uint8_t pinNumber, uint8_t pinState);
uint8_t fxl6408_read_gpio(uint8_t gpio_pin);
static void poll_fxl6408_gpio_signals();

#ifdef __cplusplus
}
#endif

#endif /* FXL6408_CONFIG_H */
