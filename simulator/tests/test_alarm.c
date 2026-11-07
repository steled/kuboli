/* Kuboli as an alarm clock (user, 2026-11-06, mockup A3): when the parents' timer runs out,
 * Kuboli grows two bells and little clock feet in its look's darker colour, a hammer swings
 * between the bells, sound waves and notes rise; it laughs with glittering eyes, rosy cheeks
 * and an open mouth with its tongue, and hops while it rings. The ringing sounds every 5 s in
 * the first minute, then every 10 s, and after 5 minutes it only rings visibly; the screen
 * stays on until the child taps Kuboli. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui_kuboli.h"

static int count(const char *text, const char *what)
{
    int n = 0;
    for (const char *p = text; (p = strstr(p, what)) != NULL; p += strlen(what)) {
        n++;
    }
    return n;
}

/* the timer runs out; returns once Kuboli rings (at most 4 s) */
static void ring_now(void)
{
    ui_input_activity();
    ui_debug_start_timer(2);
    for (int i = 0; i < 40 && !ui_debug_timer_ringing(); i++) {
        run_for(100);
    }
    EXPECT(ui_debug_timer_ringing(), "the timer did not ring");
}

static uint32_t luma(lv_color_t c)
{
    return (uint32_t)c.red * 299 + (uint32_t)c.green * 587 + (uint32_t)c.blue * 114;
}

/* the clock parts are there, on the head and below the body, in a darker colour than the body */
static void expect_clock(const char *ctx)
{
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.ringing, "%s: not ringing", ctx);
    EXPECT(p.body && p.bell[0] && p.bell[1] && p.hammer && p.foot[0] && p.foot[1],
           "%s: no bells, hammer or feet", ctx);
    EXPECT(p.wave[0] && p.wave[1], "%s: no sound waves", ctx);
    if (!p.body || !p.bell[0] || !p.bell[1] || !p.foot[0] || !p.foot[1]) {
        return;
    }
    lv_area_t body, b;
    lv_obj_get_coords(p.body, &body);
    const int32_t s = lv_area_get_width(&body);
    /* bells: on the head side, touching the body (in the face's coordinates) */
    for (int i = 0; i < 2; i++) {
        lv_obj_get_coords(p.bell[i], &b);
        const bool touches =
            b.x2 >= body.x1 && b.x1 <= body.x2 && b.y2 >= body.y1 && b.y1 <= body.y2;
        EXPECT(touches, "%s: bell %d does not touch the body", ctx, i);
        const int32_t cx = (b.x1 + b.x2) / 2 - (body.x1 + body.x2) / 2;
        const int32_t cy = (b.y1 + b.y2) / 2 - (body.y1 + body.y2) / 2;
        /* the head is up when upright, then turns clockwise with the face */
        const int32_t up[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        const int32_t along = cx * up[p.orient & 3][0] + cy * up[p.orient & 3][1];
        EXPECT(along > s / 3, "%s: bell %d not at the head (%d px from the centre)", ctx, i,
               (int)along);
        const lv_color_t bell = lv_obj_get_style_arc_color(p.bell[i], LV_PART_INDICATOR);
        const lv_color_t bottom = lv_obj_get_style_bg_grad_color(p.body, 0);
        EXPECT(luma(bell) < luma(bottom), "%s: bell %d not darker than the body", ctx, i);
    }
    for (int i = 0; i < 2; i++) {
        lv_obj_get_coords(p.foot[i], &b);
        const int32_t cx = (b.x1 + b.x2) / 2 - (body.x1 + body.x2) / 2;
        const int32_t cy = (b.y1 + b.y2) / 2 - (body.y1 + body.y2) / 2;
        const int32_t down[4][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
        const int32_t along = cx * down[p.orient & 3][0] + cy * down[p.orient & 3][1];
        EXPECT(along > s / 3, "%s: foot %d not below the body", ctx, i);
    }
}

/* the laughing, beaming face of A3 */
static void expect_laugh(const char *ctx)
{
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.eye[0] && p.eye[1] && p.glint[0] && p.glint[1], "%s: no glittering eyes", ctx);
    EXPECT(p.cheek[0] && p.cheek[1], "%s: no rosy cheeks", ctx);
    EXPECT(p.mouth && p.grin_tongue && p.mouth == p.teeth,
           "%s: not the open laughing mouth with the tongue", ctx);
    EXPECT(!p.grin_tooth, "%s: teeth in the laughing mouth", ctx);
}

SIM_TEST(alarm_rings_like_a_clock)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ring_now();
    run_for(1200);
    expect_clock("adult");
    expect_laugh("adult");
    EXPECT(find_text("Die Zeit ist um!"), "no speech bubble");
    shot("10h-wecker-klingelt");
    /* it keeps moving between the sounds: the hop and the hammer */
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    lv_area_t a, b;
    lv_obj_get_coords(p.body, &a);
    lv_obj_get_coords(p.hammer, &b);
    bool hopped = false, swung = false;
    for (int i = 0; i < 20; i++) {
        run_for(50);
        lv_area_t a2, b2;
        lv_obj_get_coords(p.body, &a2);
        lv_obj_get_coords(p.hammer, &b2);
        hopped |= a2.y1 != a.y1;
        swung |= b2.x1 - a2.x1 != b.x1 - a.x1;
    }
    EXPECT(hopped, "Kuboli does not hop while ringing");
    EXPECT(swung, "the hammer does not swing");
}

