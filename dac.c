#include "dac.h"
#include "configurations.h"
#include "fxl6408Config.h"


void configureDac()
{
    #if defined(IS_4_2_BOARD)
        return; // the 4.2 boards have this auto configured
    #elif defined(IS_4_5_BOARD)
        setFxl6408PinState(DAC_EN_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull Dac enable high to turn on dac
    #else // currently this means IS_4_3_BOARD and all of the 3.x boards 
        pi_pad_function_set(SPEAKER_DAC_EN, PI_PAD_FUNC1);
        pi_gpio_flags_e flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
        pi_gpio_pin_configure(SPEAKER_DAC_EN, flags);

        #if defined(IS_LEFT_CUP) && defined(IS_3_97_BOARD)
            pi_pad_function_set(BT_DAC_EN, PI_PAD_FUNC1);
            pi_gpio_flags_e flags_bt = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
            pi_gpio_pin_configure(BT_DAC_EN, flags_bt);
        #endif
    #endif
}

void powerOffDac()
{
    #ifdef IS_4_5_BOARD
        setFxl6408PinState(DAC_EN_expandGpio, FXL6408_GPIO_OUTPUT_STATE_LOW); // Pull Dac enable low to turn off dac
    #else
        // This is not fully working. I still hear audio come out. Not digging into yet.
        // might be bc i set it to output, trying w input now (can also try w writing values instead of pulling up and down?)
        // todo need to better understand PI_GPIO_INPUT/PI_GPIO_OUTPUT for non com pads
        pi_pad_function_set(SPEAKER_DAC_EN, PI_PAD_FUNC1);
        pi_gpio_flags_e flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_DOWN;
        pi_gpio_pin_configure(SPEAKER_DAC_EN, flags);
    #endif
}