/* USER CODE BEGIN Header */

/**

  ******************************************************************************

  * @file           : main.c

  * @brief          : Main program body

  ******************************************************************************

  * @attention

  * Copyright (c) 2026 STMicroelectronics.

  * All rights reserved.

  *

  * This software is licensed under terms that can be found in the LICENSE file

  * in the root directory of this software component.

  * If no LICENSE file comes with this software, it is provided AS-IS.

  *

  ******************************************************************************

  */

/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "wifi_uart.h"

#include "wifi_at.h"

#include "wifi_buffer.h"

#include <string.h>

#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

static uint8_t wifi_connected = 1;
static uint8_t tcp_connected = 1;
static uint8_t recovery_in_progress = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

static uint8_t WiFi_CheckRecoveryEvent(void);
static uint8_t WiFi_WaitForConnection(uint32_t timeout);
static uint8_t WiFi_RecoverConnection(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void Debug_Print(char *message)

{

    HAL_UART_Transmit(&huart2,

                      (uint8_t *)message,

                      strlen(message),

                      1000);

}

static uint8_t WiFi_SendAT(void)

{

    uint8_t previous = 0;

    uint8_t current = 0;

    char command[] = "AT\r\n";

    // Send AT command through USART1

    if (HAL_UART_Transmit(&huart1,

                          (uint8_t *)command,

                          strlen(command),

                          1000) != HAL_OK)

    {

        return 0;

    }

    uint32_t start_time = HAL_GetTick();

    // Wait for OK response

    while ((HAL_GetTick() - start_time) < 2000)

    {

        if (WiFiUART_ReadByte(&current))

        {

            if (previous == 'O' && current == 'K')

            {

                return 1;

            }

            previous = current;

        }

    }

    return 0;

}static uint8_t WiFi_SendCommand(const char *command)

{

    uint8_t data;

    char response[256] = {0};

    uint16_t index = 0;

    // Clear old received data

    while (WiFiUART_ReadByte(&data));

    // Send AT command

    HAL_UART_Transmit(&huart1,

                      (uint8_t *)command,

                      strlen(command),

                      1000);

    HAL_UART_Transmit(&huart1,

                      (uint8_t *)"\r\n",

                      2,

                      1000);

    uint32_t start = HAL_GetTick();

    // Wait for OK

    while ((HAL_GetTick() - start) < 5000)

    {

        if (WiFiUART_ReadByte(&data))

        {

            if (index < sizeof(response) - 1)

            {

                response[index++] = data;

                response[index] = '\0';

            }

            if (strstr(response, "OK") != NULL)

            {

                return 1;

            }

            if (strstr(response, "ERROR") != NULL)

            {

                return 0;

            }

        }

    }

    return 0;

}

static uint8_t WiFi_ConnectHotspot(void)

{

    Debug_Print("\r\n[2] Connecting to Wi-Fi Hotspot...\r\n");

    Debug_Print("Connecting to: TEST_WIFI2\r\n");

    if (!WiFi_SendCommand("AT+S.SCFG=wifi_mode,0"))

        return 0;

    if (!WiFi_SendCommand("AT+S.SCFG=wifi_priv_mode,2"))

        return 0;

    if (!WiFi_SendCommand("AT+S.SSIDTXT=TEST_WIFI2"))

        return 0;

    if (!WiFi_SendCommand("AT+S.SCFG=wifi_wpa_psk_text,nuriama90"))

        return 0;

    if (!WiFi_SendCommand("AT+S.SCFG=wifi_mode,1"))

        return 0;

    if (!WiFi_SendCommand("AT&W"))

        return 0;

    // Restart Wi-Fi module

    HAL_UART_Transmit(&huart1,

                      (uint8_t *)"AT+CFUN=1\r\n",

                      strlen("AT+CFUN=1\r\n"),

                      1000);

    // Allow module to restart

    HAL_Delay(1000);

    return 1;

}

static uint8_t WiFi_CheckConnection(void)

{

    uint8_t data;

    char response[512] = {0};

    uint16_t index = 0;

    Debug_Print("\r\nWaiting for Wi-Fi connection...\r\n");

    uint32_t start = HAL_GetTick();

    while ((HAL_GetTick() - start) < 20000)

    {

        while (WiFiUART_ReadByte(&data))

        {

            HAL_UART_Transmit(&huart2, &data, 1, 100);

            if (index < sizeof(response) - 1)

            {

                response[index++] = data;

                response[index] = '\0';

            }

            if (strstr(response, "+WIND:24:WiFi Up:") != NULL)

            {

                return 1;

            }

        }

    }

    return 0;

}



static uint8_t WiFi_ConnectTCP(void)
{
    Debug_Print("\r\n[4] Connecting to Python TCP Server...\r\n");

    Debug_Print("Server IP: 10.171.21.148\r\n");
    Debug_Print("Port: 5000\r\n");

    if (WiFi_SendCommand("AT+S.SOCKON=10.171.21.148,5000,t"))
    {
        Debug_Print("TCP Connection: SUCCESSFUL\r\n");
        Debug_Print("Socket ID: 00\r\n");
        return 1;
    }

    Debug_Print("TCP Connection: FAILED\r\n");
    return 0;
}


static uint8_t WiFi_SendSocketData(const char *data)
{
    char command[50];
    char response[256] = {0};

    uint8_t received;
    uint16_t index = 0;

    uint16_t length = strlen(data);

    if (length == 0 || length > 4096)
        return 0;

    /* Clear old received data */
    while (WiFiUART_ReadByte(&received));

    /* Prepare socket write command */
    snprintf(command, sizeof(command),
             "AT+S.SOCKW=00,%u\r\n", length);

    /* Send command */
    if (HAL_UART_Transmit(&huart1,
                          (uint8_t *)command,
                          strlen(command),
                          1000) != HAL_OK)
    {
        return 0;
    }

    /* Send actual data immediately after command */
    if (HAL_UART_Transmit(&huart1,
                          (uint8_t *)data,
                          length,
                          3000) != HAL_OK)
    {
        return 0;
    }

    /* Wait for module response */
    uint32_t start = HAL_GetTick();

    while ((HAL_GetTick() - start) < 5000)
    {
        if (WiFiUART_ReadByte(&received))
        {
            if (index < sizeof(response) - 1)
            {
                response[index++] = received;
                response[index] = '\0';
            }

            if (strstr(response, "OK") != NULL)
                return 1;

            if (strstr(response, "ERROR") != NULL)
                return 0;
        }
    }

    return 0;
}




static void WiFi_DataControlLoop(void)
{
    uint16_t sensor_values[] = {104, 218, 660, 591, 350};

    uint8_t counter = 0;
    uint8_t received_char;
    uint8_t data_enabled = 0;

    char message[80];
    char command[40];

    uint8_t command_index = 0;

    uint32_t last_send_time = HAL_GetTick();
    /* Initialize Tier 3 connection status */

    wifi_connected = 1;
    tcp_connected = 1;
    recovery_in_progress = 0;

    /* Clear previous initialization events */

    WiFiUART_ClearEvents(0xFF);
    Debug_Print("\r\n================================\r\n");
    Debug_Print("   DATA TRANSMISSION CONTROL\r\n");
    Debug_Print("================================\r\n");

    Debug_Print("Type AT+DATA=ON to start transmission.\r\n");
    Debug_Print("Type AT+DATA=OFF to stop transmission.\r\n");
    Debug_Print("Type AT+DATA? to check status.\r\n");

    Debug_Print("\r\nWaiting for command...\r\n");

    while (1)
    {/* TIER 3: Monitor connection events */

    	if (WiFi_CheckRecoveryEvent())
    	{
    	    WiFi_RecoverConnection();
    	}
        /* STEP 1: Read command from Tera Term */

        if (HAL_UART_Receive(&huart2,
                             &received_char,
                             1,
                             10) == HAL_OK)
        {
            /* Detect Enter key */

            if (received_char == '\r' ||
                received_char == '\n')
            {
                if (command_index > 0)
                {
                    command[command_index] = '\0';

                    /* Remove leading spaces */

                    char *cmd = command;

                    while (*cmd == ' ' || *cmd == '\t')
                    {
                        cmd++;
                    }

                    /* Remove trailing spaces */

                    size_t len = strlen(cmd);

                    while (len > 0 &&
                           (cmd[len - 1] == ' ' ||
                            cmd[len - 1] == '\t'))
                    {
                        cmd[--len] = '\0';
                    }

                    /* DATA ON */

                    if (strcmp(cmd, "AT+DATA=ON") == 0)
                    {
                        data_enabled = 1;
                        last_send_time = HAL_GetTick();

                        Debug_Print("\r\nDATA TRANSMISSION: ON\r\n");
                        Debug_Print("Sensor data will be transmitted.\r\n");
                    }

                    /* DATA OFF */

                    else if (strcmp(cmd, "AT+DATA=OFF") == 0)
                    {
                        data_enabled = 0;

                        Debug_Print("\r\nDATA TRANSMISSION: OFF\r\n");
                        Debug_Print("Sensor transmission stopped.\r\n");
                    }

                    /* CHECK STATUS */

                    else if (strcmp(cmd, "AT+DATA?") == 0)
                    {
                        if (data_enabled)
                            Debug_Print("\r\nDATA STATUS: ON\r\n");
                        else
                            Debug_Print("\r\nDATA STATUS: OFF\r\n");
                    }

                    /* HELP */


                    /* HELP */

                    else if (strcmp(cmd, "AT+HELP") == 0)
                    {
                        Debug_Print("\r\nAvailable Commands:\r\n");
                        Debug_Print("AT+DATA=ON  - Start transmission\r\n");
                        Debug_Print("AT+DATA=OFF - Stop transmission\r\n");
                        Debug_Print("AT+DATA?    - Check status\r\n");
                        Debug_Print("AT+HELP     - Show available commands\r\n");
                    }

                    /* OTHER AT COMMANDS */

                    else if (strncmp(cmd, "AT", 2) == 0)
                    {
                        Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                        if (WiFi_SendCommand(cmd))
                        {
                            Debug_Print("OK\r\n");
                        }
                        else
                        {
                            Debug_Print("ERROR: COMMAND FAILED\r\n");
                        }
                    }
                    else if (strncmp(cmd, "AT+S.SCFG=wifi_mode,0", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(cmd))
                                           {
                                               Debug_Print("OK\r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("ERROR: COMMAND FAILED\r\n");
                                           }
                                       }

                    else if (strncmp(cmd, "AT+S.SCFG=wifi_priv_mode,2", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(cmd))
                                           {
                                               Debug_Print("OK\r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("ERROR: COMMAND FAILED\r\n");
                                           }
                                       }
                    else if (strncmp(cmd, "AT+S.SSIDTXT=TEST_WIFI2", 2) == 0)
                                                           {
                                                               Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                                               if (WiFi_SendCommand(cmd))
                                                               {
                                                                   Debug_Print("OK\r\n");
                                                               }
                                                               else
                                                               {
                                                                   Debug_Print("ERROR: COMMAND FAILED\r\n");
                                                               }
                                                           }
                    else if (strncmp(cmd, "AT+S.SCFG=wifi_wpa_psk_text,nuriams90", 2) == 0)
                                                           {
                                                               Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                                               if (WiFi_SendCommand(cmd))
                                                               {
                                                                   Debug_Print("OK\r\n");
                                                               }
                                                               else
                                                               {
                                                                   Debug_Print("ERROR: COMMAND FAILED\r\n");
                                                               }
                                                           }
                    else if (strncmp(cmd, "AT+S.SCFG=wifi_mode,1", 2) == 0)
                                                           {
                                                               Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                                               if (WiFi_SendCommand(cmd))
                                                               {
                                                                   Debug_Print("OK\r\n");
                                                               }
                                                               else
                                                               {
                                                                   Debug_Print("ERROR: COMMAND FAILED\r\n");
                                                               }
                                                           }
                    else if (strncmp(cmd, "AT+W", 2) == 0)
                                                           {
                                                               Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                                               if (WiFi_SendCommand(cmd))
                                                               {
                                                                   Debug_Print("OK\r\n");
                                                               }
                                                               else
                                                               {
                                                                   Debug_Print("ERROR: COMMAND FAILED\r\n");
                                                               }
                                                           }
                    /* INVALID COMMAND */

                    else
                    {
                        Debug_Print("\r\nERROR: INVALID COMMAND\r\n");
                        Debug_Print("Received command: ");
                        Debug_Print(cmd);
                        Debug_Print("\r\n");
                    }


                    /* Clear command buffer */

                    memset(command, 0, sizeof(command));
                    command_index = 0;
                }
            }

            /* Store printable characters */

            else if (received_char >= 32 &&
                     received_char <= 126)
            {
                if (command_index < sizeof(command) - 1)
                {
                    command[command_index++] = received_char;
                }
                else
                {
                    memset(command, 0, sizeof(command));
                    command_index = 0;

                    Debug_Print("\r\nERROR: COMMAND TOO LONG\r\n");
                }
            }
        }

        /* STEP 2: Automatic sensor transmission */

        if (data_enabled &&
            (HAL_GetTick() - last_send_time >= 10000))
        {
            uint16_t value = sensor_values[counter];

            snprintf(message, sizeof(message),
                     "Sensor Value: %u\r\n", value);

            Debug_Print("\r\nSending: ");
            Debug_Print(message);

            if (WiFi_SendSocketData(message))
            {
                Debug_Print("Transmission: OK\r\n");
            }
            else
            {
                Debug_Print("Transmission: FAILED\r\n");

                tcp_connected = 0;

                /* Check whether Wi-Fi was also disconnected */

                WiFi_CheckRecoveryEvent();

                /* Start automatic recovery */

                WiFi_RecoverConnection();
            }

            counter++;

            if (counter >= 5)
                counter = 0;

            last_send_time = HAL_GetTick();
        }
    }
}

static void WaitForNextTier(void)
{
    uint8_t received_char;
    char command[50];
    uint8_t command_index = 0;

    Debug_Print("\r\n==================================\r\n");
    Debug_Print("       TIER 1 COMPLETED\r\n");
    Debug_Print("==================================\r\n");

    Debug_Print("\r\nType NEXT to proceed to TIER 2.\r\n");
    Debug_Print("You can also enter AT commands.\r\n");

    Debug_Print("\r\nWaiting for command...\r\n");

    while (1)
    {
        if (HAL_UART_Receive(&huart2,
                             &received_char,
                             1,
                             10) == HAL_OK)
        {
            if (received_char == '\r' ||
                received_char == '\n')
            {
                if (command_index > 0)
                {
                    command[command_index] = '\0';

                    /* Check NEXT command */

                    if (strcmp(command, "NEXT") == 0)
                    {
                        Debug_Print("\r\nMoving to TIER 2...\r\n");
                        return;
                    }

                    /* Allow AT commands during Tier 1 */

                    else if (strncmp(command, "AT", 2) == 0)
                    {
                        Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                        if (WiFi_SendCommand(command))
                        {
                            Debug_Print("AT COMMAND: OK \r\n");
                        }
                        else
                        {
                            Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                        }
                    }
                    else if (strncmp(command, "AT+S.SCFG=wifi_mode,0", 2) == 0)
                    {
                        Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                        if (WiFi_SendCommand(command))
                        {
                            Debug_Print("AT COMMAND: OK \r\n");
                        }
                        else
                        {
                            Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                        }
                    }
                    else if (strncmp(command, "AT+S.SCFG=wifi_priv_mode,2", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(command))
                                           {
                                               Debug_Print("AT COMMAND: OK \r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                                           }
                                       }
                    else if (strncmp(command, "AT+S.SSIDTXT=TEST_WIFI2", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(command))
                                           {
                                               Debug_Print("AT COMMAND: OK \r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                                           }
                                       }
                    else if (strncmp(command, "AT+S.SCFG=wifi_wpa_psk_text,nuriama90", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(command))
                                           {
                                               Debug_Print("AT COMMAND: OK \r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                                           }
                                       }
                    else if (strncmp(command, "AT+S.SCFG=wifi_mode,1", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(command))
                                           {
                                               Debug_Print("AT COMMAND: OK \r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                                           }
                                       }
                    else if (strncmp(command, "AT&W", 2) == 0)
                                       {
                                           Debug_Print("\r\nSending AT command to Wi-Fi module...\r\n");

                                           if (WiFi_SendCommand(command))
                                           {
                                               Debug_Print("AT COMMAND: OK \r\n");
                                           }
                                           else
                                           {
                                               Debug_Print("AT COMMAND: INVALID COMMAND \r\n");
                                           }
                                       }
                    else
                    {
                        Debug_Print("\r\nInvalid command.\r\n");
                        Debug_Print("Type NEXT to proceed to TIER 2.\r\n");
                    }

                    memset(command, 0, sizeof(command));
                    command_index = 0;

                    Debug_Print("\r\nWaiting for command...\r\n");
                }
            }

            else if (received_char >= 32 &&
                     received_char <= 126)
            {
                if (command_index < sizeof(command) - 1)
                {
                    command[command_index++] = received_char;
                }
                else
                {
                    command_index = 0;
                    memset(command, 0, sizeof(command));

                    Debug_Print("\r\nERROR: COMMAND TOO LONG\r\n");
                }
            }
        }
    }
}


/* ==========================================
   TIER 3 - WAIT FOR CONNECTION
   ========================================== */

static uint8_t WiFi_WaitForConnection(uint32_t timeout)
{
    uint32_t start = HAL_GetTick();

    while ((HAL_GetTick() - start) < timeout)
    {
        uint8_t events = WiFiUART_GetEvents();

        if (events & WIFI_EVENT_CONNECTED)
        {
            WiFiUART_ClearEvents(WIFI_EVENT_CONNECTED);
            return 1;
        }

        HAL_Delay(10);
    }

    return 0;
}


/* ==========================================
   TIER 3 - AUTOMATIC RECOVERY
   ========================================== */

static uint8_t WiFi_RecoverConnection(void)
{
    if (recovery_in_progress)
        return 0;

    recovery_in_progress = 1;

    Debug_Print("\r\n==================================\r\n");
    Debug_Print("       TIER 3 - RECOVERY\r\n");
    Debug_Print("==================================\r\n");

    /* STEP 1: Recover Wi-Fi */

    while (!wifi_connected)
    {
        Debug_Print("\r\nStarting Wi-Fi Recovery...\r\n");

        WiFiUART_ClearEvents(WIFI_EVENT_CONNECTED);

        if (WiFi_SendCommand("AT+S.ROAM"))
        {
            Debug_Print("Wi-Fi reconnect request sent.\r\n");

            if (WiFi_WaitForConnection(25000))
            {
                wifi_connected = 1;
                Debug_Print("Wi-Fi Reconnection: OK\r\n");
            }
            else
            {
                Debug_Print("Waiting for Wi-Fi...\r\n");
            }
        }
        else
        {
            Debug_Print("Wi-Fi reconnect request failed.\r\n");
        }

        if (!wifi_connected)
            HAL_Delay(2000);
    }

    /* STEP 2: Recover TCP */

    while (!tcp_connected)
    {
        Debug_Print("\r\nReconnecting to TCP Server...\r\n");

        WiFi_SendCommand("AT+S.SOCKC=00");

        if (WiFi_ConnectTCP())
        {
            tcp_connected = 1;
            Debug_Print("TCP Reconnection: OK\r\n");
        }
        else
        {
            Debug_Print("TCP Reconnection: FAILED\r\n");
            HAL_Delay(2000);
        }
    }

    Debug_Print("\r\n==================================\r\n");
    Debug_Print("       TIER 3 RECOVERY OK\r\n");
    Debug_Print("==================================\r\n");

    recovery_in_progress = 0;

    return 1;
}

/* ==========================================
     TIER 3 - CONNECTION MONITORING
     ========================================== */

  static uint8_t WiFi_CheckRecoveryEvent(void)
  {
      uint8_t events = WiFiUART_GetEvents();

      if (events & WIFI_EVENT_CONNECTED)
      {
          wifi_connected = 1;

          WiFiUART_ClearEvents(WIFI_EVENT_CONNECTED);
      }

      if (events & WIFI_EVENT_DISCONNECTED)
      {
          wifi_connected = 0;

          WiFiUART_ClearEvents(WIFI_EVENT_DISCONNECTED);

          Debug_Print("\r\nWi-Fi Connection: LOST\r\n");
      }

      if (events & WIFI_EVENT_SOCKET_CLOSED)
      {
          tcp_connected = 0;

          WiFiUART_ClearEvents(WIFI_EVENT_SOCKET_CLOSED);

          Debug_Print("\r\nTCP Connection: LOST\r\n");
      }

      if (!wifi_connected || !tcp_connected)
          return 1;

      return 0;
  }

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  /* Start WiFi UART reception first */
  if (WiFiUART_Start() != HAL_OK)
  {
      Debug_Print("ERROR: UART1 INITIALIZATION FAILED!\r\n");
      Error_Handler();
  }

  HAL_Delay(200);

  Debug_Print("\r\n==================================\r\n");
  Debug_Print("     WIFI MODULE INITIALIZATION\r\n");
  Debug_Print("==================================\r\n");


  /* Step 1: Check STM32 and WiFi Module */

  /* ==========================================
     TIER 1 - ALIVE
     ========================================== */

  Debug_Print("\r\n==================================\r\n");
  Debug_Print("          TIER 1 - ALIVE\r\n");
  Debug_Print("==================================\r\n");


  /* STEP 1: Check STM32 and WiFi Module */

  Debug_Print("\r\n[1] Checking STM32 and WiFi Module...\r\n");

  if (WiFi_SendAT())
  {
      Debug_Print("STM32 and WiFi Module: CONNECTED\r\n");
  }
  else
  {
      Debug_Print("STM32 and WiFi Module: NOT CONNECTED\r\n");
      Error_Handler();
  }


  /* STEP 2: Connect to WiFi Hotspot */

  if (WiFi_ConnectHotspot())
  {
      Debug_Print("\r\nWi-Fi configuration successful.\r\n");
  }
  else
  {
      Debug_Print("\r\nWi-Fi configuration FAILED!\r\n");
      Error_Handler();
  }


  /* STEP 3: Check WiFi Connection */

  Debug_Print("\r\n[3] Checking Wi-Fi Status...\r\n");

  if (WiFi_CheckConnection())
  {
      Debug_Print("\r\nWi-Fi Status: CONNECTED\r\n");
  }
  else
  {
      Debug_Print("\r\nWi-Fi Status: NOT CONNECTED\r\n");
      Error_Handler();
  }


  /* TIER 1 COMPLETED */

  Debug_Print("\r\n==================================\r\n");
  Debug_Print("       TIER 1 INITIALIZATION OK\r\n");
  Debug_Print("==================================\r\n");


  /* Wait for NEXT command */

  WaitForNextTier();


  /* ==========================================
     TIER 2 - CONNECTED
     ========================================== */

  Debug_Print("\r\n==================================\r\n");
  Debug_Print("        TIER 2 - CONNECTED\r\n");
  Debug_Print("==================================\r\n");


  /* STEP 1: Connect to Python TCP Server */

  if (WiFi_ConnectTCP())
  {
      Debug_Print("\r\nTCP Server: CONNECTED\r\n");

      Debug_Print("\r\n==================================\r\n");
      Debug_Print("       TIER 2 INITIALIZATION OK\r\n");
      Debug_Print("==================================\r\n");

      /* STEP 2: Data Transmission Control */

      WiFi_DataControlLoop();
  }
  else
  {
      Debug_Print("\r\nTCP Server: CONNECTION FAILED\r\n");
      Error_Handler();
  }






    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_USART2;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK2;
  PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
