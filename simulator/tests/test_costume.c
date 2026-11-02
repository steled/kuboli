/* Costumes for special days (user, 2026-10-31): Halloween, Nikolaus, Christmas, New Year's Eve,
 * Easter. */
#include <stdio.h>

#include "sim.h"
#include "timeutil.h"
#include "ui_kuboli.h"

/* local time in Germany at the end of October (CET, UTC+1) */
static int64_t local_cet(int year, int month, int day, int hour)
{
    const timeutil_civil_t c = {
        .year = year, .month = (uint8_t)month, .day = (uint8_t)day, .hour = (uint8_t)hour};
    return timeutil_to_utc(&c) - 3600;
}

/* a pet of this stage, hatched relative to the simulated clock (so it is not due to grow) */
static pet_state_t pet_at_stage(int stage)
{
    static const int k_age[3] = {1, 10, 40};
    pet_state_t s = pet_with(k_age[stage], 80, 80, 80, 80, false);
    s.grown = (uint8_t)(stage + 1);
    s.hatch_utc = sim_now() - (int64_t)k_age[stage] * 86400 - 3 * 3600;
    s.age_s = sim_now() - s.hatch_utc;
    s.last_utc = sim_now();
    return s;
}

static bool overlap(const lv_area_t *a, const lv_area_t *b)
{
    return a->x1 <= b->x2 && b->x1 <= a->x2 && a->y1 <= b->y2 && b->y1 <= a->y2;
}

static int shown2(lv_obj_t *const *o)
{
    return (o[0] != NULL) + (o[1] != NULL);
}

SIM_TEST(halloween)
{
    static const char *const k_name[3] = {"baby", "kind", "gross"};
    for (int stage = 0; stage < 3; stage++) {
        at(local_cet(2026, 10, 31, 10));
        pet_state_t s = pet_at_stage(stage);
        set_pet(&s);
        tilt_for(0, 1000, 0, 1500);
        run_for(500);
        char name[48];
        snprintf(name, sizeof(name), "70-halloween-%s", k_name[stage]);
        shot(name);
        check_kuboli(name, 0);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_HALLOWEEN && shown2(p.buddy) == 2 && !p.hat,
               "%s: not the hat and two bats on Halloween", k_name[stage]);
        if (!p.costume_hat || !p.body) {
            continue;
        }
        lv_area_t b, h;
        lv_obj_get_coords(p.body, &b);
        lv_obj_get_coords(p.costume_hat, &h);
        const int32_t sz = lv_area_get_width(&b);
        /* on the head and in the middle: not out over the right edge (user, on the mockup) */
        EXPECT(h.y2 <= b.y1 + sz / 5 && h.y2 >= b.y1 - sz / 10, "%s: the hat is not on the head",
               k_name[stage]);
        EXPECT(h.x1 >= b.x1 && h.x2 <= b.x2 + sz / 10, "%s: the hat sticks out over the edge",
               k_name[stage]);
        for (int i = 0; i < 2; i++) {
            lv_area_t a;
            lv_obj_get_coords(p.buddy[i], &a);
            EXPECT(!overlap(&a, &b), "%s: bat %d covers Kuboli", k_name[stage], i);
            EXPECT(a.x1 >= 0 && a.x2 < 480 && a.y1 >= 0 && a.y2 < 480, "%s: bat %d off the screen",
                   k_name[stage], i);
        }
    }

    /* fallen onto its right side: the hat turns with it */
    tilt_for(-1000, 0, 0, 3000);
    run_for(1500);
    shot("70a-halloween-umgefallen");
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 3 && p.costume_hat, "fallen over: no hat");
    tilt_for(0, 1000, 0, 3000);

    /* every year (the cape of 2026 is gone again, user 2026-11-01) */
    at(local_cet(2027, 10, 31, 10));
    pet_state_t s = pet_at_stage(2);
    set_pet(&s);
    run_for(1500);
    ui_kuboli_debug_parts(&p);
    EXPECT(p.costume_hat && shown2(p.buddy) == 2, "2027: not the hat and the bats");
    shot("70b-halloween-2027");

    /* the day after: no costume */
    at(local_cet(2026, 11, 1, 10));
    run_for(1500);
    ui_kuboli_debug_parts(&p);
    EXPECT(!p.costume_hat && shown2(p.buddy) == 0, "costume on 1 November");
}

