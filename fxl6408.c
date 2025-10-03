#include "fxl6408Config.h"
#include "fxl6408.h"
#include "bsp/bsp.h"
#include "bsp_elephant.h"  // For BSP functions
#include "configurations.h"

#ifdef IS_4_5_BOARD
/* External BSP configuration and API (defined in devicetree) */
extern pi_fxl6408_gap9evk_v2_0_bsp_conf_t fxl6408_gap9evk_v2_0_bsp_conf;
extern pi_fxl6408_api_t fxl6408_api;

/* Create static configuration EXACTLY like device tree */
pi_fxl6408_conf_t my_fxl6408_conf = {
    .bsp_conf      = (void*)&fxl6408_gap9evk_v2_0_bsp_conf,
    .bsp_close     = &bsp_gap9evk_v2_0_fxl6408_close,
    .bsp_open      = &bsp_gap9evk_v2_0_fxl6408_open,
    .interrupt_pin = FXL6408_INT_UNUSED,
    .addr_input    = 1,
    .i2c_itf       = I2C_INTERFACE,
};

/* Create static data structure EXACTLY like device tree */
pi_fxl6408_data_t my_fxl6408_data;

/* Create static device structure EXACTLY like device tree */
pi_device_t my_fxl6408_dev = {
    .config = &my_fxl6408_conf,
    .data   = &my_fxl6408_data,
    .api    = (pi_device_api_t*) &fxl6408_api,
};

pi_device_t* fxl = &my_fxl6408_dev;
pi_fxl6408_gpio_conf_t gpio_configs[8];

