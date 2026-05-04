/*
 * LVGL widget adapter for rive-thorvg.
 *
 * The ESP32 direct example renders into a board framebuffer. SF32 already
 * owns display and touch through LVGL, so this adapter presents a Rive scene as
 * an LVGL object and lets the existing LVGL flush path drive the panel.
 */

#include "lv_rive.h"
#include "rive_alloc.h"

#include <stdlib.h>
#include <string.h>

#ifndef LVGL_VERSION_MAJOR
#define LVGL_VERSION_MAJOR 8
#endif

#if LVGL_VERSION_MAJOR >= 9
#define LV_RIVE_LVGL9 1
#else
#define LV_RIVE_LVGL9 0
#endif

#if LV_RIVE_LVGL9
#define LV_RIVE_IMG_DSC_T lv_image_dsc_t
#define LV_RIVE_RGB565_CF LV_COLOR_FORMAT_RGB565
#define lv_rive_timer_del(timer) lv_timer_delete(timer)
#define lv_rive_timer_user_data(timer) lv_timer_get_user_data(timer)
#define lv_rive_active_indev() lv_indev_active()
#else
#define LV_RIVE_IMG_DSC_T lv_img_dsc_t
#define LV_RIVE_RGB565_CF LV_IMG_CF_TRUE_COLOR
#define lv_rive_timer_del(timer) lv_timer_del(timer)
#define lv_rive_timer_user_data(timer) ((timer)->user_data)
#define lv_rive_active_indev() lv_indev_get_act()
#endif

#if defined(RIVE_THORVG_RTTHREAD)
#include "rtthread.h"
#include "drv_epic.h"
#endif

#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define RIVE_ALLOC(size) heap_caps_malloc((size), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#define RIVE_FREE(ptr) heap_caps_free(ptr)
#elif defined(RIVE_THORVG_RTTHREAD)
#define RIVE_ALLOC(size) rive_alloc((size))
#define RIVE_FREE(ptr) rive_free(ptr)
#define RIVE_LOG(...) rt_kprintf(__VA_ARGS__)
#else
#define RIVE_ALLOC(size) malloc(size)
#define RIVE_FREE(ptr) free(ptr)
#define RIVE_LOG(...) ((void)0)
#endif

typedef struct {
    lv_obj_t obj;
    rive_instance_t* rive;
    uint32_t* render_buffer;
    void* pixel_buffer;
    int buf_width;
    int buf_height;
    LV_RIVE_IMG_DSC_T img_dsc;
    lv_timer_t* timer;
    uint32_t last_tick;
    int target_fps;
} lv_rive_t;

static bool s_engine_initialized = false;

static void lv_rive_constructor(const lv_obj_class_t* class_p, lv_obj_t* obj);
static void lv_rive_destructor(const lv_obj_class_t* class_p, lv_obj_t* obj);
static void lv_rive_event_cb(lv_event_t* e);
static void lv_rive_timer_cb(lv_timer_t* timer);
static void lv_rive_argb8888_to_rgb565(const uint32_t* src,
                                       uint16_t* dst,
                                       int width,
                                       int height);
static bool lv_rive_render_frame(lv_rive_t* rive_obj);

const lv_obj_class_t lv_rive_class = {
    .base_class = &lv_obj_class,
    .constructor_cb = lv_rive_constructor,
    .destructor_cb = lv_rive_destructor,
    .instance_size = sizeof(lv_rive_t),
#if LV_RIVE_LVGL9
    .name = "rive",
#endif
};

void lv_rive_init(int thread_count)
{
    if (s_engine_initialized) return;
#ifdef RIVE_THORVG_RTTHREAD
    thread_count = 0;
#else
    if (thread_count < 0) thread_count = 0;
#endif
    rive_thorvg_init(thread_count);
    s_engine_initialized = true;
}

void lv_rive_deinit(void)
{
    if (!s_engine_initialized) return;
    rive_thorvg_term();
    s_engine_initialized = false;
}