/* a birthday on Halloween: the party hat wins */
SIM_TEST(halloween_birthday)
{
    at(local_cet(2026, 10, 31, 10));
    pet_state_t s = pet_at_stage(0);
    s.hatch_utc = local_cet(2026, 10, 24, 9); /* one week old today */
    s.age_s = sim_now() - s.hatch_utc;
    set_pet(&s);
    ui_debug_reset_birthday();
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.hat && !p.costume_hat && shown2(p.buddy) == 0, "on its birthday not the party hat");
}

/* Nikolaus (user, 2026-11-01, mockup A): on 6 December a red Santa hat with a white fur rim and
 * pompom, two snowflakes beside Kuboli; on the baby the hat sits over the curl as at Halloween */
SIM_TEST(nikolaus)
{
    static const char *const k_name[3] = {"baby", "kind", "gross"};
    for (int stage = 0; stage < 3; stage++) {
        at(local_cet(2026, 12, 6, 10));
        pet_state_t s = pet_at_stage(stage);
        set_pet(&s);
        tilt_for(0, 1000, 0, 1500);
        run_for(500);
        char name[48];
        snprintf(name, sizeof(name), "71-nikolaus-%s", k_name[stage]);
        shot(name);
        check_kuboli(name, 0); /* also: no curl under the hat */
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_NIKOLAUS && shown2(p.buddy) == 2 && !p.hat,
               "%s: not the Santa hat and two snowflakes on Nikolaus", k_name[stage]);
        if (!p.costume_hat || !p.body) {
            continue;
        }
        lv_area_t b, h;
        lv_obj_get_coords(p.body, &b);
        lv_obj_get_coords(p.costume_hat, &h);
        const int32_t sz = lv_area_get_width(&b);
        EXPECT(h.y2 <= b.y1 + sz / 5 && h.y2 >= b.y1 - sz / 10, "%s: the hat is not on the head",
               k_name[stage]);
        EXPECT(h.x1 >= b.x1 && h.x2 <= b.x2 + sz / 10, "%s: the hat sticks out over the edge",
               k_name[stage]);
        for (int i = 0; i < 2; i++) {
            lv_area_t a;
            lv_obj_get_coords(p.buddy[i], &a);
            EXPECT(!overlap(&a, &b), "%s: snowflake %d covers Kuboli", k_name[stage], i);
            EXPECT(a.x1 >= 0 && a.x2 < 480 && a.y1 >= 0 && a.y2 < 480,
                   "%s: snowflake %d off the screen", k_name[stage], i);
        }
    }

    /* fallen onto its left side: the hat turns with it */
    tilt_for(1000, 0, 0, 3000);
    run_for(1500);
    shot("71a-nikolaus-umgefallen");
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 1 && p.costume == UI_COSTUME_NIKOLAUS, "fallen over: no Santa hat");
    tilt_for(0, 1000, 0, 3000);

    /* every year, only on the 6th */
    static const int k_day[3][3] = {{2027, 12, 6}, {2026, 12, 5}, {2026, 12, 7}};
    for (int i = 0; i < 3; i++) {
        at(local_cet(k_day[i][0], k_day[i][1], k_day[i][2], 10));
        pet_state_t s = pet_at_stage(2);
        set_pet(&s);
        run_for(1500);
        ui_kuboli_debug_parts(&p);
        const bool want = k_day[i][2] == 6;
        EXPECT((p.costume == UI_COSTUME_NIKOLAUS) == want && (shown2(p.buddy) == 2) == want,
               "%d-%02d-%02d: Santa hat %s", k_day[i][0], k_day[i][1], k_day[i][2],
               want ? "missing" : "shown");
    }
}

/* a birthday on Nikolaus: the party hat wins */
SIM_TEST(nikolaus_birthday)
{
    at(local_cet(2026, 12, 6, 10));
    pet_state_t s = pet_at_stage(0);
    s.hatch_utc = local_cet(2026, 11, 29, 9); /* one week old today */
    s.age_s = sim_now() - s.hatch_utc;
    set_pet(&s);
    ui_debug_reset_birthday();
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.hat && !p.costume_hat && shown2(p.buddy) == 0, "on its birthday not the party hat");
}

