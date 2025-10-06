#include "uartFlash.h"
#include "uartConfig.h"
#include "fal_logging.h"

pi_evt_t update_evt, uartRxFlasherCmdEvt;
pi_device_t *uart_flasher_flash = NULL;
uint8_t g_flasher_cmd_header[9] = {0};
int8_t g_flasher_cmd_exec_first = 1;

static void uart_flasher_run(pi_device_t *flash, uint8_t *buff, uint32_t flash_addr, uint32_t size)
{
    /* Note: to prevent erasing data previously writed, be sure that size is a
     * multiple of 16 (flash sector size = 16 bytes).
     * Otherwise when you will be back in this function with the next part of
     * file you want to flash, you will erase some bytes that you previously
     * write, and that are in the same sector of your flash address.
     */
    pi_flash_erase(flash, flash_addr, size);
    pi_flash_program(flash, flash_addr, (void*) buff, size);
}

int32_t uart_flasher(uint32_t flash_type, uint8_t *buff, uint32_t flash_addr, uint32_t size, uint32_t cont)
{

    if (pi_open(flash_type,&uart_flasher_flash))
    {
        return -1;
    }

    uart_flasher_run(uart_flasher_flash, buff, flash_addr, size);
    
    if(!cont)
    {
        pi_close(flash_type);
        uart_flasher_flash = NULL;
    }
    return 0;
}

void flash_update_cb(void *arg)
{
    (void)arg;
}

void flasher_cmd_exec_cb(void *arg)
{
    uint8_t uartCmd = uartRxParseBufferUart0[1];
    uint8_t uartSubCmd = uartRxParseBufferUart0[2];

    if (uartCmd == UartFlashMode)
    {
        if(g_flasher_cmd_exec_first)
        {
            pi_evt_push(&update_evt);
            g_flasher_cmd_exec_first = 0;
        }
        int32_t ret = -1;
        uint8_t ack[4] = {0x47, 0x41, 0xFD, 0xA};
        uint8_t set_and_rdy[4] = {0x47, 0x41, 0xFE, 0xA};
        uint8_t success[4] = {0x47, 0x41, 0xFB, 0xA};
        uint8_t failure[4] = {0x47, 0x41, 0xFF, 0xA};

        uint32_t payload_size = ((uint32_t)g_flasher_cmd_header[3]<<8)
            | g_flasher_cmd_header[4];

        uint8_t *payload = NULL;
        uint8_t footer[6];

        uint32_t flash_type = -1;
        switch (g_flasher_cmd_header[2])
        {
            case PI_CLI_CMD_FLASHER_MRAM:
                flash_type = PI_FLASH_MRAM;
                break;
                // OSPI also covers Quad spi
            // case PI_CLI_CMD_FLASHER_OSPI_FLASH:
            //     flash_type = PI_FLASH_DEFAULT;
            //     break;
            default:
                LOG_PRINT("[%s:%d] Error, wrong command\n",__func__,__LINE__);
                ret = g_flasher_cmd_header[2];
                goto out;
        }

        payload_size++; // Hack on the size. See utils/host_gap_cli/clisender/dialog.cpp for more details.

        uint32_t offset = (g_flasher_cmd_header[5]<<24)
            | (g_flasher_cmd_header[6]<<16)
            | (g_flasher_cmd_header[7]<<8)
            | g_flasher_cmd_header[8];

        /* Get Payload */

        payload = (uint8_t *) pi_l2_malloc(payload_size);
        if (payload == NULL)
        {
            LOG_PRINT("[%s:%d] Payload alloc failed\n",__func__,__LINE__);
            ret = 2;
            goto out;
        }
        pi_evt_t evt;
        pi_evt_sig_init(&evt);
        pi_uart_read_async(getUart0(), payload, payload_size, &evt);
        sendUart0(set_and_rdy, 4);
        pi_evt_wait(&evt);

        /* Get footer */

        pi_evt_sig_init(&evt);
        pi_uart_read_async(getUart0(), footer, 6, &evt);
        sendUart0(set_and_rdy, 4);
        pi_evt_wait(&evt);

        if (footer[0] != 0x50)
        {
            ret = 4;
            goto out;
        }

        /*
         * Calculating the checksum and checking it
         */

        uint32_t checksum = 0;
        for (uint8_t i = 0; i < 9; i++)
        {
            checksum += g_flasher_cmd_header[i];
        }
        for (uint32_t i = 0; i < payload_size; i++)
        {
            checksum += payload[i];
        }
        checksum += footer[0] + footer[1];

        uint32_t crc = (footer[2]<<24) | (footer[3]<<16) | (footer[4]<<8) | footer[5];
        if (checksum != crc)
        {
            ret = 3;
            goto out;
        }

        /*
         * CRC check OK
         */

        /* Start flasher */

        ret = uart_flasher(flash_type, payload, offset, payload_size,footer[1]);

out:

        /* Free */

        pi_l2_free(payload, payload_size);
        if(ret != 0)
        {
            uint8_t dummy[4] = {0};
            pi_evt_t dummy_wait;
            pi_evt_sig_init(&dummy_wait);
            pi_uart_read_async(getUart0(), &dummy, 4, &dummy_wait);
            // get ready to retry
            pi_uart_read_async(getUart0(), g_flasher_cmd_header, 9, &uartRxFlasherCmdEvt);
            if(ret == -1)
            {
                sendUart0(failure, 4);
            }
            else
            {
                failure[2] = (int8_t)ret;
                sendUart0(failure, 4);
            }
            pi_evt_wait(&dummy_wait);
            return;
        }

        /* Return */
        if(!footer[1])
        { // command is done
            sendUart0(success, 4);
            // we're done, just block here until restart
            while(1);
        }
        else
        { // command continues
            // ready to reload the header for next chunk
            uint8_t dummy[4] = {0};
            pi_evt_t dummy_wait;
            pi_evt_sig_init(&dummy_wait);
            pi_uart_read_async(getUart0(), &dummy, 4, &dummy_wait);
            pi_uart_read_async(getUart0(), g_flasher_cmd_header, 9, &uartRxFlasherCmdEvt);
            sendUart0(set_and_rdy, 4);
            pi_evt_wait(&dummy_wait);
        }
    }
}

void initializeFlasherCallbacks()
{
    pi_evt_callback_no_irq_init(&update_evt, flash_update_cb, NULL);
    pi_evt_callback_no_irq_init(&uartRxFlasherCmdEvt, flasher_cmd_exec_cb, (void*)NULL);
}