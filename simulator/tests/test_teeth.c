/* Kuboli shows its teeth while they are brushed (user, 2026-11-03, mockup B, the baby A): both
 * rows of teeth in a rounded frame, the baby grins with two little teeth and its tongue. They
 * are dirty at first and get cleaner with the brushing, like the face with the soap; clean,
 * they sparkle. */
#include <stdio.h>
#include <stdlib.h>

#include "sim.h"
#include "ui_kuboli.h"

#define WASH_BTN ((lv_point_t){293, 410})

static const char *const k_theme_name[PET_THEME_COUNT] = {
    "klassisch", "hamster", "kaetzchen", "huendchen", "blau", "gruen", "lila"};
static const char *const k_stage_name[3] = {"baby", "kind", "gross"};

/* a pet of this stage with its teeth due, hatched relative to the simulated clock (so it is not
 * due to grow) */
static pet_state_t teeth_due_at_stage(int stage, int theme)
{
    static const int k_age[3] = {1, 10, 40};
    pet_state_t s = pet_with(k_age[stage], 80, 80, 80, 80, false);
    s.grown = (uint8_t)(stage + 1);
    s.hatch_utc = sim_now() - (int64_t)k_age[stage] * 86400 - 3 * 3600;
    s.age_s = sim_now() - s.hatch_utc;
    s.last_utc = sim_now();
    s.themes = 0x7E;
    s.theme = (uint8_t)theme;
    s.teeth_due = 1;
    return s;
}

static lv_area_t area_of(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    return a;
}

static bool overlap(const lv_area_t *a, const lv_area_t *b)
{
    return a->x1 <= b->x2 && b->x1 <= a->x2 && a->y1 <= b->y2 && b->y1 <= a->y2;
}

static int stroke_n;

/* the toothbrush back and forth at the mouth */
static void strokes(int n)
{
    for (int i = 0; i < n; i++) {
        move_to((lv_point_t){stroke_n++ % 2 ? 200 : 280, 400}, 120);
    }
}

static int sparkles(const ui_kuboli_parts_t *p)
{
    int n = 0;
    for (int i = 0; i < 3; i++) {
        n += p->sparkle[i] != NULL;
    }
    return n;
}

/* the grin in the face: inside the body, in the middle, below the eyes, clear of a nose; the
 * baby's is open with a tongue */
static void check_grin(const ui_kuboli_parts_t *p, const char *ctx, int stage)
{
    EXPECT(p->teeth, "%s: no teeth while brushing", ctx);
    if (!p->teeth) {
        return;
    }
    const lv_area_t t = area_of(p->teeth), b = area_of(p->body);
    EXPECT(t.x1 > b.x1 + 2 && t.x2 < b.x2 - 2 && t.y1 > b.y1 + 2 && t.y2 < b.y2 - 2,
           "%s: teeth %d,%d-%d,%d not inside the body %d,%d-%d,%d", ctx, (int)t.x1, (int)t.y1,
           (int)t.x2, (int)t.y2, (int)b.x1, (int)b.y1, (int)b.x2, (int)b.y2);
    EXPECT(abs((int)(t.x1 + t.x2) - (int)(b.x1 + b.x2)) <= 4, "%s: teeth not in the middle", ctx);
    for (int i = 0; i < 2; i++) {
        if (p->eye[i]) {
            const lv_area_t e = area_of(p->eye[i]);
            EXPECT(t.y1 > e.y2, "%s: teeth reach up to eye %d", ctx, i);
        }
    }
    if (p->nose) {
        const lv_area_t n = area_of(p->nose);
        EXPECT(!overlap(&n, &t), "%s: teeth cover the nose", ctx);
    }
    EXPECT((p->grin_tongue != NULL) == (stage == 0), "%s: tongue %s", ctx,
           p->grin_tongue ? "shown" : "missing");
    EXPECT(sparkles(p) == 0, "%s: sparkles before the teeth are clean", ctx);
}

/* every stage and look: the grin while brushing; dirty at first, cleaner with every stroke,
 * sparkling when clean, the usual mouth again afterwards */