/* every look wears every costume, also ones added later (user, 2026-11-01: "für alle, auch
 * zukünftige, Kostüme"): hat on the head, the parts in place (check_kuboli), the two beside it
 * on the screen and clear of Kuboli */
SIM_TEST(costume_all_themes)
{
    static const char *const k_theme[PET_THEME_COUNT] = {
        "klassisch", "hamster", "kaetzchen", "huendchen", "blau", "gruen", "lila"};
    for (int c = UI_COSTUME_NONE + 1; c < UI_COSTUME_COUNT; c++) {
        uint8_t month = 0, first = 0, days = 0;
        EXPECT(ui_costume_days((ui_costume_t)c, 2026, &month, &first, &days),
               "costume %d has no day", c);
        const timeutil_civil_t from = {.year = 2026, .month = month, .day = first};
        for (int n = 0; n < days; n++) {
            const timeutil_civil_t t = timeutil_from_utc(timeutil_to_utc(&from) + n * 86400);
            for (int th = 0; th < PET_THEME_COUNT; th++) {
                for (int stage = 0; stage < 3; stage++) {
                    at(local_cet(t.year, t.month, t.day, 10));
                    pet_state_t s = pet_at_stage(stage);
                    s.themes = 0x7E;
                    s.theme = (uint8_t)th;
                    set_pet(&s);
                    ui_input_activity(); /* many looks in a row: the screen stays on */
                    tilt_for(0, 1000, 0, 1500);
                    run_for(500);
                    char name[64];
                    snprintf(name, sizeof(name), "72-%02d%02d-%s-%d", t.month, t.day, k_theme[th],
                             stage);
                    if (stage == 2 || th == PET_THEME_HAMSTER) { /* a few to look at */
                        shot(name);
                    }
                    check_kuboli(name, 0);
                    ui_kuboli_parts_t p;
                    ui_kuboli_debug_parts(&p);
                    EXPECT((int)p.costume == c && shown2(p.buddy) == 2, "%s: costume missing",
                           name);
                    if (!p.costume_hat || !p.body) {
                        continue;
                    }
                    lv_area_t b;
                    lv_obj_get_coords(p.body, &b);
                    for (int i = 0; i < 2; i++) {
                        lv_area_t a;
                        lv_obj_get_coords(p.buddy[i], &a);
                        EXPECT(!overlap(&a, &b), "%s: %d covers Kuboli", name, i);
                    }
                    /* the kitten's ears stick through the Santa hat (user, 2026-11-01: under the
                     * wide hat one ear was hidden, the other's tip peeked out) */
                    if (th == PET_THEME_KITTEN && p.ear[0] && p.ear[1]) {
                        const bool front = c == UI_COSTUME_NIKOLAUS;
                        for (int i = 0; i < 2; i++) {
                            EXPECT((lv_obj_get_index(p.ear[i]) > lv_obj_get_index(p.costume_hat)) ==
                                       front,
                                   "%s: ear %d %s the hat", name, i,
                                   front ? "behind" : "in front of");
                        }
                    }
                    /* at Christmas every look has Rudolph's red nose, between eyes and mouth */
                    if (c == UI_COSTUME_CHRISTMAS) {
                        EXPECT(p.nose && lv_color_to_u32(lv_obj_get_style_bg_color(p.nose, 0)) ==
                                             lv_color_to_u32(lv_color_hex(0xE0373A)),
                               "%s: no red nose", name);
                    }
                }
            }
        }
    }
    /* the day after Nikolaus: the kitten's ears behind the body again */
    at(local_cet(2026, 12, 6, 10));
    pet_state_t s = pet_at_stage(2);
    s.themes = 0x7E;
    s.theme = PET_THEME_KITTEN;
    set_pet(&s);
    run_for(1500);
    at(local_cet(2026, 12, 7, 10));
    run_for(1500);
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.ear[0] && p.body && lv_obj_get_index(p.ear[0]) < lv_obj_get_index(p.body),
           "the kitten's ears stay in front after Nikolaus");
}

/* Christmas (user, 2026-11-01, mockup A with a round nose): from 24 to 26 December reindeer
 * antlers, Rudolph's round red nose and two presents beside Kuboli; on the baby the antlers
 * stand where the curl was */
