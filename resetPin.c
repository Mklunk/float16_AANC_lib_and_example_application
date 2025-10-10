#include "resetPin.h"
#include "pmsis.h"
#include "fal_logging.h"
#include "configurations.h"


typedef enum {
    PullUpResetPin,
    PullDownResetPin
} resetPull;

#ifdef IS_LEFT_CUP
void resetPin(resetPull action)
{
    int pinWrite = 1;
    switch (action)
    {
        case PullUpResetPin:
            pinWrite = 1;
            break;
        case PullDownResetPin:
            pinWrite = 0;
            break;
        default:
            LOG_PRINT("Unexpected action, defaulting to init.\n");
            break;
    }

    pi_gpio_pin_write(RESET_PIN_GPIO, pinWrite);
}

void initResetPin()
{
    pi_pad_function_set(RESET_PIN_GPIO,  PI_PAD_FUNC1);
    pi_gpio_pin_configure(RESET_PIN_GPIO, PI_GPIO_OUTPUT);
    resetPin(PullUpResetPin);
}

void resetRightBoard()
{
    resetPin(PullDownResetPin);
    pi_time_wait_us(150000);
}

void rebootRightBoard()
{
    resetPin(PullUpResetPin);
}

#endif