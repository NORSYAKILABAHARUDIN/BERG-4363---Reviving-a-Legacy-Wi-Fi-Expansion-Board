/*
 * wifi_at.c
 *
 *  Created on: Dec 10, 2026
 *      Author: OEM
 */



#include "wifi_at.h"
#include "wifi_uart.h"
#include "usart.h"
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

extern UART_HandleTypeDef huart1;
/* Send AT command through USART1 */
bool WiFi_SendCmd(const char *cmd)
{
    HAL_StatusTypeDef status;

    status = HAL_UART_Transmit(&huart1,
                               (uint8_t *)cmd,
                               strlen(cmd),
                               1000);

    return (status == HAL_OK);
}


/* Wait for expected response from Wi-Fi module */
bool WiFi_WaitResponse(const char *expected,
                       uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();

    char response[256] = {0};
    uint16_t index = 0;
    uint8_t received;

    while ((HAL_GetTick() - start_time) < timeout_ms)
    {
        while (WiFiUART_ReadByte(&received))
        {
            if (index < sizeof(response) - 1)
            {
                response[index++] = (char)received;
                response[index] = '\0';
            }

            /* Check expected response */
            if (strstr(response, expected) != NULL)
            {
                return true;
            }

            /* Check error response */
            if (strstr(response, "ERROR") != NULL)
            {
                return false;
            }
        }
    }

    /* Timeout */
    return false;
}


/* Reset Wi-Fi module */
bool WiFi_Reset(void)
{
    /*
     * Reset GPIO implementation will be added
     * after confirming the module reset pin
     * and its active polarity.
     */

    return false;
}