SIM_TEST(christmas)
{
    static const char *const k_name[3] = {"baby", "kind", "gross"};
    for (int stage = 0; stage < 3; stage++) {
        at(local_cet(2026, 12, 24, 10));
        pet_state_t s = pet_at_stage(stage);
        set_pet(&s);
        tilt_for(0, 1000, 0, 1500);
        run_for(500);
        char name[48];
        snprintf(name, sizeof(name), "73-weihnachten-%s", k_name[stage]);
        shot(name);
        check_kuboli(name, 0); /* also: no curl under the antlers */
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_CHRISTMAS && shown2(p.buddy) == 2 && p.nose && !p.hat,
               "%s: not antlers, nose and presents at Christmas", k_name[stage]);
        if (!p.costume_hat || !p.body || !p.nose || !p.mouth) {
            continue;
        }
        lv_area_t b, h, n, e, m;
        lv_obj_get_coords(p.body, &b);
        lv_obj_get_coords(p.costume_hat, &h);
        lv_obj_get_coords(p.nose, &n);
        lv_obj_get_coords(p.eye[0], &e);
        lv_obj_get_coords(p.mouth, &m);
        const int32_t sz = lv_area_get_width(&b);
        EXPECT(h.y2 <= b.y1 + sz / 5 && h.y2 >= b.y1 - sz / 10,
               "%s: the antlers are not on the head", k_name[stage]);
        EXPECT(lv_area_get_width(&n) == lv_area_get_height(&n), "%s: the nose is not round",
               k_name[stage]);
        EXPECT(n.y1 >= e.y1 && n.y2 <= m.y2 && n.x1 > b.x1 + sz / 3 && n.x2 < b.x2 - sz / 3,
               "%s: the nose is not between the eyes and the mouth", k_name[stage]);
        for (int i = 0; i < 2; i++) {
            lv_area_t a;
            lv_obj_get_coords(p.buddy[i], &a);
            EXPECT(!overlap(&a, &b), "%s: present %d covers Kuboli", k_name[stage], i);
        }
    }
    /* fallen onto its head: antlers and nose turn with the face */
    tilt_for(0, -1000, 0, 3000);
    run_for(1500);
    shot("73a-weihnachten-kopf");
    ui_kuboli_parts_t p;
    ui_kuboli_debug_parts(&p);
    EXPECT(p.orient == 2 && p.costume == UI_COSTUME_CHRISTMAS, "on its head: no antlers");
    tilt_for(0, 1000, 0, 3000);

    /* all three days, every year, and not around them */
    static const int k_day[] = {23, 24, 25, 26, 27};
    for (size_t i = 0; i < sizeof(k_day) / sizeof(k_day[0]); i++) {
        at(local_cet(2027, 12, k_day[i], 10));
        pet_state_t s = pet_at_stage(2);
        set_pet(&s);
        run_for(1500);
        ui_kuboli_debug_parts(&p);
        const bool want = k_day[i] >= 24 && k_day[i] <= 26;
        EXPECT((p.costume == UI_COSTUME_CHRISTMAS) == want && (p.nose != NULL) == want,
               "2027-12-%02d: Christmas %s", k_day[i], want ? "missing" : "shown");
    }
}

/* New Year's Eve (user, 2026-11-02, mockup D in black): on 31 December a black party hat with
 * golden stripes, stars and tinsel, two fireworks beside Kuboli; different from the birthday's
 * pink party hat; on the baby it stands where the curl was */
