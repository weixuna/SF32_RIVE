#include "adc_battery.h"
#include "bf0_hal.h"
#include "drv_io.h"
#include "littlevgl2rtt.h"
#include "lv_demos.h"
#include "lv_ex_data.h"
#include "power_en.h"
#include "rtthread.h"


#ifdef LV_USE_DEMO_WIDGETS
#define lv_demo_main lv_demo_widgets
#elif defined(LV_USE_DEMO_BENCHMARK)
#define lv_demo_main lv_demo_benchmark
#elif defined(LV_USE_DEMO_KEYPAD_AND_ENCODER)
#define lv_demo_main lv_demo_keypad_encoder
#elif defined(LV_USE_DEMO_MUSIC)
#define lv_demo_main lv_demo_music
#elif defined(LV_USE_DEMO_STRESS)
#define lv_demo_main lv_demo_stress
#elif defined(LV_USE_DEMO_CUSTOM)
#define lv_demo_main lv_demo_custom
#else
#error "Select a demo application to start"
#endif

/**
 * @brief  Main program
 * @param  None
 * @retval 0 if success, otherwise failure number
 */
int main(void) {
  rt_err_t ret = RT_EOK;
  rt_uint32_t ms;

  rt_thread_mdelay(1000);
  rt_kprintf("=== LVGL V8 Demos Started ===\n");
  adc_battery_charger_init();
  // Initialize power management
  Power_EN_Init();
  Charger_Power_On();
  AMOLED_Power_On();
  rt_kprintf("Power management initialized, AMOLED powered on\n");

  /* init littlevGL */
  ret = littlevgl2rtt_init("lcd");
  if (ret != RT_EOK) {
    return ret;
  }
  lv_ex_data_pool_init();

  lv_demo_main();

  while (1) {
    ms = lv_task_handler();
    rt_thread_mdelay(ms);
  }
  return RT_EOK;
}