static void lv_rive_constructor(const lv_obj_class_t* class_p, lv_obj_t* obj)
{
    LV_UNUSED(class_p);
    lv_rive_t* rive_obj = (lv_rive_t*)obj;

    rive_obj->rive = NULL;
    rive_obj->render_buffer = NULL;
    rive_obj->pixel_buffer = NULL;
    rive_obj->buf_width = 0;
    rive_obj->buf_height = 0;
    rive_obj->timer = NULL;
    rive_obj->last_tick = 0;
    rive_obj->target_fps = 30;
    memset(&rive_obj->img_dsc, 0, sizeof(rive_obj->img_dsc));

    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(obj, lv_rive_event_cb, LV_EVENT_ALL, NULL);
}

static void lv_rive_destructor(const lv_obj_class_t* class_p, lv_obj_t* obj)
{
    LV_UNUSED(class_p);
    lv_rive_t* rive_obj = (lv_rive_t*)obj;

    if (rive_obj->timer) {
        lv_rive_timer_del(rive_obj->timer);
        rive_obj->timer = NULL;
    }

    if (rive_obj->rive) {
        rive_destroy(rive_obj->rive);
        rive_obj->rive = NULL;
    }

    if (rive_obj->render_buffer) {
        RIVE_FREE(rive_obj->render_buffer);
        rive_obj->render_buffer = NULL;
    }

    if (rive_obj->pixel_buffer) {
        RIVE_FREE(rive_obj->pixel_buffer);
        rive_obj->pixel_buffer = NULL;
    }
}

static void lv_rive_argb8888_to_rgb565(const uint32_t* src,
                                       uint16_t* dst,
                                       int width,
                                       int height)
{
#if defined(RIVE_THORVG_RTTHREAD) && defined(BSP_USING_EPIC)
    EPIC_AreaTypeDef area;
    rt_err_t err;
#endif
    size_t i;
    size_t pixel_count;

    if (!src || !dst || width <= 0 || height <= 0) return;

    pixel_count = (size_t)width * (size_t)height;

#if defined(RIVE_THORVG_RTTHREAD) && defined(BSP_USING_EPIC)
    area.x0 = 0;
    area.y0 = 0;
    area.x1 = (int16_t)(width - 1);
    area.y1 = (int16_t)(height - 1);

    err = drv_epic_copy((const uint8_t*)src,
                        (uint8_t*)dst,
                        &area,
                        &area,
                        &area,
                        EPIC_INPUT_ARGB8888,
                        EPIC_OUTPUT_RGB565,
                        NULL);
    if (err == RT_EOK) {
        return;
    }

    RIVE_LOG("[lv_rive] epic color convert fallback, err=%d\n", (int)err);
#endif

    for (i = 0; i < pixel_count; ++i) {
        uint32_t argb = src[i];
        dst[i] = (uint16_t)((((argb >> 16) & 0xF8U) << 8) |
                            (((argb >> 8) & 0xFCU) << 3) |
                            ((argb >> 3) & 0x1FU));
    }
}

static bool lv_rive_render_frame(lv_rive_t* rive_obj)
{
    size_t pixel_count;

    if (!rive_obj || !rive_obj->rive || !rive_obj->render_buffer || !rive_obj->pixel_buffer) {
        return false;
    }

    if (!rive_render(rive_obj->rive)) {
        return false;
    }

    pixel_count = (size_t)rive_obj->buf_width * (size_t)rive_obj->buf_height;
    lv_rive_argb8888_to_rgb565(rive_obj->render_buffer,
                               (uint16_t*)rive_obj->pixel_buffer,
                               rive_obj->buf_width,
                               rive_obj->buf_height);
    return true;
}

static bool lv_rive_point_to_artboard(lv_obj_t* obj, float* art_x, float* art_y)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    lv_indev_t* indev = lv_rive_active_indev();

    if (!rive_obj->rive || !indev || !art_x || !art_y) return false;

    lv_point_t point;
    lv_area_t coords;
    lv_indev_get_point(indev, &point);
    lv_obj_get_coords(obj, &coords);

    float sx = (float)(point.x - coords.x1);
    float sy = (float)(point.y - coords.y1);
    lv_coord_t obj_w = lv_area_get_width(&coords);
    lv_coord_t obj_h = lv_area_get_height(&coords);
    if (obj_w > 0 && obj_h > 0) {
        sx = (sx * (float)rive_obj->buf_width) / (float)obj_w;
        sy = (sy * (float)rive_obj->buf_height) / (float)obj_h;
    }
    rive_screen_to_artboard(rive_obj->rive, sx, sy, art_x, art_y);
    return true;
}