SIM_TEST(new_year)
{
    static const char *const k_name[3] = {"baby", "kind", "gross"};
    for (int stage = 0; stage < 3; stage++) {
        at(local_cet(2026, 12, 31, 10));
        pet_state_t s = pet_at_stage(stage);
        set_pet(&s);
        tilt_for(0, 1000, 0, 1500);
        run_for(500);
        char name[48];
        snprintf(name, sizeof(name), "74-silvester-%s", k_name[stage]);
        shot(name);
        check_kuboli(name, 0); /* also: no curl under the hat */
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_NEW_YEAR && shown2(p.buddy) == 2 && !p.hat,
               "%s: not the New Year's hat and two fireworks", k_name[stage]);
        if (!p.costume_hat || !p.body) {
            continue;
        }
        lv_area_t b, h;
        lv_obj_get_coords(p.body, &b);
        lv_obj_get_coords(p.costume_hat, &h);
        const int32_t sz = lv_area_get_width(&b);
        EXPECT(h.y2 <= b.y1 + sz / 5 && h.y2 >= b.y1 - sz / 10 && h.x1 >= b.x1 && h.x2 <= b.x2,
               "%s: the hat is not on the head", k_name[stage]);
    }
    /* only on the 31st: not the day before, not on New Year's Day */
    static const int k_day[3][3] = {{2026, 12, 30}, {2027, 1, 1}, {2027, 12, 31}};
    for (int i = 0; i < 3; i++) {
        at(local_cet(k_day[i][0], k_day[i][1], k_day[i][2], 10));
        pet_state_t s = pet_at_stage(2);
        set_pet(&s);
        run_for(1500);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        const bool want = k_day[i][2] == 31;
        EXPECT((p.costume == UI_COSTUME_NEW_YEAR) == want, "%d-%02d-%02d: New Year's hat %s",
               k_day[i][0], k_day[i][1], k_day[i][2], want ? "missing" : "shown");
    }
}

/* Easter (user, 2026-11-02, mockup A): on Easter Sunday and Monday white bunny ears on a narrow
 * pink headband, two painted eggs beside Kuboli; the animal looks keep their own ears, on the
 * baby the bunny ears stand where the curl was */
SIM_TEST(easter)
{
    static const char *const k_name[3] = {"baby", "kind", "gross"};
    for (int stage = 0; stage < 3; stage++) {
        at(local_cet(2026, 4, 5, 10));
        pet_state_t s = pet_at_stage(stage);
        set_pet(&s);
        tilt_for(0, 1000, 0, 1500);
        run_for(500);
        char name[48];
        snprintf(name, sizeof(name), "75-ostern-%s", k_name[stage]);
        shot(name);
        check_kuboli(name, 0); /* also: no curl under the ears */
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_EASTER && shown2(p.buddy) == 2 && !p.hat,
               "%s: not the bunny ears and two eggs at Easter", k_name[stage]);
        if (!p.costume_hat || !p.body) {
            continue;
        }
        lv_area_t b, h;
        lv_obj_get_coords(p.body, &b);
        lv_obj_get_coords(p.costume_hat, &h);
        const int32_t sz = lv_area_get_width(&b);
        EXPECT(h.y2 <= b.y1 + sz / 5 && h.y2 >= b.y1 - sz / 10 && h.x1 >= b.x1 && h.x2 <= b.x2,
               "%s: the ears are not on the head", k_name[stage]);
    }
    /* kitten, puppy and hamster keep their own ears beside the bunny ears (user: "zusätzlich") */
    static const int k_eared[3] = {PET_THEME_KITTEN, PET_THEME_PUPPY, PET_THEME_HAMSTER};
    for (int i = 0; i < 3; i++) {
        pet_state_t s = pet_at_stage(2);
        s.themes = 0x7E;
        s.theme = (uint8_t)k_eared[i];
        set_pet(&s);
        run_for(500);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        EXPECT(p.costume == UI_COSTUME_EASTER && p.ear[0] && p.ear[1], "theme %d: its ears gone",
               k_eared[i]);
    }
    /* Sunday and Monday, moving with Easter: in 2024 into April, in 2027 in March */
    static const int k_day[][4] = {{2026, 4, 4, 0},  {2026, 4, 6, 1},  {2026, 4, 7, 0},
                                   {2024, 3, 31, 1}, {2024, 4, 1, 1},  {2024, 4, 2, 0},
                                   {2027, 3, 28, 1}, {2027, 3, 29, 1}, {2027, 4, 5, 0}};
    for (size_t i = 0; i < sizeof(k_day) / sizeof(k_day[0]); i++) {
        at(local_cet(k_day[i][0], k_day[i][1], k_day[i][2], 10));
        pet_state_t s = pet_at_stage(2);
        set_pet(&s);
        run_for(1500);
        ui_kuboli_parts_t p;
        ui_kuboli_debug_parts(&p);
        const bool want = k_day[i][3];
        EXPECT((p.costume == UI_COSTUME_EASTER) == want, "%d-%02d-%02d: bunny ears %s", k_day[i][0],
               k_day[i][1], k_day[i][2], want ? "missing" : "shown");
    }
}
