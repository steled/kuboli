/* A warning when the star is at risk (the user's idea, 2026-11-15, mockup W1): while Kuboli has
 * been sad in one go for 30, 60, 75, 85 and 90 min (the star is lost after 2 h), it calls with
 * its own clearer sound, the screen comes on for a few seconds and it waves as when greeting.
 * Never at night or asleep (it is not sad then), not during the parents' timer. */
#include <string.h>

#include "sim.h"

#define MIN 60LL

/* a minute later: the board ticks the paused UI in the background (power.c) */
static void minute(int64_t t)
{
    at(t);
    ui_background_tick();
    run_for(1100);
}

/* how often a line occurs in the trace */
static int count(const char *line)
{
    int n = 0;
    const size_t len = strlen(line);
    for (const char *p = trace_text(); (p = strstr(p, line)) != NULL; p += len) {
        n += (p == trace_text() || p[-1] == '\n') && (p[len] == '\n' || p[len] == '\0');
    }
    return n;
}

/* hungry and bored by day (08:00), the screen dark: sad from now on */
static int64_t sad_and_dark(void)
{
    at(SCENE_T0);
    pet_state_t s = pet_with(15, 2, 80, 2, 80, false);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    EXPECT(!sim_display_on(), "the screen is still on");
    trace_clear();
    return SCENE_T0;
}

static int s_calls[8]; /* the calls of each warning in the last run_minutes() */

/* minute by minute; returns the minutes at which it warned */
static int run_minutes(int64_t t0, int from, int to, int *at_min, int max)
{
    int n = 0;
    for (int m = from; m <= to; m++) {
        const int before = count("sound warn");
        minute(t0 + m * MIN);
        if (count("sound warn") > before && n < max) {
            at_min[n] = m;
            EXPECT(sim_display_on(), "minute %d: the warning did not light the screen", m);
            run_for(10 * 1000); /* a few seconds, then dark again */
            EXPECT(!sim_display_on(), "minute %d: the screen stayed on after the warning", m);
            s_calls[n++] = count("sound warn") - before;
        }
    }
    return n;
}

SIM_TEST(warn_when_the_star_is_at_risk)
{
    const int64_t t0 = sad_and_dark();
    int at_min[8] = {0};
    const int n = run_minutes(t0, 1, 125, at_min, 8);
    static const int k_want[5] = {30, 60, 75, 85, 90};
    EXPECT(n == 5, "%d warnings, want 5 (30, 60, 75, 85, 90 min):\n%s", n, trace_text());
    for (int i = 0; i < n && i < 5; i++) {
        EXPECT(at_min[i] >= k_want[i] && at_min[i] <= k_want[i] + 1,
               "warning %d at %d min, want %d", i + 1, at_min[i], k_want[i]);
    }
    EXPECT(ui_pet_state()->day_sad_long, "the star was not lost after 2 h (test setup)");
    /* more insistent towards the end, still Kuboli's call, not an alarm (user, 2026-11-15) */
    static const int k_calls[5] = {1, 1, 2, 2, 3};
    for (int i = 0; i < n && i < 5; i++) {
        EXPECT(s_calls[i] == k_calls[i], "warning %d: %d calls, want %d", i + 1, s_calls[i],
               k_calls[i]);
    }
}

/* the developer command WARN 1..5 shows a warning at once (board test) */
SIM_TEST(warn_on_request)
{
    sad_and_dark();
    ui_test_star_warning(5);
    run_for(4000);
    EXPECT(sim_display_on() && count("sound warn") == 3, "WARN 5: screen %d, %d calls",
           sim_display_on(), count("sound warn"));
}

