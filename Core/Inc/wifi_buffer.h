
#ifndef WIFI_BUFFER_H
#define WIFI_BUFFER_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define WIFI_BUFFER_SIZE 512

typedef struct
{
    uint8_t data[WIFI_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint32_t overflow_count;

} WiFiBuffer;

void WiFiBuffer_Init(WiFiBuffer *buffer);
bool WiFiBuffer_Write(WiFiBuffer *buffer, uint8_t data);
bool WiFiBuffer_Read(WiFiBuffer *buffer, uint8_t *data);
uint16_t WiFiBuffer_Available(WiFiBuffer *buffer);
void WiFiBuffer_Clear(WiFiBuffer *buffer);

#endif
