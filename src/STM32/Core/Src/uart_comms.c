#include "uart_comms.h"
#include "relay_pump.h"
#include "grow_led.h"
#include "moisture_sensor.h"
#include "ina219.h"
#include "uart_debug.h"

#include <string.h>
#include <stdio.h>
#include "system_state.h"


extern UART_HandleTypeDef huart1;

static uint8_t rxByte;

// Complete lines wait here until the main loop handles them, so two commands that
// arrive close together can't run into each other.
#define CMD_SLOTS   8
#define CMD_LENGTH  32
static char cmd_queue[CMD_SLOTS][CMD_LENGTH];
static volatile uint8_t cmd_head = 0;
static volatile uint8_t cmd_tail = 0;
static uint8_t cmd_length = 0;


void UART_Init(void)
{
    HAL_UART_Receive_IT(&huart1, &rxByte, 1);
}


void UART_Send(const char *msg)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
}


// Interrupt callback for any received UART message
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        if (rxByte == '\n')
        {
            uint8_t next = (cmd_head + 1) % CMD_SLOTS;
            cmd_queue[cmd_head][cmd_length] = '\0';
            if (cmd_length > 0 && next != cmd_tail)
                cmd_head = next;
            cmd_length = 0;
        }
        else if (cmd_length < CMD_LENGTH - 1)
        {
            cmd_queue[cmd_head][cmd_length++] = rxByte;
        }

        HAL_UART_Receive_IT(&huart1, &rxByte, 1);
    }
}

static void UART_RunCommand(const char *cmd)
{
    if (strcmp(cmd, "PUMP_ON") == 0)       CMD_PumpOn();
    else if (strcmp(cmd, "PUMP_OFF") == 0) CMD_PumpOff();

    else if (strcmp(cmd, "PUMP_2S") == 0)  {
    	CMD_PumpRun2s();

        char msg[128];
        snprintf(msg, sizeof(msg),
    		"{\"ManualWateringLog\": true}\n");
        UART_Send(msg);
    }

    else if (strcmp(cmd, "LED_PURPLE") == 0)   CMD_LED_Purple();
    else if (strcmp(cmd, "LED_OFF") == 0)      CMD_LED_Off();
    else if (strcmp(cmd, "LED_FLASHRED") == 0) CMD_LED_FlashRed();
    else if (strcmp(cmd, "LED_FULL") == 0)     CMD_LED_Full();
    else if (strncmp(cmd, "LED_DIM", 7) == 0)   CMD_LED_Dim(cmd);


    else if (strcmp(cmd, "REQ_MOIST") == 0)    CMD_Request_Moisture();
    else if (strcmp(cmd, "REQ_POWER") == 0)    CMD_Request_Power();

    else if (strcmp(cmd, "MODE_AUTO") == 0) {
        State_SetMode(MODE_AUTO);
    }
    else if (strcmp(cmd, "MODE_MANUAL") == 0) {
        State_SetMode(MODE_MANUAL);
    }
}

// Run every command received since the last call, in order
void UART_ProcessReceived(void)
{
    while (cmd_tail != cmd_head)
    {
        UART_RunCommand(cmd_queue[cmd_tail]);
        cmd_tail = (cmd_tail + 1) % CMD_SLOTS;
    }
}


void CMD_PumpOn(void)
{
    Pump_On();
}

void CMD_PumpOff(void)
{
    Pump_Off();
}

void CMD_PumpRun2s(void)
{
    Pump_Run2s();
}


void CMD_LED_Purple(void)
{
    set_grow_purple(255);
}

void CMD_LED_Off(void)
{
    for (uint16_t i = 0; i < WS_LED_COUNT; i++)
        SetPixel_BGR(i, 0, 0, 0);

    WS28XX_Update(&ws_led);
}

void CMD_LED_FlashRed(void)
{
    flash_error_led();
}

void CMD_LED_Full(void)
{
    grow_full_brightness();
}

void CMD_LED_Dim(const char *command)
{
    int value = 0;
    sscanf(command, "LED_DIM %d", &value);

    if (value < 0) value = 0;
    if (value > 255) value = 255;

    grow_set_brightness(value);
}


void CMD_Request_Moisture(void)
{
    MoistureReading_t m = Moisture_Read();

    char msg[128];
    snprintf(msg, sizeof(msg), "{\"MoistureLevel\": %.2f}\n", m.percent);
    UART_Send(msg);
}


void CMD_Request_Power(void)
{
    INA219_Data_t d;
    INA219_Read(&d);

    char msg[128];
    snprintf(msg, sizeof(msg), "{\"GrowLEDPower\": %.2f}\n", d.power_mW);
    UART_Send(msg);
}

void UART_SendMoisturePercent(float percent)
{
    char msg[64];
    snprintf(msg, sizeof(msg), "{\"MoisturePercent\": %.2f}\n", percent);
    UART_Send(msg);
}