pi_err_t initFxl6408() 
{
    /* Open device using API like device tree does */
    if (fxl->api->open(fxl) != PI_OK) {
        printf("ERROR: Failed to open FXL6408 device\n");
        return PI_FAIL;
    }

    #ifdef IS_LEFT_CUP
    /* Initialize GPIO pins */
    pi_fxl6408_gpio_conf_init(&gpio_configs[BT_RST_expandGpio]);
    gpio_configs[BT_RST_expandGpio].id = BT_RST_expandGpio;
    gpio_configs[BT_RST_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[ADC_EN_expandGpio]);
    gpio_configs[ADC_EN_expandGpio].id = ADC_EN_expandGpio;
    gpio_configs[ADC_EN_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[BT_WAKE_expandGpio]);
    gpio_configs[BT_WAKE_expandGpio].id = BT_WAKE_expandGpio;
    gpio_configs[BT_WAKE_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[DAC_EN_expandGpio]);
    gpio_configs[DAC_EN_expandGpio].id = DAC_EN_expandGpio;
    gpio_configs[DAC_EN_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[LED_expandGpio]);
    gpio_configs[LED_expandGpio].id = LED_expandGpio;
    gpio_configs[LED_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;
    #else
    pi_fxl6408_gpio_conf_init(&gpio_configs[DAC_EN_expandGpio]);
    gpio_configs[DAC_EN_expandGpio].id = DAC_EN_expandGpio;
    gpio_configs[DAC_EN_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[ADC_EN_expandGpio]);
    gpio_configs[ADC_EN_expandGpio].id = ADC_EN_expandGpio;
    gpio_configs[ADC_EN_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[RADIO_PD_expandGpio]);
    gpio_configs[RADIO_PD_expandGpio].id = RADIO_PD_expandGpio;
    gpio_configs[RADIO_PD_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[PTT_SEL_expandGpio]);
    gpio_configs[PTT_SEL_expandGpio].id = PTT_SEL_expandGpio;
    gpio_configs[PTT_SEL_expandGpio].direction = FXL6408_GPIO_DIR_OUTPUT;

    pi_fxl6408_gpio_conf_init(&gpio_configs[STAT1_expandGpio]);
    gpio_configs[STAT1_expandGpio].id = STAT1_expandGpio;
    gpio_configs[STAT1_expandGpio].direction = FXL6408_GPIO_DIR_INPUT;     /* Input */
    gpio_configs[STAT1_expandGpio].pull_state = FXL6408_GPIO_PULL_STATE_UP; /* Line is externally pulled up */
    gpio_configs[STAT1_expandGpio].input_trigger = FXL6408_GPIO_INPUT_TRIGGER_FALLING; /* Trigger on falling edge (when you connect to GND) */
    

    pi_fxl6408_gpio_conf_init(&gpio_configs[STAT2_expandGpio]);
    gpio_configs[STAT2_expandGpio].id = STAT2_expandGpio;
    gpio_configs[STAT2_expandGpio].direction = FXL6408_GPIO_DIR_INPUT;     /* Input */
    gpio_configs[STAT2_expandGpio].pull_state = FXL6408_GPIO_PULL_STATE_UP; /* Line is externally pulled up */
    gpio_configs[STAT2_expandGpio].input_trigger = FXL6408_GPIO_INPUT_TRIGGER_FALLING; /* Trigger on falling edge (when you connect to GND) */

    pi_fxl6408_gpio_conf_init(&gpio_configs[GAGUE_ALERT_expandGpio]);
    gpio_configs[GAGUE_ALERT_expandGpio].id = GAGUE_ALERT_expandGpio;
    gpio_configs[GAGUE_ALERT_expandGpio].direction = FXL6408_GPIO_DIR_INPUT;     /* Input */
    gpio_configs[GAGUE_ALERT_expandGpio].pull_state = FXL6408_GPIO_PULL_STATE_UP; /* Line is externally pulled up */
    gpio_configs[GAGUE_ALERT_expandGpio].input_trigger = FXL6408_GPIO_INPUT_TRIGGER_FALLING; /* Trigger on falling edge (when you connect to GND) */

    #endif


    return PI_OK;
}

pi_err_t setFxl6408PinState(uint8_t pinNumber, uint8_t pinState)
{
    gpio_configs[pinNumber].output_state = pinState;
    return pi_fxl6408_gpio_set(fxl, &gpio_configs[pinNumber]);
}

uint8_t fxl6408_read_gpio(uint8_t gpio_pin)
{
    uint8_t output_status, input_status;
    // pi_fxl6408_output_status_get(fxl, &output_status);
    pi_fxl6408_input_status_get(fxl, &input_status);

    if (fxl == NULL || gpio_pin > 7)
    {
        return 0;  // Return LOW on error
    }
    
    uint8_t pin_states;
    if (pi_fxl6408_input_status_get(fxl, &pin_states) != PI_OK)
    {
        return 0;  // Return LOW on error
    }

    uint8_t res = (pin_states & (1 << gpio_pin)) ? 0 : 1;
    return res;
}

#ifndef IS_LEFT_CUP
/* FXL6408 GPIO 7 monitoring variables */
static uint8_t last_gpio7_state = 1;    /* /INT is active low, so default high */
static uint8_t last_gpio6_state = 1;    /* GPIO 5 state tracking */
static uint8_t last_gpio5_state = 1;    /* GPIO 5 state tracking */
static uint32_t gpio7_change_count = 0;
static uint32_t gpio6_change_count = 0;
static uint32_t gpio5_change_count = 0;

static void poll_fxl6408_gpio_signals()
{
    uint8_t input_status = 0;
    
    /* Read FXL6408 input status */
    if (pi_fxl6408_input_status_get(fxl, &input_status) != PI_OK)
    {
        return; /* Skip this poll on read error */
    }
    
    /* Extract GPIO states */
    uint8_t current_gpio5_state = (input_status & (1 << STAT1_expandGpio)) ? 1 : 0;
    uint8_t current_gpio6_state = (input_status & (1 << STAT2_expandGpio)) ? 1 : 0;
    uint8_t current_gpio7_state = (input_status & (1 << GAGUE_ALERT_expandGpio)) ? 1 : 0;
    
    /* Check for GPIO 5 changes (the input you're manually changing) */
    if (current_gpio5_state != last_gpio5_state)
    {
        
        printf("*** GPIO 5 CHANGE #%d: %s -> %s ***\n", 
               gpio5_change_count,
               last_gpio5_state ? "HIGH" : "LOW",
               current_gpio5_state ? "HIGH" : "LOW");

        last_gpio5_state = current_gpio5_state;
    }

    /* Check for GPIO 6 changes (the input you're manually changing) */
    if (current_gpio6_state != last_gpio6_state)
    {
        
        printf("*** GPIO 6 CHANGE #%d: %s -> %s ***\n", 
               gpio6_change_count,
               last_gpio6_state ? "HIGH" : "LOW",
               current_gpio6_state ? "HIGH" : "LOW");

        last_gpio6_state = current_gpio6_state;
    }
    
    /* Check for GPIO 7 (/INT signal) changes */
    if (current_gpio7_state != last_gpio7_state)
    {
        printf("*** GPIO 7 CHANGE #%d: %s -> %s ***\n", 
               gpio7_change_count,
               last_gpio7_state ? "HIGH" : "LOW",
               current_gpio7_state ? "HIGH" : "LOW");

        last_gpio7_state = current_gpio7_state;
    }
}
#endif

#endif
