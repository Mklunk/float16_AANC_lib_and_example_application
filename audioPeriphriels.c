#include "pmsis.h"
#include "configurations.h"
#include "volume.h"
#include "sfu_pmsis_runtime.h"
#include "dac.h"

static pi_device_t  i2s_device[NUM_SAI_PORTS];

#ifdef IS_3_7_BOARD
extern pi_device_t* ssm6515_device;

pi_err_t open_dac(void)
{
    pi_err_t err = PI_OK;

    #ifdef IS_LEFT_CUP
    if(PI_OK != pi_open(PI_DAC_SSM6515_LEFT, &ssm6515_device))
    {
        err = PI_FAIL;
        PI_LOG_ERR("SSM6515 PDM from mic", "Failed to open SSM6515 devices\n");
    }
    #else
    if(PI_OK != pi_open(PI_DAC_SSM6515_RIGHT, &ssm6515_device))
    {
        err = PI_FAIL;
        PI_LOG_ERR("SSM6515 PDM from mic", "Failed to open SSM6515 devices\n");
    }
    #endif
    return err;
}
#endif

// SETTING UP PDM STREAM
pi_err_t setup_PDM_stream(int sai_channel)
{
    pi_err_t err = PI_OK;
    {
        pi_i2s_conf_t i2s_conf;
        pi_i2s_conf_init(&i2s_conf);

        i2s_conf.options        = PI_I2S_OPT_REF_CLK_FAST;
        i2s_conf.frame_clk_freq = PDM_FREQUENCY; 
        i2s_conf.itf            = (sai_channel);
        i2s_conf.mode           = PI_I2S_MODE_PDM;

        switch (sai_channel)
        {
        case SAI0:
            i2s_conf.pdm_direction  = SAI_0_PDM_DIRECTION;
            break;
        case SAI1:
            i2s_conf.pdm_direction  = SAI_1_PDM_DIRECTION;
            break;
        case SAI2:
            i2s_conf.pdm_direction  = SAI_2_PDM_DIRECTION;
            break;
        default:
            LOG_PRINT("Error: invalid pdm channel");
            return PI_FAIL;
        }

        pi_open_from_conf(&i2s_device[(sai_channel)], &i2s_conf);
        if (PI_OK != pi_i2s_open(&i2s_device[(sai_channel)]))   {   err = PI_FAIL;  LOG_PRINT("Failed to open I2S device\n");  }
    }
    return err;
}

pi_err_t closeSAIPorts(void)
{
    pi_err_t err = PI_OK;

    err += pi_i2s_close(&i2s_device[2]);
    err += pi_i2s_close(&i2s_device[1]);
    err += pi_i2s_close(&i2s_device[0]);

    return err;
}

pi_err_t I2STransmissionHandler(uint32_t startStopCmd)
{
    pi_err_t err = PI_OK;

    if (startStopCmd == PI_I2S_IOCTL_STOP)
    {
        err += pi_i2s_ioctl(&i2s_device[1], startStopCmd, NULL);
        err += pi_i2s_ioctl(&i2s_device[0], startStopCmd, NULL);
    }
    else if (startStopCmd == PI_I2S_IOCTL_START)
    {
        err += pi_i2s_ioctl(&i2s_device[2], startStopCmd, NULL);
        err += pi_i2s_ioctl(&i2s_device[0], startStopCmd, NULL);
        err += pi_i2s_ioctl(&i2s_device[1], startStopCmd, NULL);

        for (int i = 2; i < 11; i++)
        {
            pi_time_wait_us(62500);
            pi_sfu_volume_set(SYSTEM_VOL_ID, getAudioTaperValue(i), -20);
        }
    }
    else
    {
        LOG_PRINT("undefined cmd\n");
    }

    return err;
}

pi_device_t* getI2sDevice(int sai_channel)
{
    return &i2s_device[sai_channel];
}