/* cared for in between: the next sad spell counts from the start again */
SIM_TEST(warn_starts_again_after_care)
{
    const int64_t t0 = sad_and_dark();
    int at_min[8] = {0};
    EXPECT(run_minutes(t0, 1, 40, at_min, 8) == 1, "no warning at 30 min");
    pet_state_t happy = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&happy);
    minute(t0 + 42 * MIN);
    EXPECT(ui_pet_state()->sad_run_min == 0, "still counted as sad after care");
    pet_state_t sad = pet_with(15, 2, 80, 2, 80, false);
    set_pet(&sad);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    trace_clear();
    const int n = run_minutes(t0 + 43 * MIN, 1, 35, at_min, 8);
    EXPECT(n == 1 && at_min[0] >= 30 && at_min[0] <= 31,
           "no new warning 30 min into the new spell");
}

/* the parents' timer runs (tablet time): no warning meanwhile */
SIM_TEST(warn_not_during_the_timer)
{
    const int64_t t0 = sad_and_dark();
    ui_debug_start_timer(3 * 3600);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    trace_clear();
    int at_min[8] = {0};
    EXPECT(run_minutes(t0, 1, 35, at_min, 8) == 0, "warned while the parents' timer ran");
}

/* the child touches Kuboli after a warning: the normal screen time, not the short one */
SIM_TEST(warn_touched_keeps_the_screen)
{
    const int64_t t0 = sad_and_dark();
    for (int m = 1; m <= 31 && count("sound warn") == 0; m++) {
        minute(t0 + m * MIN);
    }
    EXPECT(count("sound warn") == 1 && sim_display_on(), "no warning at 30 min");
    ui_input_activity();
    run_for(12 * 1000);
    EXPECT(sim_display_on(), "the short warning time darkened a screen the child had touched");
}

/* the star is already lost today: a later sad spell has nothing left to save, no warnings (the
 * soft call stays) */
SIM_TEST(warn_not_after_the_star_is_lost)
{
    const int64_t t0 = sad_and_dark();
    int at_min[8] = {0};
    run_minutes(t0, 1, 125, at_min, 8);
    EXPECT(ui_pet_state()->day_sad_long, "the star was not lost (test setup)");
    pet_state_t happy = pet_with(15, 80, 80, 80, 80, false);
    happy.day_sad = happy.day_sad_long = 1;
    set_pet(&happy);
    minute(t0 + 127 * MIN);
    pet_state_t sad = pet_with(15, 2, 80, 2, 80, false);
    sad.day_sad = sad.day_sad_long = 1;
    set_pet(&sad);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    trace_clear();
    EXPECT(run_minutes(t0 + 128 * MIN, 1, 35, at_min, 8) == 0, "warned with the star already lost");
}

/* the night light ends in the morning and a warning is due in the same tick: the panel must not go
 * off and on in one go (a grey picture on the board; found by a random test, 2026-12-03). The
 * warning comes with the next tick. */
SIM_TEST(warn_when_the_night_light_ends)
{
    const int64_t night = SCENE_T0 + 14 * 3600; /* 22:00 */
    at(night);
    pet_state_t s = pet_with(15, 15, 80, 2, 80, true);
    set_pet(&s);
    run_for(UI_SCREEN_TIMEOUT_MS + 2000);
    ui_input_nightlight_key();
    run_for(1500);
    EXPECT(ui_nightlight_level() == 1, "the night light is not lit (test setup)");
    s = *ui_pet_state(); /* hungry, bored and awake since the morning */
    s.need[PET_NEED_SATIETY] = 1000;
    s.need[PET_NEED_FUN] = 1000;
    s.put_to_bed = 0;
    s.asleep = 0;
    s.last_utc = night + 10 * 3600;
    s.sad_run_min = 58;
    s.day_sad = 1;
    at(night + 10 * 3600); /* 08:00 */
    set_pet(&s);
    trace_clear();
    for (int i = 0; i < 4; i++) { /* the board ticks the still picture in the background */
        ui_background_tick();
        run_for(1000);
        at(sim_now() + 30);
    }
    EXPECT(ui_nightlight_level() == 0, "the night light did not end:\n%s", trace_text());
    EXPECT(count("sound warn") > 0, "no warning (test setup):\n%s", trace_text());
    EXPECT(sim_display_on(), "the warning did not light the screen");
}
