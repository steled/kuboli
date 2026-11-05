/* LVGL configuration of the PC simulator. Only what differs from LVGL's defaults; keep the
 * look-relevant options in line with the firmware (firmware/sdkconfig.defaults). */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565 /* like the CO5300 (LVGL 9.6) */
#define LV_USE_OS LV_OS_NONE
/* the firmware's heap (CONFIG_LV_MEM_SIZE): in a 32-bit build (like the ESP32-S3) "No memory"
 * shows here as on the board; 64-bit pointers make LVGL's objects bigger, so twice as much */
#if __SIZEOF_POINTER__ == 4
#define LV_MEM_SIZE 98304
#else
#define LV_MEM_SIZE (2 * 98304)
#endif
/* simple layers in 16 KB chunks like the firmware (sdkconfig.defaults) */
#define LV_DRAW_LAYER_SIMPLE_BUF_SIZE 16384
#ifdef KUBOLI_SIM_ASAN /* AddressSanitizer sees every LVGL allocation */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#endif
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#ifndef KUBOLI_SIM_HEADLESS
#define LV_USE_SDL 1
#endif
#define LV_SDL_INCLUDE_PATH <SDL2/SDL.h>
#define LV_SDL_RENDER_MODE LV_DISPLAY_RENDER_MODE_DIRECT
#define LV_SDL_BUF_COUNT 1

#endif
