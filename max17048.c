/*
 * MAX17048 Fuel Gauge Driver for GAP9
 * 
 * This driver provides functions to initialize the MAX17048 fuel gauge
 * and read battery state information including voltage and state of charge.
 */

#include "pmsis.h"
#include "max17048.h"
#include "fal_logging.h"
#include "configurations.h"
#include <stdio.h>
#include <stdint.h>

#ifdef IS_LEFT_CUP
    #include "bluetooth.h"
#endif

// MAX17048 I2C Address (7-bit)
#define MAX17048_ADDR                 0x36
#define I2C_BAUDRATE    (100000)
 
// MAX17048 Register Addresses
#define MAX17048_REG_VCELL            0x02  // Battery voltage
#define MAX17048_REG_SOC              0x04  // State of charge (battery %)
#define MAX17048_REG_MODE             0x06  // Mode register
#define MAX17048_REG_VERSION          0x08  // IC version
#define MAX17048_REG_HIBRT            0x0A  // Hibernation parameters
#define MAX17048_REG_CONFIG           0x0C  // Configuration
#define MAX17048_REG_VALRT            0x14  // Voltage alert thresholds
#define MAX17048_REG_CRATE            0x16  // Charge/discharge rate
#define MAX17048_REG_VRESET_ID        0x18  // Reset voltage and device ID
#define MAX17048_REG_STATUS           0x1A  // Status register

// MAX17048 specific configuration values
#define MAX17048_RESET_CMD            0x5400  // Value to write to reset the chip

// Global variable for the I2C device
static struct pi_device i2c_device;
BatteryGaugeStats batteryGaugeStats;
static uint8_t device_initialized = 0;

uint8_t isMax17048Initialized(void)
{
    return device_initialized;
}

 /* 
 * Initialize the I2C interface for communicating with MAX17048
 * 
 * @param itf: I2C interface number (0-3)
 * @return: 0 if successful, 1 if failed
 */
 static uint8_t max17048_i2c_init(uint8_t itf)
 { 
    // Creating an I2C configuration
    pi_i2c_conf_t i2c_conf;

    pi_i2c_conf_init(&i2c_conf);
    i2c_conf.itf = itf;
    i2c_conf.max_baudrate = I2C_BAUDRATE;  // 100kHz standard I2C speed
    pi_i2c_conf_set_slave_addr(&i2c_conf, MAX17048_ADDR << 1, 0);

    pi_open_from_conf(&i2c_device, &i2c_conf);

    // Open the device
    if (pi_i2c_open(&i2c_device))
    {
        LOG_PRINT("Failed to open I2C device for MAX17048\n");
        return 1;
    }

    return 0;
}
  
/*
* Close the I2C interface
*/
static void max17048_i2c_close(void)
{
    pi_i2c_close(&i2c_device);
}

/*
* Write data to MAX17048 register
* 
* @param reg: Register address
* @param value: 16-bit value to write
* @return: 0 if successful, 1 if failed
*/
static uint8_t max17048_write_reg(uint8_t reg, uint16_t value)
{
    uint8_t buf[3];
    buf[0] = reg;
    buf[1] = (value >> 8) & 0xFF;  // MSB first (big-endian)
    buf[2] = value & 0xFF;         // LSB

    int32_t res = pi_i2c_write(&i2c_device, buf, 3, PI_I2C_XFER_START | PI_I2C_XFER_STOP);
    
    if (res != PI_OK)
    {
        LOG_PRINT("Failed to write to MAX17048 register 0x%02X\n", reg);
        return 1;
    }
    
    return 0;
}

/*
* Read data from MAX17048 register
* 
* @param reg: Register address
* @param value: Pointer to store the read 16-bit value
* @return: 0 if successful, 1 if failed
*/
static uint8_t max17048_read_reg(uint8_t reg, uint16_t *value)
{
    uint8_t write_buf[1] = {reg};
    uint8_t read_buf[2];
    
    // Write register address
    int32_t res = pi_i2c_write(&i2c_device, write_buf, 1, PI_I2C_XFER_START | PI_I2C_XFER_STOP);
    if (res != PI_OK)
    {
        LOG_PRINT("Failed to write register address 0x%02X\n", reg);
        return 1;
    }
    
    // Read register value (2 bytes)
    res = pi_i2c_read(&i2c_device, read_buf, 2, PI_I2C_XFER_START | PI_I2C_XFER_STOP);
    if (res != PI_OK)
    {
        LOG_PRINT("Failed to read from register 0x%02X\n", reg);
        return 1;
    }
    
    // Combine bytes (MSB first - big-endian)
    *value = (read_buf[0] << 8) | read_buf[1];
    
    return 0;
}

