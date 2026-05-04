#include "power_en.h"

void Power_EN_Init(void) {

  rt_pin_mode(AMOLED_PWR_EN, PIN_MODE_OUTPUT);
  rt_pin_mode(TF_CARD_PWR_EN, PIN_MODE_OUTPUT);
  rt_pin_mode(SENSOR_PWR_EN, PIN_MODE_OUTPUT);
  rt_pin_mode(CHARGER_PWR_EN, PIN_MODE_OUTPUT);

  rt_pin_write(AMOLED_PWR_EN, PIN_LOW);   // AMOLED: 低电平关闭
  rt_pin_write(TF_CARD_PWR_EN, PIN_LOW);  // TF卡: 低电平关闭
  rt_pin_write(SENSOR_PWR_EN, PIN_LOW);   // ETA5055: 低电平关闭
  rt_pin_write(CHARGER_PWR_EN, PIN_HIGH); // SGM40645: 高电平关闭
}

void AMOLED_Power_On(void) { rt_pin_write(AMOLED_PWR_EN, PIN_HIGH); }

void AMOLED_Power_Off(void) { rt_pin_write(AMOLED_PWR_EN, PIN_LOW); }

void TF_Card_Power_On(void) { rt_pin_write(TF_CARD_PWR_EN, PIN_HIGH); }

void TF_Card_Power_Off(void) { rt_pin_write(TF_CARD_PWR_EN, PIN_LOW); }

void Sensor_Power_On(void) { rt_pin_write(SENSOR_PWR_EN, PIN_HIGH); }

void Sensor_Power_Off(void) { rt_pin_write(SENSOR_PWR_EN, PIN_LOW); }

void Charger_Power_On(void) { rt_pin_write(CHARGER_PWR_EN, PIN_LOW); }

void Charger_Power_Off(void) { rt_pin_write(CHARGER_PWR_EN, PIN_HIGH); }
