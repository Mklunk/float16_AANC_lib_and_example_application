#include "adc.h"
#include "configurations.h"
#include "fxl6408Config.h"

static pi_device_t* tlv320_device; // Pointer to ADC instance, used for adding config for adc

static adcState currentRightAdcState = ADC_NONE;    
static adcState currentLeftAdcState = ADC_NONE;    

// These static tlv (write, read and check) functions have been pulled the the gap_sdk tlv320.c driver code. They have been include to speed up tlv sleep/wake cycle time
static int32_t __tlv320_write(pi_tlv320_data_t* data, uint8_t addr, uint8_t value)
{
    pi_assert(data);
    uint8_t buffer[2] = {addr, value};
    return pi_i2c_write(&(data->i2c), buffer, 2, PI_I2C_XFER_START | PI_I2C_XFER_STOP);
}

static int32_t __tlv320_read(pi_tlv320_data_t* data, uint8_t addr, uint8_t* read)
{
    pi_assert(data);
    pi_assert(read);
    pi_i2c_write_read(&(data->i2c), &addr, read, 1, 1);
    return PI_OK;
}

static int32_t __tlv320_check(pi_tlv320_data_t* data, uint8_t addr, uint8_t value)
{
    pi_assert(data);
    pi_err_t err = PI_OK;
    uint8_t read = 0x00;
    err = __tlv320_write(data, addr, value);
    if(!err)
    {
        err = __tlv320_read(data, addr, &read);
        if(!err)
        {
            if(read != value)
            {
                err = PI_FAIL;
                TLV320_LOG_ERR("Check failed  [0x%02x]. Expected [0x%02x] Got [0x%02x]\n", addr, value, read);
            }
        }
    }
    return err;
}

