
#include "wifi_uart.h"
#include "string.h"

extern UART_HandleTypeDef huart1;

static uint8_t rx_byte;
static WiFiBuffer wifi_rx_buffer;

/* TIER 3 - WIND EVENT DETECTION */

static volatile uint8_t wifi_events = 0;

static const char wind_prefix[] = "+WIND:";

static uint8_t wind_prefix_index = 0;
static uint8_t wind_reading_number = 0;
static uint16_t wind_number = 0;


/* Process WIND event without consuming ring buffer */

static void WiFiUART_ParseWIND(uint8_t data)
{
    if (wind_reading_number)
    {
        if (data >= '0' && data <= '9')
        {
            if (wind_number < 1000)
            {
                wind_number =
                    (wind_number * 10) + (data - '0');
            }
        }
        else if (data == ':')
        {
            switch (wind_number)
            {
                case 24:
                    wifi_events |= WIFI_EVENT_CONNECTED;
                    break;

                case 30:
                case 33:
                case 38:
                case 40:
                case 41:
                    wifi_events |= WIFI_EVENT_DISCONNECTED;
                    break;

                case 58:
                    wifi_events |= WIFI_EVENT_SOCKET_CLOSED;
                    break;

                default:
                    break;
            }

            wind_reading_number = 0;
            wind_number = 0;
        }
        else
        {
            wind_reading_number = 0;
            wind_number = 0;
        }

        return;
    }

    if (data == wind_prefix[wind_prefix_index])
    {
        wind_prefix_index++;

        if (wind_prefix_index >= sizeof(wind_prefix) - 1)
        {
            wind_prefix_index = 0;
            wind_reading_number = 1;
            wind_number = 0;
        }
    }
    else
    {
        wind_prefix_index = (data == '+') ? 1 : 0;
    }
}


/* Start UART reception */

HAL_StatusTypeDef WiFiUART_Start(void)
{
    WiFiBuffer_Init(&wifi_rx_buffer);

    wifi_events = 0;
    wind_prefix_index = 0;
    wind_reading_number = 0;
    wind_number = 0;

    return HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}


/* UART receive interrupt callback */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        /* Detect WIND events */
        WiFiUART_ParseWIND(rx_byte);

        /* Store received byte */
        WiFiBuffer_Write(&wifi_rx_buffer, rx_byte);

        /* Receive next byte */
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}


/* Restart reception after UART error */

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        HAL_UART_AbortReceive(&huart1);

        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}


/* Do not consume buffer here.
   WIND parsing is performed in the interrupt callback. */

void WiFiUART_Process(void)
{
    /* Reserved for future processing */
}


/* Get buffer overflow count */

uint32_t WiFiUART_GetOverflowCount(void)
{
    return wifi_rx_buffer.overflow_count;
}


/* Read received byte */

bool WiFiUART_ReadByte(uint8_t *data)
{
    return WiFiBuffer_Read(&wifi_rx_buffer, data);
}


/* Get detected Wi-Fi events */

uint8_t WiFiUART_GetEvents(void)
{
    return wifi_events;
}


/* Clear selected Wi-Fi events */

void WiFiUART_ClearEvents(uint8_t events)
{
    __disable_irq();

    wifi_events &= (uint8_t)(~events);

    __enable_irq();
}
