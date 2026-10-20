/* LVGL configuration of the PC simulator. Only what differs from LVGL's defaults; keep the
 * look-relevant options in line with the firmware (firmware/sdkconfig.defaults). */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565 /* like the CO5300 (LVGL 9.6) */
#define LV_USE_OS LV_OS_NONE
#define LV_MEM_SIZE (256 * 1024)
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#define LV_USE_SDL 1
#define LV_SDL_INCLUDE_PATH <SDL2/SDL.h>
#define LV_SDL_RENDER_MODE LV_DISPLAY_RENDER_MODE_DIRECT
#define LV_SDL_BUF_COUNT 1

#endif
