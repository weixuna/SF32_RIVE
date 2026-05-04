/**
 * @file adc_battery.h
 * @brief 电池电量检测模块头文件
 * @note  基于 SF32LB52 芯片 ADC 通道7 读取 Vbat 电压
 */

#ifndef _ADC_BATTERY_H
#define _ADC_BATTERY_H

#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 获取电池电压
 */
void cmd_battery(int argc, char *argv[]);

/**
 * @brief 初始化充电模块并设置充电电流
 */
void adc_battery_charger_init(void);

#ifdef __cplusplus
}
#endif

#endif /* _ADC_BATTERY_H */
