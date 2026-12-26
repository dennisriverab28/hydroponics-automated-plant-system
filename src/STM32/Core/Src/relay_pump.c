#include "relay_pump.h"
#include "uart_debug.h"

static bool     pump_on = false;
static bool     has_run = false;
static uint32_t pump_started_ms = 0;
static uint32_t pump_limit_ms = 0;
static uint32_t pump_stopped_ms = 0;

void Pump_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = PUMP_RELAY_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(PUMP_RELAY_GPIO_PORT, &GPIO_InitStruct);

    Pump_Off();

    Debug_Print("PUMP: Initialized (active LOW)\r\n");
}


static void Pump_Start(uint32_t limit_ms)
{
    HAL_GPIO_WritePin(PUMP_RELAY_GPIO_PORT, PUMP_RELAY_PIN, GPIO_PIN_RESET);
    pump_on = true;
    has_run = true;
    pump_started_ms = HAL_GetTick();
    pump_limit_ms = limit_ms;
    Debug_Print("PUMP: ON\r\n");
}


void Pump_On(void)
{
    Pump_Start(PUMP_MAX_ON_MS);
}


void Pump_Off(void)
{
    HAL_GPIO_WritePin(PUMP_RELAY_GPIO_PORT, PUMP_RELAY_PIN, GPIO_PIN_SET);
    if (pump_on) pump_stopped_ms = HAL_GetTick();
    pump_on = false;
    Debug_Print("PUMP: OFF\r\n");
}


// Starts one watering and returns right away. Pump_Service() turns the pump off.
void Pump_Run2s(void)
{
    Pump_Start(PUMP_CYCLE_MS);
}


// True when the pump is idle and the soil has had time to absorb the last watering
bool Pump_ReadyToWater(void)
{
    if (pump_on) return false;
    return !has_run || (HAL_GetTick() - pump_stopped_ms) >= PUMP_COOLDOWN_MS;
}


// Runs often from the scheduler, so the pump can never be left on
void Pump_Service(void)
{
    if (pump_on && (HAL_GetTick() - pump_started_ms) >= pump_limit_ms)
    {
        Pump_Off();
    }
}