static void lv_rive_draw(lv_event_t* e, lv_obj_t* obj, lv_rive_t* rive_obj)
{
    if (!rive_obj->rive || !rive_obj->pixel_buffer) return;

    lv_area_t coords;
    lv_obj_get_coords(obj, &coords);

#if LV_RIVE_LVGL9
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_draw_image_dsc_t draw_dsc;
    lv_draw_image_dsc_init(&draw_dsc);
    draw_dsc.src = &rive_obj->img_dsc;
    lv_draw_image(layer, &draw_dsc, &coords);
#else
    lv_draw_ctx_t* draw_ctx = lv_event_get_draw_ctx(e);
    lv_draw_img_dsc_t draw_dsc;
    lv_area_t img_coords = coords;
    lv_coord_t obj_w = lv_area_get_width(&coords);
    lv_coord_t obj_h = lv_area_get_height(&coords);
    uint32_t zoom_x = (rive_obj->buf_width > 0) ? ((uint32_t)obj_w * LV_IMG_ZOOM_NONE) / (uint32_t)rive_obj->buf_width : LV_IMG_ZOOM_NONE;
    uint32_t zoom_y = (rive_obj->buf_height > 0) ? ((uint32_t)obj_h * LV_IMG_ZOOM_NONE) / (uint32_t)rive_obj->buf_height : LV_IMG_ZOOM_NONE;
    uint32_t zoom = zoom_x < zoom_y ? zoom_x : zoom_y;

    if (zoom == 0) zoom = 1;
    img_coords.x2 = img_coords.x1 + rive_obj->buf_width - 1;
    img_coords.y2 = img_coords.y1 + rive_obj->buf_height - 1;

    lv_draw_img_dsc_init(&draw_dsc);
    draw_dsc.zoom = (uint16_t)zoom;
    draw_dsc.pivot.x = 0;
    draw_dsc.pivot.y = 0;
    lv_draw_img(draw_ctx, &draw_dsc, &img_coords, &rive_obj->img_dsc);
#endif
}

static void lv_rive_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* obj = lv_event_get_target(e);
    lv_rive_t* rive_obj = (lv_rive_t*)obj;

    if (code == LV_EVENT_DRAW_MAIN) {
        lv_rive_draw(e, obj, rive_obj);
    } else if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
        float ax = 0.0f;
        float ay = 0.0f;
        if (!lv_rive_point_to_artboard(obj, &ax, &ay)) return;

        if (code == LV_EVENT_PRESSED) {
            rive_pointer_down(rive_obj->rive, ax, ay);
        } else {
            rive_pointer_move(rive_obj->rive, ax, ay);
        }
    } else if (code == LV_EVENT_RELEASED) {
        float ax = 0.0f;
        float ay = 0.0f;
        if (!lv_rive_point_to_artboard(obj, &ax, &ay)) return;
        rive_pointer_up(rive_obj->rive, ax, ay);
    }
}

static void lv_rive_timer_cb(lv_timer_t* timer)
{
    lv_obj_t* obj = (lv_obj_t*)lv_rive_timer_user_data(timer);
    lv_rive_t* rive_obj = (lv_rive_t*)obj;

    if (!rive_obj || !rive_obj->rive) return;

    uint32_t now = lv_tick_get();
    float elapsed = (float)(now - rive_obj->last_tick) / 1000.0f;
    rive_obj->last_tick = now;

    if (elapsed > 0.1f) elapsed = 0.1f;

    if (rive_advance(rive_obj->rive, elapsed)) {
        lv_rive_argb8888_to_rgb565(rive_obj->render_buffer,
                                   (uint16_t*)rive_obj->pixel_buffer,
                                   rive_obj->buf_width,
                                   rive_obj->buf_height);
        lv_obj_invalidate(obj);
    }
}