/* every stage and look: the clock in the look's own darker colour, and also lying on a side */
SIM_TEST(alarm_in_every_look)
{
    static const int ages[3] = {1, 9, 40};
    for (int a = 0; a < 3; a++) {
        for (int t = 0; t < PET_THEME_COUNT; t++) {
            pet_state_t s = pet_with(ages[a], 80, 80, 80, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)t;
            set_pet(&s);
            ring_now();
            run_for(1200);
            char ctx[48];
            snprintf(ctx, sizeof(ctx), "stage %d theme %d", a, t);
            expect_clock(ctx);
            expect_laugh(ctx);
            char name[48];
            snprintf(name, sizeof(name), "wecker-%d-%d", a, t);
            shot(name);
            tap(240, 240);
            run_for(1500);
        }
    }
    pet_state_t s = pet_with(40, 80, 80, 80, 80, false);
    set_pet(&s);
    tilt_for(1000, 0, 0, 4000); /* fallen onto a side */
    ring_now();
    run_for(1200);
    expect_clock("fallen over");
    shot("wecker-umgefallen");
}

/* every 5 s in the first minute, then every 10 s; after 5 minutes only visibly, the screen on */
SIM_TEST(alarm_rhythm)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ring_now();
    trace_clear();
    run_for(59500);
    EXPECT(count(trace_text(), "sound alarm") == 11, "first minute: %d rings, not 11 (every 5 s)",
           count(trace_text(), "sound alarm"));
    trace_clear();
    run_for(60000);
    EXPECT(count(trace_text(), "sound alarm") == 6, "second minute: %d rings, not 6 (every 10 s)",
           count(trace_text(), "sound alarm"));
    run_for(181000); /* to 5 min 1 s */
    trace_clear();
    run_for(120000);
    EXPECT(count(trace_text(), "sound alarm") == 0, "still ringing aloud after 5 minutes");
    EXPECT(ui_debug_timer_ringing() && ui_screen_is_on(), "no longer ringing visibly");
    expect_clock("after 7 minutes");
}

/* does Kuboli move (hop or hammer) during these ms? (always lets them all pass) */
static bool moving(uint32_t ms)
{
    bool moved = false;
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    lv_area_t a, b;
    lv_obj_get_coords(p.body, &a);
    lv_obj_get_coords(p.hammer, &b);
    for (uint32_t t = 0; t < ms; t += 50) {
        run_for(50);
        lv_area_t a2, b2;
        lv_obj_get_coords(p.body, &a2);
        lv_obj_get_coords(p.hammer, &b2);
        moved |= a2.y1 != a.y1 || b2.x1 != b.x1;
    }
    return moved;
}

/* it rings in bursts with a short rest between them (user, 2026-11-06, on the device): moving
 * for 2 s after each ring, then still; after 5 minutes the same, only silent */
SIM_TEST(alarm_pauses_between_rings)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ring_now();
    EXPECT(moving(1000), "no movement right after the ring");
    run_for(1300); /* the burst is over (2 s), the next ring at 5 s */
    EXPECT(!moving(1200), "no rest between the rings");
    expect_clock("resting");
    run_for(1000); /* past the next ring */
    EXPECT(moving(1000), "no movement after the next ring");
    run_for(300000); /* silent after 5 minutes, still in bursts */
    bool rested = false, moved = false;
    for (int i = 0; i < 25; i++) {
        const bool m = moving(400);
        rested |= !m;
        moved |= m;
    }
    EXPECT(moved && rested, "silent: not in bursts (moved %d, rested %d)", moved, rested);
}

/* on a birthday the alarm drew slowly (user, 2026-11-07, on device 2: 24 frames/s and 78 %
 * busy with the alarm alone): no confetti while it rings, it has the stage like without the party
 * hat; the waves and notes pulse without a layer (no object opacity, which LVGL draws into an
 * extra buffer first) */
SIM_TEST(alarm_light_to_draw)
{
    pet_state_t s = pet_with(92, 80, 80, 80, 80, false);
    s.hatch_utc = SCENE_T0 - 92 * DAY; /* three months old today */
    set_pet(&s);
    ui_debug_reset_birthday();
    ui_input_activity();
    run_for(400); /* the birthday's confetti is falling */
    EXPECT(ui_debug_confetti_shown() > 0, "no birthday confetti to begin with");
    ring_now();
    run_for(300);
    EXPECT(ui_debug_confetti_shown() == 0, "the confetti goes on while it rings");
    bool layer = false;
    for (int t = 0; t < 60000; t += 100) {
        run_for(100);
        EXPECT(ui_debug_confetti_shown() == 0, "confetti while it rings (after %d ms)", t);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        for (int i = 0; i < 2; i++) {
            layer |= p.wave[i] && lv_obj_get_style_opa(p.wave[i], 0) != LV_OPA_COVER;
            layer |= p.note[i] && lv_obj_get_style_opa(p.note[i], 0) != LV_OPA_COVER;
        }
        if (layer || ui_debug_confetti_shown()) {
            break;
        }
    }
    EXPECT(!layer, "the waves or notes pulse with the object opacity (an extra layer)");
}

