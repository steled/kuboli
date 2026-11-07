/* Every care gesture under every disturbance (ADR 0019, step 5): feeding, washing, brushing,
 * playing, stroking and the parents' hold must work while confetti falls, the cake waits, the
 * timer rings, a bubble shows, a star waits or Kuboli lies on its side (user, 2026-10-21:
 * confetti once got in the way of washing). Real drags, aimed at where the mouth really is. */
#include <stdio.h>
#include <string.h>

#include "sim.h"
#include "ui_kuboli.h"

#define BTN_X(i) (240 + (2 * (i) - 3) * 102 / 2)
#define BTN_Y 410
#define LIFT 85 /* the dragged item floats this far above the finger (DRAG_LIFT_PX) */

typedef enum { G_FEED, G_WASH, G_BRUSH, G_PLAY, G_STROKE, G_HOLD, G_COUNT } gesture_t;
static const char *const k_gesture[G_COUNT] = {"feed", "wash", "brush", "play", "stroke", "hold"};

typedef enum {
    D_NONE,
    D_CONFETTI,
    D_CAKE,
    D_ALARM,
    D_BATTERY,
    D_STAR,
    D_RIGHT,
    D_HEAD,
    D_LEFT,
    D_DIZZY,
} disturb_t;

static lv_point_t finger_for(lv_point_t item)
{
    return (lv_point_t){item.x, LV_MIN(item.y + LIFT, H - 1)};
}

