/*
 * wifi_buffer.c
 *
 *  Created on: Dec 10, 2026
 *      Author: OEM
 */

#include "wifi_buffer.h"

void WiFiBuffer_Init(WiFiBuffer *buffer)
{
    buffer->head = 0;
    buffer->tail = 0;
    buffer->overflow_count = 0;
}

bool WiFiBuffer_Write(WiFiBuffer *buffer, uint8_t data)
{
    uint16_t next = (buffer->head + 1) % WIFI_BUFFER_SIZE;

    if (next == buffer->tail)
    {
        buffer->overflow_count++;
        return false;
    }

    buffer->data[buffer->head] = data;
    buffer->head = next;

    return true;
}

bool WiFiBuffer_Read(WiFiBuffer *buffer, uint8_t *data)
{
    if (buffer->head == buffer->tail)
    {
        return false;
    }

    *data = buffer->data[buffer->tail];

    buffer->tail = (buffer->tail + 1) % WIFI_BUFFER_SIZE;

    return true;
}

uint16_t WiFiBuffer_Available(WiFiBuffer *buffer)
{
    return (buffer->head + WIFI_BUFFER_SIZE - buffer->tail)
           % WIFI_BUFFER_SIZE;
}

void WiFiBuffer_Clear(WiFiBuffer *buffer)
{
    buffer->head = 0;
    buffer->tail = 0;
}



