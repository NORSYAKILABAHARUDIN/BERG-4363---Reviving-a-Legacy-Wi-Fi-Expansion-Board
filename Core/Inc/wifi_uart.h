
#ifndef INC_WIFI_UART_H_
#define INC_WIFI_UART_H_

#include "main.h"
#include "wifi_buffer.h"

/* Existing functions */
HAL_StatusTypeDef WiFiUART_Start(void);
void WiFiUART_Process(void);
uint32_t WiFiUART_GetOverflowCount(void);
bool WiFiUART_ReadByte(uint8_t *data);

/* TIER 3 - Connection monitoring */
#define WIFI_EVENT_CONNECTED       0x01
#define WIFI_EVENT_DISCONNECTED    0x02
#define WIFI_EVENT_SOCKET_CLOSED   0x04

uint8_t WiFiUART_GetEvents(void);
void WiFiUART_ClearEvents(uint8_t events);

#endif
