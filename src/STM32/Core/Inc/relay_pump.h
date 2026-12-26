#ifndef RELAY_PUMP_H
#define RELAY_PUMP_H

#include "stm32l4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define PUMP_RELAY_GPIO_PORT   GPIOA
#define PUMP_RELAY_PIN         GPIO_PIN_8

#define PUMP_CYCLE_MS          2000U    /* One watering */
#define PUMP_MAX_ON_MS         5000U    /* Shut off by itself if no "off" command arrives */
#define PUMP_COOLDOWN_MS       30000U   /* Let water soak in before automatic watering again */


void Pump_Init(void);
void Pump_On(void);
void Pump_Off(void);
void Pump_Run2s(void);
bool Pump_ReadyToWater(void);
void Pump_Service(void);

#endif
