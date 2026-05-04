#ifndef _POWER_EN_H
#define _POWER_EN_H

#include <board.h>
#include <rtthread.h>

#define AMOLED_PWR_EN 9   // PA9 - AMOLED电源使能
#define TF_CARD_PWR_EN 30 // PA30 - TF卡电源使能
#define SENSOR_PWR_EN 11  // PA11 - ETA5055 LDO使能
#define CHARGER_PWR_EN 20 // PA20 - SGM40645 CHG使能

void Power_EN_Init(void);

void AMOLED_Power_On(void);
void AMOLED_Power_Off(void);

void TF_Card_Power_On(void);
void TF_Card_Power_Off(void);

void Sensor_Power_On(void);
void Sensor_Power_Off(void);

void Charger_Power_On(void);
void Charger_Power_Off(void);

#endif // _POWER_EN_H