static lv_point_t body_centre(void)
{
    lv_area_t a;
    ui_kuboli_body_area(&a);
    return (lv_point_t){(a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2};
}

/* strokes needed when nothing disturbs (interact_ruhig): with a disturbance at most a quarter
 * more, or the disturbance makes the care harder ("washing works worse", user 2026-10-21) */
#define WASH_STROKES 21
#define BRUSH_STROKES 41

/* drags from a button to the item position and scrubs there until want is traced; returns the
 * strokes needed */
static int scrub(int btn, lv_point_t at, int32_t dx, const char *want)
{
    const lv_point_t f = finger_for(at);
    drag((lv_point_t){BTN_X(btn), BTN_Y}, f, 500, false);
    int i = 0;
    for (; i < 60 && !traced(want); i++) {
        move_to((lv_point_t){f.x + (i % 2 ? -dx : dx), f.y}, 150);
    }
    printf("scrub: %d strokes for %s\n", i, want);
    release();
    run_for(300);
    return i;
}

/* alarm: the alarm rings, its buttons are hidden (the counts of strokes do not apply) */
static bool gesture(gesture_t g, bool alarm)
{
    ui_input_activity(); /* the buttons are shown */
    run_for(200);
    switch (g) {
    case G_FEED: {
        const lv_point_t f = finger_for(ui_kuboli_mouth());
        drag((lv_point_t){BTN_X(0), BTN_Y}, f, 600, false);
        run_for(300);
        release();
        run_for(300);
        return traced("action feed ok");
    }
    case G_WASH: {
        const int n = scrub(2, body_centre(), 45, "action wash ok");
        EXPECT(alarm || n <= WASH_STROKES * 5 / 4, "washing took %d strokes (calm: %d)", n,
               WASH_STROKES);
        return traced("action wash ok");
    }
    case G_BRUSH: {
        const int n = scrub(2, ui_kuboli_mouth(), 40, "action brush ok");
        EXPECT(alarm || n <= BRUSH_STROKES * 5 / 4, "brushing took %d strokes (calm: %d)", n,
               BRUSH_STROKES);
        return traced("action brush ok");
    }
    case G_PLAY: /* hide and seek, played to the end (ADR 0020) */
        return play_hide_game(1) && traced("action play ok");
    case G_STROKE: {
        const lv_point_t c = body_centre();
        press(c.x - 30, c.y);
        run_for(60);
        move_to((lv_point_t){c.x + 30, c.y}, 200);
        move_to((lv_point_t){c.x - 30, c.y}, 200);
        release();
        run_for(300);
        return traced("action pet ok");
    }
    case G_HOLD:
    default: {
        hold_bar();
        const bool open = ui_debug_parents_is_open();
        ui_debug_close_parents();
        run_for(300);
        return open;
    }
    }
}

static void disturb(disturb_t d, gesture_t g)
{
    /* an adult who wants exactly this care */
    pet_state_t s = pet_with(15, 50, 80, 50, g == G_WASH ? 15 : 80, false);
    s.teeth_due = g == G_BRUSH;
    if (d == D_CONFETTI) {
        s.hatch_utc = SCENE_T0 - 14 * DAY; /* two weeks old today */
        s.age_s = 14 * DAY;
    } else if (d == D_CAKE) {
        s.age_s = 7 * DAY; /* the baby's 7th day: the cake waits */
        s.hatch_utc = SCENE_T0 - 7 * DAY - 3600;
        s.grown = PET_STAGE_BABY + 1;
    } else if (d == D_STAR) {
        s.stars = 3;
        s.star_pending = 1;
    }
    set_pet(&s);
    ui_debug_reset_birthday();
    ui_input_activity();
    run_for(500);
    switch (d) {
    case D_CONFETTI:
        run_for(800); /* the note and the first burst */
        break;
    case D_CAKE:
        run_for(5500);
        EXPECT(ui_debug_growing(), "no cake to disturb");
        break;
    case D_ALARM:
        ui_debug_start_timer(1);
        run_for(2000);
        EXPECT(ui_debug_timer_ringing(), "no alarm to disturb");
        break;
    case D_BATTERY: {
        const ui_battery_t low = {.pct = 15, .usb = false, .full = false};
        ui_set_battery(&low);
        run_for(800);
        break;
    }
    case D_RIGHT:
        tilt_for(-1000, 0, 0, 4000);
        run_for(1500);
        break;
    case D_HEAD:
        tilt_for(0, -1000, 0, 4000);
        run_for(1500);
        break;
    case D_LEFT:
        tilt_for(1000, 0, 0, 4000);
        run_for(1500);
        break;
    case D_DIZZY:
        ui_input_shake(true);
        run_for(400);
        break;
    case D_STAR:
    case D_NONE:
    default:
        run_for(1000);
        break;
    }
}

static void interact(disturb_t d, const char *name)
{
    sim_board_timing(true); /* as slow as the board: busy screens read the finger less often */
    for (int g = 0; g < G_COUNT; g++) {
        disturb(d, (gesture_t)g);
        trace_clear();
        char shot_name[64];
        snprintf(shot_name, sizeof(shot_name), "i-%s-%s", name, k_gesture[g]);
        bool ok = gesture((gesture_t)g, d == D_ALARM);
        /* by design a tap on Kuboli switches the alarm off or lets it grow first; while the
         * alarm rings the buttons are hidden (user, 2026-11-07), so the first touch of any care
         * switches it off, and no game starts */
        if (d == D_ALARM && g != G_HOLD) {
            ok = traced("alarm off") && !traced("game chooser");
        } else if (g == G_STROKE && d == D_CAKE) {
            ok = traced("grow tapped");
        }
        shot(shot_name);
        EXPECT(ok, "%s does not work with %s; trace:\n%s", k_gesture[g], name, trace_text());
        run_for(4000); /* settle before the next one */
    }
}

SIM_TEST(interact_ruhig)
{
    interact(D_NONE, "ruhig");
}
SIM_TEST(interact_konfetti)
{
    interact(D_CONFETTI, "konfetti");
}
SIM_TEST(interact_torte)
{
    interact(D_CAKE, "torte");
}
SIM_TEST(interact_wecker)
{
    interact(D_ALARM, "wecker");
}
SIM_TEST(interact_akku)
{
    interact(D_BATTERY, "akku");
}
SIM_TEST(interact_stern)
{
    interact(D_STAR, "stern");
}
SIM_TEST(interact_rechts)
{
    interact(D_RIGHT, "rechts");
}
SIM_TEST(interact_kopf)
{
    interact(D_HEAD, "kopf");
}
SIM_TEST(interact_links)
{
    interact(D_LEFT, "links");
}
SIM_TEST(interact_verwirrt)
{
    interact(D_DIZZY, "verwirrt");
}
