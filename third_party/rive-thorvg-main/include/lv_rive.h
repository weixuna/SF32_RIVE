#ifndef LV_RIVE_H
#define LV_RIVE_H

#include "lvgl.h"
#include "rive_thorvg.h"

#ifdef __cplusplus
extern "C" {
#endif

// Create a Rive widget. Allocates its own pixel buffer in PSRAM.
// Defaults to RIVE_PIXEL_FORMAT_RGB565 (native for most LVGL displays).
lv_obj_t* lv_rive_create(lv_obj_t* parent, int width, int height);
lv_obj_t* lv_rive_create_scaled(lv_obj_t* parent,
                                int display_width,
                                int display_height,
                                int render_width,
                                int render_height);

// Initialize/terminate the shared ThorVG engine. On SF32/RT-Thread builds
// the engine stays in single-thread mode.
void lv_rive_init(int thread_count);
void lv_rive_deinit(void);

// Load a .riv file into the widget.
void lv_rive_set_src(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len);
bool lv_rive_load(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len);
bool lv_rive_load_ex(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len,
                     const char* artboard_name, const char* state_machine_name);

// State machine inputs.
void lv_rive_set_bool(lv_obj_t* obj, const char* name, bool value);
void lv_rive_set_number(lv_obj_t* obj, const char* name, float value);
void lv_rive_fire_trigger(lv_obj_t* obj, const char* name);

// ViewModel data binding.
void lv_rive_vm_set_bool(lv_obj_t* obj, const char* path, bool value);
void lv_rive_vm_set_number(lv_obj_t* obj, const char* path, float value);
void lv_rive_vm_set_string(lv_obj_t* obj, const char* path, const char* value);
void lv_rive_vm_set_color(lv_obj_t* obj, const char* path, uint32_t argb);
void lv_rive_vm_set_enum(lv_obj_t* obj, const char* path, const char* value);
void lv_rive_vm_fire_trigger(lv_obj_t* obj, const char* path);
bool lv_rive_vm_get_bool(lv_obj_t* obj, const char* path);
float lv_rive_vm_get_number(lv_obj_t* obj, const char* path);
const char* lv_rive_vm_get_string(lv_obj_t* obj, const char* path);
uint32_t lv_rive_vm_get_color(lv_obj_t* obj, const char* path);

// Fit and alignment.
void lv_rive_set_fit(lv_obj_t* obj, rive_fit_t fit, rive_align_t align);

// Set target FPS (default 30). Controls the internal LVGL timer period.
void lv_rive_set_fps(lv_obj_t* obj, int fps);

// Set event callback for audio events etc.
void lv_rive_set_event_callback(lv_obj_t* obj, rive_event_cb cb, void* user_data);

// Set external asset loader before calling lv_rive_load()/lv_rive_load_ex().
void lv_rive_set_asset_loader(lv_obj_t* obj, rive_asset_loader_cb loader, void* user_data);

// Query loaded artboard and state machine inputs.
float lv_rive_artboard_width(lv_obj_t* obj);
float lv_rive_artboard_height(lv_obj_t* obj);
int lv_rive_input_count(lv_obj_t* obj);
const char* lv_rive_input_name(lv_obj_t* obj, int index);

// Access the underlying instance (for advanced use).
rive_instance_t* lv_rive_get_instance(lv_obj_t* obj);

#ifdef __cplusplus
}
#endif

#endif // LV_RIVE_H
