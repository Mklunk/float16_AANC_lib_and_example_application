#ifndef __CONFIGURATIONS_H__
#define __CONFIGURATIONS_H__

// ************ Overall Code Config *************************************
#include "fal_logging.h"
// Set firmware to be for Left or Right cup
    // GO TO MENUCONFIG->Elephant Menu->Cup Selection to choose cup //
    #ifndef IS_LEFT_CUP
        // IS_LEFT_CUP can be defined via build system (menuconfig)
        // If not defined there, uncomment the line below to set it here:
        // #define IS_LEFT_CUP
    #endif

// Sets the board version. The code will default to the most recent board version (rn 3.9), but if the below line is uncommented it will instead initialize peripherials required for 3.7. 
// #define IS_3_7_BOARD    // To set code to work with the 3.7 board uncomment this
// #define IS_3_97_BOARD // the 3.97 bluetooth Left board moves the fb mic to sai 1. This will need to be uncommented when working with this board. (still need to also uncomment the IS_LEFT_CUP)
// #define IS_4_2_BOARD
// #define IS_4_25_BOARD
// #define IS_RIGHT_W_FAST_REF
// #define IS_4_3_BOARD
#define IS_4_5_BOARD

#define BT_OFF
#define MUTE_FEATURE_OFF

// SAI CONFIGURATIONS
#define SAI_ID                              (48)
#define SAI_SCK(itf)                        (SAI_ID + (itf*4) + 0)
#define SAI_WS(itf)                         (SAI_ID + (itf*4) + 1)
#define SAI_SDI(itf)                        (SAI_ID + (itf*4) + 2)
#define SAI_SDO(itf)                        (SAI_ID + (itf*4) + 3)

#define NUM_SAI_PORTS                       (3)
#define SAI0                                (0)
#define SAI1                                (1)
#define SAI2                                (2)

#define DAC_OUTPUT_SAI_PORT                 (SAI1)
#define TDM_SAI_PORT                        (SAI2)
#define SAI_2_PDM_DIRECTION                 (0b10)
#define DAC_OUTPUT_SAI_PORT_IS_OUTPUT       (1)

#if defined(IS_3_97_BOARD)  
    #define SAI_0_PDM_DIRECTION             (0b01)
    #define SAI_1_PDM_DIRECTION             (0b01)
    #define FF_SAI_PORT                     (SAI0)
    #define FB_SAI_PORT                     (SAI1)
    #define FFF_SAI_CHANNEL                 (0)
    #define BFF_SAI_CHANNEL                 (1)
    #define FB_SAI_CHANNEL                  (1)
    #define DAC_OUTPUT_SAI_PORT_CHANNEL_ID  (1)
    #define SPEAKER_DAC_EN                  (PI_PAD_068)
    #define BT_DAC_EN                       (PI_PAD_067)
#elif defined(IS_4_2_BOARD)
    #define SAI_0_PDM_DIRECTION             (0b10)
    #define SAI_1_PDM_DIRECTION             (0b10)
    #define FF_SAI_PORT                     (SAI1)
    #define FB_SAI_PORT                     (SAI0)
    #define FFF_SAI_CHANNEL                 (3)
    #define BFF_SAI_CHANNEL                 (2)
    #define FB_SAI_CHANNEL                  (2)
    #define DAC_OUTPUT_SAI_PORT_CHANNEL_ID  (0)
    #define I2C_INTERFACE                   (1)
    #define RED_LED_GPIO                    (PI_PAD_046)
    #define BLUE_LED_GPIO                   (PI_PAD_047)
#elif defined(IS_4_3_BOARD)
    // unchanged from 4.2:
    #define SAI_0_PDM_DIRECTION             (0b10)
    #define SAI_1_PDM_DIRECTION             (0b10)
    #define FF_SAI_PORT                     (SAI1)
    #define FB_SAI_PORT                     (SAI0)
    #define FFF_SAI_CHANNEL                 (3)
    #define BFF_SAI_CHANNEL                 (2)
    #define FB_SAI_CHANNEL                  (2)
    #define DAC_OUTPUT_SAI_PORT_CHANNEL_ID  (0)
    // changed/new:
    #define I2C_INTERFACE                   (1)
    #define RESET_PIN_GPIO       (PI_PAD_007)
    #define BT_WAKEUP                   (PI_PAD_000)
    #define BUTTON_PTT_GPIO             (PI_PAD_038)
    #ifdef IS_LEFT_CUP
        #define SPEAKER_DAC_EN              (PI_PAD_033)
        #define FAST_REF_EN                 (PI_PAD_006)
        #define RIGHT_UART_RESET            (PI_PAD_007)
        #define H2H_UART_TX                 (PI_PAD_044)
        #define H2H_UART_RX                 (PI_PAD_060) 

    #else // right cup
        #define RADIO_SLEEP                     (PI_PAD_088) // 0 = SLEEP
        #define RADIO_POWER_LEVEL               (PI_PAD_089) // gpio 1 = low power
        #define PTT_ROUTING_SELECT              (PI_PAD_009) // 0 = internal, 1 = external
        #define SPEAKER_DAC_EN              (PI_PAD_006)
        #define RED_LED                     (PI_PAD_006)
        #define H2H_UART_TX                 (PI_PAD_060) // J3->K4
        #define H2H_UART_RX                 (PI_PAD_044) // J4

    #endif