/// @brief  Configure this application's input SAI.
///             - Open the TLV320 device
///             - Configure the TLV320, program it and start it.
/// @return Error management
///             @arg PI_OK      No error occured.
///             @arg PI_FAIL    An error occured.
int setupADC(pi_device_t *i2sDevice2)
{
    // Validate input parameter
    if (i2sDevice2 == NULL)
    {
        LOG_PRINT("NULL pointer passed to setupADC\n");
        return PI_FAIL;
    }

    pi_err_t err = PI_OK;
    pi_i2s_conf_t tlv320_i2s_conf; // SAI interface configuration
    #if defined(IS_LEFT_CUP) || defined(IS_4_2_BOARD) || defined(IS_4_3_BOARD) || defined(IS_4_5_BOARD) // includes all left boards and any boards 4.2+

    #if defined(IS_LEFT_CUP) && defined(IS_4_2_BOARD) // only the left board needs to set the enable switch
        // Pull up (PWR_DWN_ADC/EN_Switch) to power the ADC:
        pi_pad_function_set(ADC_ENABLE_SWITCH, PI_PAD_FUNC1);
        pi_gpio_flags_e flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
        pi_gpio_pin_configure(ADC_ENABLE_SWITCH, flags);
    #elif defined(IS_4_5_BOARD)
        setFxl6408PinState(ADC_EN_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull Adc enable high to turn on adc
    #else
        // Not needed for IT4.3 -- Jasper 
    #endif 

    // TLV320 configuration register structure. 
    tlv320_confreg_t tlv320_confreg;
    err = pi_open(PI_ADC_TLV320, &tlv320_device);
    if(err) {LOG_PRINT("Failed to open TLV320 device %u\n", err); return err;}

    // Initialize TLV320 configuration structure according to registers default values
    pi_tlv320_confreg_init(&tlv320_confreg);

    tlv320_confreg.sleep.areg      = TLV320_AREG_SELECT_INTERNAL;   // Audio Addon's TLV320 is powered under 3.3 Volts. According to the datasheet, the AREG bit must be set to 1 to use the internal regulator.
    tlv320_confreg.sleep.sleep_enz = TLV320_SLEEP_MODE_DISABLE;     // By default, the TLV320 is in sleep mode. Disable to wakeup.
    tlv320_confreg.asi.mode      = TLV320_SLAVE_MODE;               // The TLV320 is in SLAVE mode. The Bitclock and Frame Clock is provided by GAP9.
    tlv320_confreg.asi.format    = TLV320_ASI_FORMAT_TDM;
    tlv320_confreg.asi.wlen      = TLV320_ASI_WLEN_32;
    tlv320_confreg.bias.adc_fscale = TLV320_ADC_FSCALE_VREF_2_5_V;
    tlv320_confreg.bias.mbias_val  = TLV320_MBIAS_VREF;
    tlv320_confreg.dsp.hpf         = TLV320_HPF_CUTOFF_0_008_FS;


    #ifdef IS_LEFT_CUP
    // Channel 4 on the ADC is where the Boom Mic lives.
    uint8_t boomMicAdcChannel = BOOM_MIC_ADC_CHANNEL;
    tlv320_confreg.gpi[boomMicAdcChannel].cfg = TLV320_GPI_DISABLED;
    tlv320_confreg.gpo[boomMicAdcChannel].cfg = TLV320_GPO_DISABLED;
    tlv320_confreg.channel[boomMicAdcChannel].in_ch_en       = TLV320_CH_IN_ENABLED;       // enable channel input
    tlv320_confreg.channel[boomMicAdcChannel].asi_out_en     = TLV320_CH_ASI_OUT_ENABLED;  // enable channel output
    tlv320_confreg.channel[boomMicAdcChannel].asi.slot       = TLV320_CH_TDM_SLOT(BOOM_MIC_TDM_SLOT);      // the adc does some weird math, their slot 2 corresponds to gap9's slot 3 and so on note: for TDM8 their 7= i2s's 0 and for TDM4
    tlv320_confreg.channel[boomMicAdcChannel].src            = TLV320_CH_INSRC_AN_SINGLE_ENDED;
    tlv320_confreg.channel[boomMicAdcChannel].type           = TLV320_CH_TYPE_MIC;
    tlv320_confreg.channel[boomMicAdcChannel].gain           = TLV320_CH_GAIN(BOOM_MIC_GAIN);
    tlv320_confreg.channel[boomMicAdcChannel].digital_volume = TLV320_CH_DIGITAL_VOLUME(BOOM_MIC_VOLUME);
    tlv320_confreg.channel[boomMicAdcChannel].impedance      = TLV320_CH_Z_2_5_KOHMS;
    tlv320_confreg.channel[boomMicAdcChannel].coupling       = TLV320_CH_AC;

    // Channel 3 on the ADC is where the Bluetooth Module lives.
    uint8_t bluetoothAdcChannel = BLUETOOTH_ADC_CHANNEL;
    tlv320_confreg.gpi[bluetoothAdcChannel].cfg = TLV320_GPI_DISABLED;
    tlv320_confreg.gpo[bluetoothAdcChannel].cfg = TLV320_GPO_DISABLED;
    tlv320_confreg.channel[bluetoothAdcChannel].in_ch_en       = TLV320_CH_IN_ENABLED;       // enable channel input
    tlv320_confreg.channel[bluetoothAdcChannel].asi_out_en     = TLV320_CH_ASI_OUT_ENABLED;  // enable channel output
    tlv320_confreg.channel[bluetoothAdcChannel].asi.slot       = TLV320_CH_TDM_SLOT(BLUETOOTH_TDM_SLOT);
    tlv320_confreg.channel[bluetoothAdcChannel].src            = TLV320_CH_INSRC_AN_DIFF;
    tlv320_confreg.channel[bluetoothAdcChannel].type           = TLV320_CH_TYPE_MIC;
    tlv320_confreg.channel[bluetoothAdcChannel].gain           = TLV320_CH_GAIN(BLUETOOTH_GAIN);
    tlv320_confreg.channel[bluetoothAdcChannel].digital_volume = TLV320_CH_DIGITAL_VOLUME(BLUETOOTH_VOLUME);
    tlv320_confreg.channel[bluetoothAdcChannel].impedance      = TLV320_CH_Z_2_5_KOHMS;
    tlv320_confreg.channel[bluetoothAdcChannel].coupling       = TLV320_CH_AC;

    #else // 4.2+ right boards
    uint8_t radioAdcChannel = RADIO_ADC_CHANNEL;
    tlv320_confreg.gpi[radioAdcChannel].cfg = TLV320_GPI_DISABLED;
    tlv320_confreg.gpo[radioAdcChannel].cfg = TLV320_GPO_DISABLED;
    tlv320_confreg.channel[radioAdcChannel].in_ch_en       = TLV320_CH_IN_ENABLED;       // enable channel input
    tlv320_confreg.channel[radioAdcChannel].asi_out_en     = TLV320_CH_ASI_OUT_ENABLED;  // enable channel output
    tlv320_confreg.channel[radioAdcChannel].asi.slot       = TLV320_CH_TDM_SLOT(RADIO_TDM_SLOT);
    tlv320_confreg.channel[radioAdcChannel].src            = TLV320_CH_INSRC_AN_SINGLE_ENDED;
    tlv320_confreg.channel[radioAdcChannel].type           = TLV320_CH_TYPE_LINE; // might be line
    tlv320_confreg.channel[radioAdcChannel].gain           = TLV320_CH_GAIN(RADIO_GAIN);
    tlv320_confreg.channel[radioAdcChannel].digital_volume = TLV320_CH_DIGITAL_VOLUME(RADIO_VOLUME);
    tlv320_confreg.channel[radioAdcChannel].impedance      = TLV320_CH_Z_2_5_KOHMS;
    tlv320_confreg.channel[radioAdcChannel].coupling       = TLV320_CH_AC; // might be ac

    uint8_t extRadioAdcChannel = EXT_RADIO_ADC_CHANNEL;
    tlv320_confreg.gpi[extRadioAdcChannel].cfg = TLV320_GPI_DISABLED;
    tlv320_confreg.gpo[extRadioAdcChannel].cfg = TLV320_GPO_DISABLED;
    tlv320_confreg.channel[extRadioAdcChannel].in_ch_en       = TLV320_CH_IN_ENABLED;       // enable channel input
    tlv320_confreg.channel[extRadioAdcChannel].asi_out_en     = TLV320_CH_ASI_OUT_ENABLED;  // enable channel output
    tlv320_confreg.channel[extRadioAdcChannel].asi.slot       = TLV320_CH_TDM_SLOT(EXT_RADIO_TDM_SLOT);
    tlv320_confreg.channel[extRadioAdcChannel].src            = TLV320_CH_INSRC_AN_DIFF;
    tlv320_confreg.channel[extRadioAdcChannel].type           = TLV320_CH_TYPE_MIC; // might be line
    tlv320_confreg.channel[extRadioAdcChannel].gain           = TLV320_CH_GAIN(EXT_RADIO_GAIN);
    tlv320_confreg.channel[extRadioAdcChannel].digital_volume = TLV320_CH_DIGITAL_VOLUME(EXT_RADIO_VOLUME);
    tlv320_confreg.channel[extRadioAdcChannel].impedance      = TLV320_CH_Z_2_5_KOHMS;
    tlv320_confreg.channel[extRadioAdcChannel].coupling       = TLV320_CH_AC; // might be ac
    #endif

    // Power savings measures - Turn off unused channels
    tlv320_confreg.channel[UNUSED_CHANNEL_0].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    #ifdef IS_LEFT_CUP
        tlv320_confreg.channel[UNUSED_CHANNEL_1].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
        // tlv320_confreg.channel[BOOM_MIC_CH2].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
        // tlv320_confreg.channel[BLUETOOTH_CH3].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    #else
        // tlv320_confreg.channel[INT_RADIO_CH1].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
        // tlv320_confreg.channel[EXT_RADIO_CH2].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
        tlv320_confreg.channel[UNUSED_CHANNEL_3].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    #endif
    tlv320_confreg.channel[UNUSED_CHANNEL_4].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    tlv320_confreg.channel[UNUSED_CHANNEL_5].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    tlv320_confreg.channel[UNUSED_CHANNEL_6].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input
    tlv320_confreg.channel[UNUSED_CHANNEL_7].in_ch_en       = TLV320_CH_IN_DISABLED;       // disable channel input

    // Program TLV320 configure
    err =  pi_tlv320_configure(tlv320_device, &tlv320_confreg);
    if(err) { PI_LOG_ERR("ssm6515_pcm_from_mic", "Failed to configure TLV320 device\n"); return err; }
   
    // Start the TLV320 
    err =  pi_tlv320_start(tlv320_device);
    if(err) { PI_LOG_ERR("ssm6515_pcm_from_mic", "Failed to start TLV320 device\n"); return err; }

    #endif
   
    pi_i2s_conf_init(&tlv320_i2s_conf);
    tlv320_i2s_conf.frame_clk_freq = SAMPLING_FREQUENCY;
    tlv320_i2s_conf.itf            = 2;//((pi_tlv320_conf_t*)(tlv320_device->config))->sai_itf;
    tlv320_i2s_conf.slot_width     = TDM_WORD_SIZE;
    tlv320_i2s_conf.channels       = TDM_NUM_CHANS;

    // // The TLV320 is configured as a slave. GAP9 is providing clocks
    #if defined(IS_LEFT_CUP) || defined(IS_RIGHT_W_FAST_REF) 
    tlv320_i2s_conf.options        = PI_I2S_OPT_FULL_DUPLEX  |
                                        PI_I2S_OPT_INT_CLK      |
                                        PI_I2S_OPT_INT_WS       |
                                        PI_I2S_OPT_WS_POLARITY_FALLING_EDGE |
                                        PI_I2S_OPT_REF_CLK_FAST;
    #else
    tlv320_i2s_conf.options =
        PI_I2S_OPT_EXT_CLK |
        PI_I2S_OPT_EXT_WS |
        PI_I2S_OPT_FULL_DUPLEX|
        PI_I2S_OPT_WS_POLARITY_FALLING_EDGE;
        //PI_I2S_OPT_REF_CLK_FAST;
    #endif
    tlv320_i2s_conf.ws_delay       = ADC_WS_DELAY;
    tlv320_i2s_conf.ws_type        = ADC_WS_TYPE;

    pi_open_from_conf(i2sDevice2, &tlv320_i2s_conf);
    err = pi_i2s_open(i2sDevice2);

    #ifdef IS_LEFT_CUP
        currentLeftAdcState = ADC_WAKE;    
    #else // Right Cup
        currentRightAdcState = ADC_WAKE;    
    #endif
    
    if(err) { LOG_PRINT("Failed to open input I2S device\n"); return err; }

    return err;
}

int sleepADC()
{
    // pi_assert(tlv320_device);
    // pi_assert(tlv320_device->data);
    // pi_err_t err = PI_OK;
    // pi_tlv320_data_t* data = (pi_tlv320_data_t*)tlv320_device->data;
    // tlv320_register_sleep_cfg_t sleep_cfg = {0};
    // sleep_cfg.sleep_enz      = TLV320_SLEEP_MODE_ENABLE;
    // sleep_cfg.areg_select    = TLV320_AREG_SELECT_INTERNAL;
    // err += __tlv320_check(data, TLV320_SLEEP_CFG,      sleep_cfg.raw);
    return 1;//err;
}

int wakeADC()
{
    // pi_assert(tlv320_device);
    // pi_assert(tlv320_device->data);
    // pi_err_t err = PI_OK;
    // pi_tlv320_data_t* data = (pi_tlv320_data_t*)tlv320_device->data;
    // tlv320_register_sleep_cfg_t sleep_cfg = {0};
    // sleep_cfg.sleep_enz      = TLV320_SLEEP_MODE_DISABLE;
    // sleep_cfg.areg_select    = TLV320_AREG_SELECT_INTERNAL;
    // err += __tlv320_check(data, TLV320_SLEEP_CFG,      sleep_cfg.raw);
    return 1;//err;
}

adcState getRightAdcState()
{
    return currentRightAdcState;
}

adcState getLeftAdcState()
{
    return currentLeftAdcState;
}

void setRightAdcState(adcState rightAdcState)
{
    currentRightAdcState = rightAdcState;
    return;
}

void setLeftAdcState(adcState leftAdcState)
{
    currentLeftAdcState = leftAdcState;
    return;
}