/* the drawn width of the dark mouth (upright): the laughing mouth over its whole box (widest at
 * the top), the smile only in the lower half of its square arc box (it reaches up to the eyes) */
static int32_t mouth_width(lv_obj_t *mouth, bool arc)
{
    sim_refr_now();
    lv_area_t a;
    lv_obj_get_coords(mouth, &a);
    int32_t x1 = INT32_MAX, x2 = INT32_MIN;
    for (int32_t y = LV_MAX(arc ? (a.y1 + a.y2) / 2 : a.y1, 0); y <= LV_MIN(a.y2, 479); y++) {
        for (int32_t x = LV_MAX(a.x1, 0); x <= LV_MIN(a.x2, 479); x++) {
            if (luma(sim_pixel(x, y)) < 60 * 1000) {
                x1 = LV_MIN(x1, x);
                x2 = LV_MAX(x2, x);
            }
        }
    }
    return x1 <= x2 ? x2 - x1 + 1 : 0;
}

/* in the rest between the rings the mouth closes (user, 2026-11-07, mockup P3): laughing eyes
 * (arcs) and a closed smile exactly as wide as the open laughing mouth, in every stage and look */
SIM_TEST(alarm_rest_face)
{
    static const int ages[3] = {1, 9, 40};
    for (int a = 0; a < 3; a++) {
        for (int t = 0; t < PET_THEME_COUNT; t++) {
            pet_state_t s = pet_with(ages[a], 80, 80, 80, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)t;
            set_pet(&s);
            ring_now();
            run_for(600);
            char ctx[48];
            snprintf(ctx, sizeof(ctx), "stage %d theme %d", a, t);
            ui_kuboli_parts_t p;
            ui_kuboli_debug_parts(&p);
            EXPECT(p.mouth && p.mouth == p.teeth && !p.eyes_happy,
                   "%s: not laughing while it rings", ctx);
            const int32_t open = p.mouth ? mouth_width(p.mouth, false) : 0;
            run_for(2000); /* the rest */
            ui_kuboli_debug_parts(&p);
            EXPECT(p.mouth && p.mouth != p.teeth && p.eyes_happy && !p.glint[0],
                   "%s: no closed smile and laughing eyes in the rest", ctx);
            const int32_t closed = p.mouth ? mouth_width(p.mouth, true) : 0;
            EXPECT(open > 0 && LV_ABS(closed - open) <= 3,
                   "%s: the closed mouth is %d px wide, the open one %d px", ctx, (int)closed,
                   (int)open);
            if (t == 0) {
                char name[48];
                snprintf(name, sizeof(name), "wecker-pause-%d", a);
                shot(name);
            }
            tap(240, 240);
            run_for(1500);
        }
    }
}

/* picked up or a key pressed while it rings: the buttons stay hidden (user, 2026-11-07: picking it
 * up sometimes showed them); the first tap still switches it off and shows them */
SIM_TEST(alarm_no_buttons_while_ringing)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ring_now();
    run_for(500);
    EXPECT(!ui_controls_shown(), "the buttons show when it starts ringing");
    ui_input_pickup();
    run_for(300);
    EXPECT(!ui_controls_shown(), "picking it up showed the buttons while it rings");
    ui_input_activity();
    run_for(300);
    EXPECT(!ui_controls_shown(), "a key showed the buttons while it rings");
    EXPECT(ui_debug_timer_ringing(), "picking it up switched the alarm off");
    tap(240, 240);
    run_for(500);
    EXPECT(!ui_debug_timer_ringing(), "the tap did not switch it off");
    ui_input_activity();
    run_for(300);
    EXPECT(ui_controls_shown(), "no buttons after the alarm");
}

/* tapping Kuboli switches it off; then everything is as before the alarm */
SIM_TEST(alarm_off_restores)
{
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(2000);
    char *before = kuboli_snapshot();
    ring_now();
    run_for(3000);
    tap(240, 240);
    EXPECT(!ui_debug_timer_ringing(), "tapping did not switch the alarm off");
    run_for(6000); /* past the "Timer off!" bubble */
    ui_input_activity();
    run_for(1000);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(!p.ringing && !p.bell[0] && !p.hammer && !p.foot[0] && !p.wave[0] && !p.glint[0],
           "clock parts left after switching off");
    char *after = kuboli_snapshot();
    EXPECT(strcmp(before, after) == 0, "not as before the alarm:\n--- before\n%s\n--- after\n%s",
           before, after);
    free(before);
    free(after);
}