lv_obj_t* lv_rive_create(lv_obj_t* parent, int width, int height)
{
    lv_rive_init(0);

    lv_obj_t* obj = lv_obj_class_create_obj(&lv_rive_class, parent);
    lv_obj_class_init_obj(obj);

    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    size_t rgb565_buf_size = (size_t)width * (size_t)height * sizeof(uint16_t);
    size_t render_buf_size = (size_t)width * (size_t)height * sizeof(uint32_t);

    RIVE_LOG("[lv_rive] create request: render=%dx%d, argb_buf=%u bytes, rgb565_buf=%u bytes\n",
             width, height, (unsigned int)render_buf_size, (unsigned int)rgb565_buf_size);

    rive_obj->render_buffer = (uint32_t*)RIVE_ALLOC(render_buf_size);
    if (!rive_obj->render_buffer) {
        RIVE_LOG("[lv_rive] render buffer alloc failed: %u bytes\n",
                 (unsigned int)render_buf_size);
        return obj;
    }

    rive_obj->pixel_buffer = RIVE_ALLOC(rgb565_buf_size);
    if (!rive_obj->pixel_buffer) {
        RIVE_LOG("[lv_rive] pixel buffer alloc failed: %u bytes\n",
                 (unsigned int)rgb565_buf_size);
        return obj;
    }

    memset(rive_obj->render_buffer, 0, render_buf_size);
    memset(rive_obj->pixel_buffer, 0, rgb565_buf_size);
    rive_obj->buf_width = width;
    rive_obj->buf_height = height;

    rive_obj->rive = rive_create(rive_obj->render_buffer,
                                 width,
                                 height,
                                 RIVE_PIXEL_FORMAT_ARGB8888);
    if (!rive_obj->rive) {
        RIVE_LOG("[lv_rive] rive_create failed for render=%dx%d\n", width, height);
    }

    memset(&rive_obj->img_dsc, 0, sizeof(rive_obj->img_dsc));
    rive_obj->img_dsc.header.w = width;
    rive_obj->img_dsc.header.h = height;
    rive_obj->img_dsc.header.cf = LV_RIVE_RGB565_CF;
    rive_obj->img_dsc.data = (const uint8_t*)rive_obj->pixel_buffer;
    rive_obj->img_dsc.data_size = (uint32_t)rgb565_buf_size;

    lv_obj_set_size(obj, width, height);

    rive_obj->last_tick = lv_tick_get();
    rive_obj->timer = lv_timer_create(lv_rive_timer_cb, 1000 / 30, obj);

    return obj;
}

lv_obj_t* lv_rive_create_scaled(lv_obj_t* parent,
                                int display_width,
                                int display_height,
                                int render_width,
                                int render_height)
{
    if (display_width < 1) display_width = 1;
    if (display_height < 1) display_height = 1;
    if (render_width < 1) render_width = 1;
    if (render_height < 1) render_height = 1;

    lv_obj_t* obj = lv_rive_create(parent, render_width, render_height);
    lv_obj_set_size(obj, display_width, display_height);
    return obj;
}

bool lv_rive_load_ex(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len,
                     const char* artboard_name, const char* state_machine_name)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    bool ok;

    if (!rive_obj) {
        RIVE_LOG("[lv_rive] load aborted: rive obj is null\n");
        return false;
    }
    if (!rive_obj->rive) {
        RIVE_LOG("[lv_rive] load aborted: inner rive instance is null\n");
        return false;
    }
    if (!riv_data || riv_len == 0) {
        RIVE_LOG("[lv_rive] load aborted: riv data invalid, len=%u\n",
                 (unsigned int)riv_len);
        return false;
    }

    RIVE_LOG("[lv_rive] load start: len=%u, artboard=%s, sm=%s\n",
             (unsigned int)riv_len,
             artboard_name ? artboard_name : "<default>",
             state_machine_name ? state_machine_name : "<default>");
    ok = rive_load_ex(rive_obj->rive,
                      riv_data,
                      riv_len,
                      artboard_name,
                      state_machine_name);
    if (ok) {
        RIVE_LOG("[lv_rive] load success\n");
        if (lv_rive_render_frame(rive_obj)) {
            lv_obj_invalidate(obj);
        } else {
            RIVE_LOG("[lv_rive] post-load render failed\n");
            ok = false;
        }
    } else {
        RIVE_LOG("[lv_rive] load failed inside rive_load_ex\n");
    }
    return ok;
}

