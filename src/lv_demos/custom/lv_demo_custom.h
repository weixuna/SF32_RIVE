/**
 * @file lv_demo_custom.h
 * @brief Custom LVGL Demo Application
 */

#ifndef LV_DEMO_CUSTOM_H
#define LV_DEMO_CUSTOM_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************
 *      INCLUDES
 *********************/
#include "../lv_demos.h"

    /*********************
     *      DEFINES
     *********************/

    /**********************
     *      TYPEDEFS
     **********************/

    /**********************
     * GLOBAL PROTOTYPES
     **********************/

    /**
     * Create a custom demo application
     */
    void lv_demo_custom(void);

    /**
     * Close the custom demo application
     */
    void lv_demo_custom_close(void);

    /**
     * Update the displayed image with new data
     * @param image_data pointer to image data
     * @param width image width
     * @param height image height
     * @param format image format (0: RGB565, 1: RGB888, 2: ARGB8888)
     */
    void lv_demo_custom_update_image(uint8_t *image_data, uint32_t width, uint32_t height, uint8_t format);

    /**********************
     *      MACROS
     **********************/

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*LV_DEMO_CUSTOM_H*/
