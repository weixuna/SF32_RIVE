/**
 * @file lv_demo_custom.c
 * @brief Custom LVGL Demo Application Implementation
 */

#include "lv_demo_custom.h"

#if LV_USE_DEMO_CUSTOM

#if defined(RIVE_SF32_AVAILABLE)
#include "lv_rive.h"
#include "rive_loader_asset.h"
#endif

#include "rtthread.h"

/*********************
 *      DEFINES
 *********************/
#define LABEL_TEXT "Hello LVGL!"
#define RIVE_RENDER_SCALE 2
#define RIVE_MAX_RENDER_SIDE 201
#define RIVE_MIN_RENDER_SIDE 96
#define RIVE_RENDER_STEP 21
#define RIVE_IMPORT_HEADROOM (128 * 1024U)
#define RIVE_EST_BYTES_PER_PIXEL 8U

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void create_main_ui(void);
static void create_image_demo(void);
static void create_rive_demo(void);
static void create_status_text(const char *text);
static void rive_touch_event_cb(lv_event_t *e);
static void rive_forward_pointer(lv_obj_t *obj, lv_event_code_t code);

/**********************
 *  STATIC VARIABLES
 **********************/
static lv_obj_t *main_screen = NULL;
static lv_obj_t *status_label = NULL;
static lv_obj_t *value_label = NULL;
static bool rive_touch_active = false;
static lv_coord_t rive_render_size = 0;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_demo_custom(void)
{
    LV_LOG_USER("Custom demo starting...");

    /* 使用当前屏幕并设置黑色背景 */
    main_screen = lv_scr_act();

    /* 清除屏幕内容 */
    lv_obj_clean(main_screen);
    lv_obj_clear_flag(main_screen, LV_OBJ_FLAG_SCROLLABLE);

    /* 设置黑色背景 */
    lv_obj_set_style_bg_color(main_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(main_screen, LV_OPA_COVER, LV_PART_MAIN);

    /* 创建主 UI */
    create_main_ui();

    LV_LOG_USER("Custom demo started successfully!");
}

void lv_demo_custom_close(void)
{
    if (main_screen)
    {
        lv_obj_del(main_screen);
        main_screen = NULL;
        status_label = NULL;
        value_label = NULL;
    }
    LV_LOG_USER("Custom demo closed");
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void create_main_ui(void)
{
    /* 创建图片显示 */
    create_rive_demo();
}

static void create_rive_demo(void)
{
#if defined(RIVE_SF32_AVAILABLE)
    lv_coord_t hor = lv_disp_get_hor_res(NULL);
    lv_coord_t ver = lv_disp_get_ver_res(NULL);
    lv_coord_t side = hor < ver ? hor : ver;
    lv_coord_t render_side;
    int input_count;
    int i;
    rt_uint32_t total = 0;
    rt_uint32_t used = 0;
    rt_uint32_t max_used = 0;
    rt_uint32_t available;

    if (side < 120)
    {
        side = 120;
    }

    rt_memory_info(&total, &used, &max_used);
    available = total > used ? (total - used) : 0;

    render_side = side / RIVE_RENDER_SCALE;
    if (render_side < 80)
    {
        render_side = side;
    }
    if (render_side > RIVE_MAX_RENDER_SIDE)
    {
        render_side = RIVE_MAX_RENDER_SIDE;
    }

    while (render_side >= RIVE_MIN_RENDER_SIDE)
    {
        rt_uint32_t needed = (rt_uint32_t)(render_side * render_side * RIVE_EST_BYTES_PER_PIXEL);
        if (available >= (needed + RIVE_IMPORT_HEADROOM))
        {
            break;
        }
        render_side -= RIVE_RENDER_STEP;
    }

    rt_kprintf("[custom] Rive mem: total=%u used=%u avail=%u start=%d\n",
               total, used, available, render_side);

    while (render_side >= RIVE_MIN_RENDER_SIDE)
    {
        lv_obj_t *rive_obj = lv_rive_create_scaled(main_screen, side, side, render_side, render_side);
        lv_obj_center(rive_obj);
        lv_rive_set_fit(rive_obj, RIVE_FIT_CONTAIN, RIVE_ALIGN_CENTER);
        lv_rive_set_fps(rive_obj, 30);
        lv_obj_add_flag(rive_obj, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(rive_obj, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(rive_obj, rive_touch_event_cb, LV_EVENT_PRESSED, NULL);
        lv_obj_add_event_cb(rive_obj, rive_touch_event_cb, LV_EVENT_PRESSING, NULL);
        lv_obj_add_event_cb(rive_obj, rive_touch_event_cb, LV_EVENT_RELEASED, NULL);

        rt_kprintf("[custom] Trying Rive render size: %d x %d\n", render_side, render_side);
        if (lv_rive_load(rive_obj, loader_riv_data, loader_riv_size))
        {
            rive_render_size = render_side;
            input_count = lv_rive_input_count(rive_obj);
            rt_kprintf("[custom] Rive input count: %d\n", input_count);
            for (i = 0; i < input_count; ++i)
            {
                const char *name = lv_rive_input_name(rive_obj, i);
                rt_kprintf("[custom] Rive input[%d]: %s\n", i, name ? name : "<null>");
            }
            rt_kprintf("[custom] Rive loaded with render size: %d x %d\n", render_side, render_side);
            return;
        }

        lv_obj_del(rive_obj);
        render_side -= RIVE_RENDER_STEP;
    }

    rt_kprintf("[custom] Rive unavailable with current heap, fallback to image demo\n");
    create_image_demo();
    return;
#else
    create_status_text("Rive engine missing\nfill rive-runtime and thorvg");
    return;
#endif
}

static void create_image_demo(void)
{
    LV_IMG_DECLARE(sanrenzu);

    lv_obj_t *img = lv_img_create(main_screen);
    lv_img_set_src(img, &sanrenzu);
    lv_obj_center(img);
}

static void create_status_text(const char *text)
{
    lv_obj_t *label = lv_label_create(main_screen);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label);
}

static void rive_touch_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);

    if (!obj) return;

    if (code == LV_EVENT_PRESSED)
    {
        rive_touch_active = true;
    }
    else if (code == LV_EVENT_RELEASED)
    {
        rive_touch_active = false;
    }

    rive_forward_pointer(obj, code);
}

static void rive_forward_pointer(lv_obj_t *obj, lv_event_code_t code)
{
#if defined(RIVE_SF32_AVAILABLE)
    rive_instance_t *rive;
    lv_indev_t *indev;
    lv_point_t point;
    lv_area_t coords;
    lv_coord_t obj_w;
    lv_coord_t obj_h;
    float sx;
    float sy;
    float ax = 0.0f;
    float ay = 0.0f;

    if (!obj) return;

    rive = lv_rive_get_instance(obj);
    indev = lv_indev_get_act();
    if (!rive || !indev) return;

    lv_indev_get_point(indev, &point);
    lv_obj_get_coords(obj, &coords);
    obj_w = lv_area_get_width(&coords);
    obj_h = lv_area_get_height(&coords);
    if (obj_w <= 0 || obj_h <= 0) return;

    sx = (float)(point.x - coords.x1);
    sy = (float)(point.y - coords.y1);
    if (rive_render_size > 0)
    {
        sx = (sx * (float)rive_render_size) / (float)obj_w;
        sy = (sy * (float)rive_render_size) / (float)obj_h;
    }
    rive_screen_to_artboard(rive, sx, sy, &ax, &ay);

    if (code == LV_EVENT_PRESSED)
    {
        rt_kprintf("[custom] pointer down: sx=%.2f sy=%.2f ax=%.2f ay=%.2f\n", sx, sy, ax, ay);
        rive_pointer_down(rive, ax, ay);
    }
    else if (code == LV_EVENT_PRESSING)
    {
        if (rive_touch_active)
        {
            rive_pointer_move(rive, ax, ay);
        }
    }
    else if (code == LV_EVENT_RELEASED)
    {
        rt_kprintf("[custom] pointer up: sx=%.2f sy=%.2f ax=%.2f ay=%.2f\n", sx, sy, ax, ay);
        rive_pointer_up(rive, ax, ay);
    }
#else
    LV_UNUSED(obj);
    LV_UNUSED(code);
#endif
}

#endif /*LV_USE_DEMO_CUSTOM*/
