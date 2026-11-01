#include "inject.h"

#include "board_display.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "lvgl.h"

static volatile int64_t s_tilt_until, s_key_until[8];
static volatile int16_t s_x, s_y, s_z;

static int64_t now_us(void)
{
    return esp_timer_get_time();
}

/* The touches in order, until LVGL read them: one per read, so a short tap while LVGL draws
 * (e.g. just after the screen came on) is not lost and quick taps do not merge into one long
 * press (board, 2026-11-01). */
#define TOUCH_QUEUE 16
typedef struct {
    bool pressed;
    int16_t x, y;
} touch_t;
static lv_indev_t *s_pointer;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static touch_t s_queue[TOUCH_QUEUE], s_last;
static uint8_t s_head, s_count;

static void pointer_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    taskENTER_CRITICAL(&s_mux);
    if (s_count) {
        s_last = s_queue[s_head];
        s_head = (uint8_t)((s_head + 1) % TOUCH_QUEUE);
        s_count--;
    }
    const touch_t t = s_last;
    taskEXIT_CRITICAL(&s_mux);
    data->point.x = t.x;
    data->point.y = t.y;
    data->state = t.pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void inject_touch(bool pressed, int16_t x, int16_t y)
{
    if (!s_pointer && board_display_lock(1000)) {
        s_pointer = lv_indev_create();
        lv_indev_set_type(s_pointer, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(s_pointer, pointer_read);
        board_display_unlock();
    }
    taskENTER_CRITICAL(&s_mux);
    const touch_t *prev = s_count ? &s_queue[(s_head + s_count - 1) % TOUCH_QUEUE] : &s_last;
    touch_t t = {pressed, x, y};
    if (!pressed) { /* lifted where it was, so LVGL sees a tap there */
        t.x = prev->x;
        t.y = prev->y;
    }
    if (s_count == TOUCH_QUEUE) { /* LVGL far behind: a drag's newest point moves on */
        if (prev->pressed) {
            s_queue[(s_head + s_count - 1) % TOUCH_QUEUE] = t;
        }
    } else {
        s_queue[(s_head + s_count) % TOUCH_QUEUE] = t;
        s_count++;
    }
    taskEXIT_CRITICAL(&s_mux);
}

void inject_tilt(int16_t x_mg, int16_t y_mg, int16_t z_mg, uint32_t ms)
{
    s_x = x_mg;
    s_y = y_mg;
    s_z = z_mg;
    s_tilt_until = now_us() + (int64_t)ms * 1000;
}

void inject_key(int key, uint32_t ms)
{
    if (key >= 0 && key < 8) {
        s_key_until[key] = now_us() + (int64_t)ms * 1000;
    }
}

bool inject_imu(board_imu_sample_t *s)
{
    if (now_us() >= s_tilt_until) {
        return false;
    }
    s->x_mg = s_x;
    s->y_mg = s_y;
    s->z_mg = s_z;
    return true;
}

bool inject_key_pressed(int key)
{
    return key >= 0 && key < 8 && now_us() < s_key_until[key];
}