SIM_TEST(teeth_grin)
{
    for (int stage = 0; stage < 3; stage++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            char ctx[48];
            snprintf(ctx, sizeof ctx, "%s-%s", k_stage_name[stage], k_theme_name[th]);
            pet_state_t s = teeth_due_at_stage(stage, th);
            s.teeth_due = 0; /* clean first: brushing starts anew */
            set_pet(&s);
            run_for(100);
            s.teeth_due = 1;
            set_pet(&s);
            ui_input_activity();
            run_for(1500);
            ui_kuboli_parts_t p;
            ui_kuboli_debug_parts(&p);
            EXPECT(!p.teeth, "%s: teeth shown before brushing", ctx);
            stroke_n = 0;
            drag(WASH_BTN, (lv_point_t){240, 400}, 500, false);
            strokes(3);
            ui_kuboli_debug_parts(&p);
            check_grin(&p, ctx, stage);
            EXPECT(p.teeth_dirt > 200, "%s: teeth not dirty at first (%d)", ctx, p.teeth_dirt);
            if (th != PET_THEME_CLASSIC) {
                if (th <= PET_THEME_PUPPY) { /* below a nose */
                    char name[64];
                    snprintf(name, sizeof name, "05q-zaehne-%s", ctx);
                    shot(name);
                }
                release();
                run_for(300);
                ui_kuboli_debug_parts(&p);
                EXPECT(!p.teeth, "%s: teeth still shown after letting go", ctx);
                continue;
            }
            char name[48];
            snprintf(name, sizeof name, "05n-zaehne-%s-schmutzig", k_stage_name[stage]);
            shot(name);
            uint8_t last = p.teeth_dirt;
            bool half = false;
            for (int i = 0; i < 60 && ui_pet_state()->teeth_due; i++) {
                strokes(1);
                ui_kuboli_debug_parts(&p);
                if (!ui_pet_state()->teeth_due) {
                    break;
                }
                EXPECT(p.teeth, "%s: teeth gone during brushing", ctx);
                EXPECT(p.teeth_dirt <= last, "%s: teeth dirtier again (%d after %d)", ctx,
                       p.teeth_dirt, last);
                last = p.teeth_dirt;
                if (!half && last >= 64 && last <= 192) {
                    half = true;
                    snprintf(name, sizeof name, "05o-zaehne-%s-halb", k_stage_name[stage]);
                    shot(name);
                }
            }
            EXPECT(half, "%s: the dirt did not fade gradually", ctx);
            EXPECT(!ui_pet_state()->teeth_due, "%s: brushing did not clean the teeth", ctx);
            run_for(300);
            ui_kuboli_debug_parts(&p);
            EXPECT(p.teeth && p.teeth_dirt == 0, "%s: clean teeth not shown", ctx);
            EXPECT(sparkles(&p) >= 2, "%s: clean teeth do not sparkle (%d)", ctx, sparkles(&p));
            if (p.teeth) {
                const lv_area_t t = area_of(p.teeth), b = area_of(p.body);
                for (int i = 0; i < 3; i++) {
                    if (p.sparkle[i]) {
                        const lv_area_t sp = area_of(p.sparkle[i]);
                        EXPECT(sp.x2 >= b.x1 && sp.x1 <= b.x2 && sp.y1 >= b.y1 &&
                                   sp.y2 <= t.y2 + (t.y2 - t.y1),
                               "%s: sparkle %d away from the teeth", ctx, i);
                    }
                }
            }
            snprintf(name, sizeof name, "05p-zaehne-%s-sauber", k_stage_name[stage]);
            shot(name);
            release();
            run_for(2500);
            ui_kuboli_debug_parts(&p);
            EXPECT(!p.teeth && sparkles(&p) == 0 && p.mouth,
                   "%s: not back to the usual mouth after the sparkle", ctx);
        }
    }
}

