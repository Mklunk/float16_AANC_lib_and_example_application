#include "led.h"
#include "fal_logging.h"
#include "configurations.h"
#include "fxl6408Config.h"

#define BLINK_DELAY_US      (500 * 1000)
#define BLINK_ITERATIONS    (6)

pi_gpio_flags_e onFlags     = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
pi_gpio_flags_e offFlags    = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_DOWN;

#if defined(IS_4_2_BOARD) || defined(IS_4_5_BOARD)
void led(LedColor color, LedPower power)
{
    pi_gpio_flags_e flags;
    uint8_t pull;
    switch (power)
    {
        case On:
            flags = onFlags;
            pull = 1;
            break;
        case Off:
            flags = offFlags;
            pull = 0;
            break;
        default:
            LOG_PRINT("Unexpected power, defaulting to 'off' .\n");
            flags = offFlags;
            pull = 0;
            break;
    }

    #if defined(IS_4_2_BOARD) && !defined(IS_LEFT_CUP)
        switch (color)
        {
            case Red:
                pi_gpio_pin_configure(RED_LED_GPIO, flags);
                break;
            case Blue:
                pi_gpio_pin_configure(BLUE_LED_GPIO, flags);
                break;
            default:
                LOG_PRINT("Unexpected color.\n");
        }
    #elif defined(IS_4_5_BOARD) && !defined(IS_LEFT_CUP)
        switch (color)
        {
            case Red:
                pi_gpio_pin_write(RED_LED_GPIO, pull);
                break;
            case Green:
                pi_gpio_pin_write(GREEN_LED_GPIO, pull);
                break;
            default:
                LOG_PRINT("Unexpected color.\n");
        }
    #endif

}

void configureLEDs()
{
    #if defined(IS_4_2_BOARD)
        pi_pad_function_set(RED_LED_GPIO,  PI_PAD_FUNC1);
        pi_pad_function_set(BLUE_LED_GPIO, PI_PAD_FUNC1);

        led(Red, Off);
        led(Blue, Off);
    #elif defined(IS_4_5_BOARD)
        #ifdef IS_LEFT_CUP
            setFxl6408PinState(LED_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // turn on green jtag led
        #else
            pi_pad_function_set(RED_LED_GPIO,  PI_PAD_FUNC1);
            pi_pad_function_set(GREEN_LED_GPIO, PI_PAD_FUNC1);

            pi_gpio_pin_configure(RED_LED_GPIO, PI_GPIO_OUTPUT);
            pi_gpio_pin_configure(GREEN_LED_GPIO, PI_GPIO_OUTPUT);

            led(Red, Off);
            led(Green, Off);
        #endif
    #endif




}
#endif

void ledFlash(LedColor color)
{
    led(color, On);
    pi_time_wait_us(BLINK_DELAY_US);
    led(color, Off);
    pi_time_wait_us(BLINK_DELAY_US);
}

void ledBlink(LedColor color)
{
    for (int i = 0; i < BLINK_ITERATIONS; i++)
    {
        ledFlash(color);
    }
}

