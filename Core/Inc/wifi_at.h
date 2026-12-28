/*
 * wifi_at.h
 *
 *  Created on: Dec 10, 2026
 *      Author: OEM
 */

#ifndef WIFI_AT_H
#define WIFI_AT_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

bool WiFi_SendCmd(const char *cmd);

bool WiFi_WaitResponse(const char *expected,
                       uint32_t timeout_ms);

bool WiFi_Reset(void);

#endif

 /* INC_WIFI_AT_H_ */