bool lv_rive_load(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len)
{
    return lv_rive_load_ex(obj, riv_data, riv_len, NULL, NULL);
}

void lv_rive_set_src(lv_obj_t* obj, const uint8_t* riv_data, size_t riv_len)
{
    (void)lv_rive_load(obj, riv_data, riv_len);
}

void lv_rive_set_bool(lv_obj_t* obj, const char* name, bool value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_set_bool(rive_obj->rive, name, value);
    lv_obj_invalidate(obj);
}

void lv_rive_set_number(lv_obj_t* obj, const char* name, float value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_set_number(rive_obj->rive, name, value);
    lv_obj_invalidate(obj);
}

void lv_rive_fire_trigger(lv_obj_t* obj, const char* name)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_fire_trigger(rive_obj->rive, name);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_set_bool(lv_obj_t* obj, const char* path, bool value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_set_bool(rive_obj->rive, path, value);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_set_number(lv_obj_t* obj, const char* path, float value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_set_number(rive_obj->rive, path, value);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_set_string(lv_obj_t* obj, const char* path, const char* value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_set_string(rive_obj->rive, path, value);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_set_color(lv_obj_t* obj, const char* path, uint32_t argb)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_set_color(rive_obj->rive, path, argb);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_set_enum(lv_obj_t* obj, const char* path, const char* value)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_set_enum(rive_obj->rive, path, value);
    lv_obj_invalidate(obj);
}

void lv_rive_vm_fire_trigger(lv_obj_t* obj, const char* path)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_vm_fire_trigger(rive_obj->rive, path);
    lv_obj_invalidate(obj);
}

bool lv_rive_vm_get_bool(lv_obj_t* obj, const char* path)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return false;
    return rive_vm_get_bool(rive_obj->rive, path);
}

float lv_rive_vm_get_number(lv_obj_t* obj, const char* path)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return 0.0f;
    return rive_vm_get_number(rive_obj->rive, path);
}

const char* lv_rive_vm_get_string(lv_obj_t* obj, const char* path)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return NULL;
    return rive_vm_get_string(rive_obj->rive, path);
}

uint32_t lv_rive_vm_get_color(lv_obj_t* obj, const char* path)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return 0;
    return rive_vm_get_color(rive_obj->rive, path);
}

void lv_rive_set_fit(lv_obj_t* obj, rive_fit_t fit, rive_align_t align)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_set_fit(rive_obj->rive, fit, align);
    lv_obj_invalidate(obj);
}

void lv_rive_set_fps(lv_obj_t* obj, int fps)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (fps < 1) fps = 1;
    if (fps > 120) fps = 120;
    rive_obj->target_fps = fps;
    if (rive_obj->timer) {
        lv_timer_set_period(rive_obj->timer, 1000 / fps);
    }
}

void lv_rive_set_event_callback(lv_obj_t* obj, rive_event_cb cb, void* user_data)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_set_event_callback(rive_obj->rive, cb, user_data);
}

void lv_rive_set_asset_loader(lv_obj_t* obj, rive_asset_loader_cb loader, void* user_data)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return;
    rive_set_asset_loader(rive_obj->rive, loader, user_data);
}

float lv_rive_artboard_width(lv_obj_t* obj)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return 0.0f;
    return rive_artboard_width(rive_obj->rive);
}

float lv_rive_artboard_height(lv_obj_t* obj)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return 0.0f;
    return rive_artboard_height(rive_obj->rive);
}

int lv_rive_input_count(lv_obj_t* obj)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return 0;
    return rive_input_count(rive_obj->rive);
}

const char* lv_rive_input_name(lv_obj_t* obj, int index)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    if (!rive_obj->rive) return NULL;
    return rive_input_name(rive_obj->rive, index);
}

rive_instance_t* lv_rive_get_instance(lv_obj_t* obj)
{
    lv_rive_t* rive_obj = (lv_rive_t*)obj;
    return rive_obj->rive;
}