/* letting go early keeps the progress: the next try starts as clean as the last one ended */
SIM_TEST(teeth_progress_kept)
{
    pet_state_t s = teeth_due_at_stage(2, PET_THEME_CLASSIC);
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    stroke_n = 0;
    drag(WASH_BTN, (lv_point_t){240, 400}, 500, false);
    strokes(20);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    const uint8_t before = p.teeth_dirt;
    EXPECT(p.teeth && before < 200, "brushing did not clean the teeth a little (%d)", before);
    release();
    run_for(600);
    drag(WASH_BTN, (lv_point_t){240, 400}, 500, false);
    strokes(1);
    ui_kuboli_debug_parts(&p);
    EXPECT(p.teeth && p.teeth_dirt <= before, "the second try started dirty again (%d after %d)",
           p.teeth_dirt, before);
    release();
    run_for(300);
}

/* fallen over, the mouth is where it is drawn: turned with the face (2026-11-03: the apple and
 * the toothbrush counted at the mouth of the standing Kuboli) */
SIM_TEST(mouth_turns_with_face)
{
    pet_state_t s = teeth_due_at_stage(2, PET_THEME_CLASSIC);
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    lv_area_t b = area_of(p.body);
    lv_point_t m = ui_kuboli_mouth();
    const int32_t dx0 = m.x - (b.x1 + b.x2) / 2, dy0 = m.y - (b.y1 + b.y2) / 2;
    EXPECT(dx0 == 0 && dy0 > 0, "standing, the mouth is not below the middle (%d,%d)", (int)dx0,
           (int)dy0);
    static const int16_t k_tilt[3][2] = {{-1000, 0}, {1000, 0}, {0, -1000}}; /* right, left, head */
    for (int i = 0; i < 3; i++) {
        set_pet(&s);
        tilt_for(k_tilt[i][0], k_tilt[i][1], 0, 4000);
        run_for(1500);
        ui_kuboli_debug_parts(&p);
        EXPECT(p.orient != 0, "tilt %d: did not fall over", i);
        b = area_of(p.body);
        m = ui_kuboli_mouth();
        int32_t ex = dx0, ey = dy0;
        for (int q = 0; q < p.orient; q++) { /* a quarter turn clockwise, as the face */
            const int32_t t = ex;
            ex = -ey;
            ey = t;
        }
        const int32_t dx = m.x - (b.x1 + b.x2) / 2, dy = m.y - (b.y1 + b.y2) / 2;
        EXPECT(abs((int)(dx - ex)) <= 2 && abs((int)(dy - ey)) <= 2,
               "tilt %d (face turned %d): mouth at %d,%d from the middle, drawn at %d,%d", i,
               p.orient, (int)dx, (int)dy, (int)ex, (int)ey);
        tilt_for(0, 0, 1000, 3000); /* flat again: stands up */
        run_for(1500);
    }
}

/* the teeth show as soon as and as long as the brush is held, also away from the mouth (user,
 * 2026-11-04); only at the mouth does it brush */
SIM_TEST(teeth_while_held)
{
    pet_state_t s = teeth_due_at_stage(2, PET_THEME_CLASSIC);
    set_pet(&s);
    ui_input_activity();
    run_for(1500);
    drag(WASH_BTN, (lv_point_t){410, 300}, 500, false); /* held up, right of Kuboli */
    run_for(300);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.teeth, "the brush is held but no teeth");
    EXPECT(p.teeth_dirt > 250, "away from the mouth the teeth got cleaner (%d)", p.teeth_dirt);
    move_to((lv_point_t){430, 260}, 300);
    move_to((lv_point_t){400, 320}, 300);
    ui_kuboli_debug_parts(&p);
    EXPECT(p.teeth && p.teeth_dirt > 250, "moving away from the mouth brushed (%d)", p.teeth_dirt);
    shot("05r-zaehne-buerste-gehalten");
    release();
    run_for(600);
    ui_kuboli_debug_parts(&p);
    EXPECT(!p.teeth, "teeth still shown after letting go");
    EXPECT(ui_pet_state()->teeth_due, "brushing away from the mouth cleaned the teeth");
}