/*
* Initialize the MAX17048 fuel gauge
* 
* @param itf: I2C interface number (0-3)
* @return: 0 if successful, 1 if failed
*/
uint8_t max17048_init(uint8_t itf)
{
    #if (defined(IS_LEFT_CUP) && defined(IS_4_3_BOARD)) || (!defined(IS_LEFT_CUP) && defined(IS_4_5_BOARD)) // Left 4.3 or Right 4.5
        uint16_t version;

        // Validate interface parameter (GAP9 has I2C interfaces 0-3)
        if (itf > 3)
        {
            LOG_PRINT("Invalid I2C interface: %d\n", itf);
            return 1;
        }

        // Check if already initialized
        if (device_initialized)
        {
            LOG_PRINT("MAX17048 already initialized\n");
            return 0;
        }

        // Initialize I2C for MAX17048
        if (max17048_i2c_init(itf))
        {
            return 1;
        }
        
        // Read device version to verify communication
        if (max17048_read_reg(MAX17048_REG_VERSION, &version))
        {
            LOG_PRINT("Failed to read MAX17048 version\n");
            max17048_i2c_close();
            return 1;
        }
        
        LOG_PRINT("MAX17048 Version: 0x%04X\n", version);

        // Optional: Reset the device to ensure clean state
        // if (max17048_write_reg(MAX17048_REG_MODE, MAX17048_RESET_CMD))
        // {
        //     LOG_PRINT("Failed to reset MAX17048\n");
        //     max17048_i2c_close();
        //     return 1;
        // }
        // pi_time_wait_us(10000);  // Wait 10ms for reset to complete

        device_initialized = 1;

        batteryGaugeStats.soc = 0;      // set base charge percent
        batteryGaugeStats.voltage = 0;  // set base voltage
        getBatteryGaugeStatsCallback(&batteryGaugeStats);
    #endif
    return 0;
}

/*
* Read the battery voltage from MAX17048
*
* @param voltage: Pointer to store the voltage value in V
* @return: 0 if successful, 1 if failed
*/
uint8_t max17048_get_voltage(float *voltage)
{
    uint16_t vcell;

    // Validate input parameter
    if (voltage == NULL)
    {
        LOG_PRINT("NULL pointer passed to max17048_get_voltage\n");
        return 1;
    }

    // Check if device is initialized
    if (!device_initialized)
    {
        LOG_PRINT("MAX17048 not initialized\n");
        return 1;
    }

    if (max17048_read_reg(MAX17048_REG_VCELL, &vcell))
    {
        return 1;
    }
    
    // Convert to volts (VCELL LSB = 78.125µV)
    *voltage = vcell * 78.125 / 1000000;
    return 0;
}

/*
* Read the state of charge (battery level) from MAX17048
* 
* @param soc: Pointer to store the SOC value in percentage (0-100)
* @return: 0 if successful, 1 if failed
*/
uint8_t max17048_get_soc(float *soc)
{
    uint16_t soc_raw;

    // Validate input parameter
    if (soc == NULL)
    {
        LOG_PRINT("NULL pointer passed to max17048_get_soc\n");
        return 1;
    }

    // Check if device is initialized
    if (!device_initialized)
    {
        LOG_PRINT("MAX17048 not initialized\n");
        return 1;
    }

    if (max17048_read_reg(MAX17048_REG_SOC, &soc_raw))
    {
        return 1;
    }
    
    // SOC is given in units of 1/256%, so divide by 256 to get percentage
    *soc = (float)soc_raw / 256.0f;

    return 0;
}

#if (defined(IS_LEFT_CUP) && defined(IS_4_3_BOARD)) || (!defined(IS_LEFT_CUP) && defined(IS_4_5_BOARD))
void getBatteryGaugeStatsCallback(void *arg) // maybe not call this a callback? .. but it kinda is so idk
{
    BatteryGaugeStats* batStat = (BatteryGaugeStats*)arg;
    BatteryGaugeStats prevStats = *batStat;
    // Read battery voltage
    if (max17048_get_voltage(&batStat->voltage) == 0)
    {
        // LOG_PRINT("Battery Voltage: %f mV\n", batStat->voltage);
        if (batStat->voltage > 3.8)
        {
            // triggerVoicePrompt(PercentFullCharge);
        }
        else if (batStat->voltage > 3.5)
        {
            // triggerVoicePrompt(Percent50);
        }
        else if (batStat->voltage > 3.3)
        {
            // triggerVoicePrompt(Percent25);
        }
        else
        {
            // triggerVoicePrompt(PercentLowBattery);
        }

        if (batStat->voltage <= 3)
        {
            #if defined(IS_4_3_BOARD)
                if (getBtPowerState() == BT_POWER_ON)
                {
                    // Bluetooth Devices operates down to 2.8V recommended software shut off is at 3.0V
                    LOG_PRINT("Hey, you might want to turn off the bt module...\n");
                    btPower(BT_LOW_POWER_SLEEP);
                }
            #endif
        }
        else if (batStat->voltage > 3.1) // put a bit of leway here betweem 3.0 and 3.1 so that if it bounces around a bit it wont trigger a bunch of on and off.
        {
            #if defined(IS_4_3_BOARD)
                if (getBtPowerState() != BT_POWER_OFF && getBtPowerState() == BT_LOW_POWER_SLEEP)
                {
                    btPower(BT_POWER_ON);
                }
            #endif
        }
    }
    else
    {
        LOG_PRINT("Failed to read battery voltage\n");
    }
    
    // Read battery level (State of Charge)
    if (max17048_get_soc(&batStat->soc) == 0)
    {
        LOG_PRINT("Battery Level: %.2f\n", batStat->soc);
    }
    else
    {
        LOG_PRINT("Failed to read battery level\n");
    }


    // Initialize timeout event with callback
    // TODO- for now this is only called on boot
    // pi_evt_callback_no_irq_init(&getBatStats, getBatteryGaugeStatsCallback, batStat);
    // pi_evt_push_delayed_us(&getBatStats, 8000000); // timeout after 30 secs (I think thats what this number is)

}
#endif

/*
* Close the MAX17048 fuel gauge interface
*/
void max17048_close(void)
{
    if (device_initialized)
    {
        max17048_i2c_close();
        device_initialized = 0;
    }
}