#elif defined(IS_4_5_BOARD)
    // unchanged from 4.2:
    #define ANC_GRAPH                       (0)
    #define TRANSPARENCY_GRAPH              (1)
    #define MIC_TEST_GRAPH                  (2)
    #define TDM_GRAPH                       (5)
    #define CUR_GRAPH                       (6)
    #define PREV_GRAPH                      (7)
    #define SAI_0_PDM_DIRECTION             (0b10)
    #define SAI_1_PDM_DIRECTION             (0b10)
    #define FF_SAI_PORT                     (SAI1)
    #define FB_SAI_PORT                     (SAI0)
    #define FFF_SAI_CHANNEL                 (3)
    #define BFF_SAI_CHANNEL                 (2)
    #define FB_SAI_CHANNEL                  (2)
    #define DAC_OUTPUT_SAI_PORT_CHANNEL_ID  (0)
    #define DEFAULT_UART0_TX                (PI_PAD_061)
    #define DEFAULT_UART0_RX                (PI_PAD_060)
    #define JTAG_UART4_TX                   (PI_PAD_083)
    #define JTAG_UART4_RX                   (PI_PAD_082)

    #define UART0_BAUDRATE  (115200)
    #define UART3_BAUDRATE  (9600)
    #define UART4_BAUDRATE  (9600)

    #define H2H_UART_LINE                   (0)
    #define BT_UART_LINE                    (2)
    #define RADIO_UART_LINE                 (2)
    #define USBC_UART_LINE                  (3)
    #define JTAG_UART_LINE                  (4)

    #define H2H_UART_TX                     (PI_PAD_044)
    #define H2H_UART_RX                     (PI_PAD_060) 
    // changed/new:
    #define UART2_RX                        (PI_PAD_063)
    #define UART2_TX                        (PI_PAD_062)
    #define I2C_INTERFACE                   (1)
    #define BUTTON_PTT_GPIO                 (PI_PAD_033)

    #define SYSTEM_VOL_ID                   (0)
    #define EXT_RADIO_VOL_ID                (6)
    #define INT_RADIO_VOL_ID                (7)
    #define BOOM_MIC_VOL_ID                 (8)
    #define BLUETOOTH_VOL_ID                (9)
    #define AUDIO_CABLE_VOL_ID              (10)
    #define TDM_BOOM_VOL_ID                 (11)
    #define TDM_PDM_VOL_ID                  (12)
    #define TONE_VOL_ID                     (13)

    #ifdef IS_LEFT_CUP
        #define FAST_REF_EN                 (PI_PAD_043) // turn on is already handled in the hardware, but to turn off could pull this low
        #define RESET_PIN_GPIO              (PI_PAD_000) 
        #define POWER_CTRL                  (PI_PAD_035)      

        #define BT_RST_expandGpio           (0)
        #define ADC_EN_expandGpio           (1)
        #define BT_WAKE_expandGpio          (2)
        #define DAC_EN_expandGpio           (3)
        #define LED_expandGpio              (4)

    #else // right cup
        #define RED_LED                     (PI_PAD_006)
        #define UART3_RX_UsbC               (PI_PAD_035) // This is the pad we are remapping uart3Rx to.
        #define UART3_TX_UsbC               (PI_PAD_043) // This is the pad we are remapping uart3Tx to.
        #define RED_LED_GPIO                (PI_PAD_005)
        #define GREEN_LED_GPIO              (PI_PAD_002)

        #define DAC_EN_expandGpio           (0)
        #define ADC_EN_expandGpio           (1)
        #define RADIO_PD_expandGpio         (3)
        #define PTT_SEL_expandGpio          (4)
        #define STAT1_expandGpio            (5)
        #define STAT2_expandGpio            (6)
        #define GAGUE_ALERT_expandGpio      (7)

    #endif
#else
    #define SAI_0_PDM_DIRECTION             (0b11)
    #define SAI_1_PDM_DIRECTION             (0b01)
    #define FF_SAI_PORT                     (SAI0)
    #define FB_SAI_PORT                     (SAI0)
    #define FFF_SAI_CHANNEL                 (0)
    #define BFF_SAI_CHANNEL                 (1)
    #define FB_SAI_CHANNEL                  (2)
    #define DAC_OUTPUT_SAI_PORT_CHANNEL_ID  (1)
    #define SPEAKER_DAC_EN                  (PI_PAD_068)
#endif

// SFU CONFIGURATION PARAMETERS
#define SAMPLING_FREQUENCY                  (48000) 
#define SFU_UPSAMPLING_FACTOR               (64)
#define PDM_FREQUENCY                       (SAMPLING_FREQUENCY * SFU_UPSAMPLING_FACTOR)
#define SFU_CLOCK_SPEED                     (370000000)

// TDM Config:
#define TDM_WORD_SIZE                       (32)
#define TDM_NUM_CHANS                       (8)

// Thread Config:
#define NB_THREADS_RIGHT_CUP 5
#define NB_THREADS_LEFT_CUP 4

// General settings for app:

// Structs:
typedef struct
{
    uint32_t loop;
} thread_argument_t;

static void sai_pad_init(uint8_t sai_id)
{
    pi_pad_function_set(SAI_SCK(sai_id), PI_PAD_FUNC0);
    pi_pad_function_set(SAI_SDI(sai_id), PI_PAD_FUNC0);
    pi_pad_function_set(SAI_SDO(sai_id), PI_PAD_FUNC0);
    pi_pad_function_set(SAI_WS(sai_id),  PI_PAD_FUNC0);
}

typedef enum {
    FAL_EVT_BLOCK,
    FAL_EVT_UNBLOCK,
    FAL_EVT_ARM
} FalEvtAction;

#endif // __CONFIGURATIONS_H__