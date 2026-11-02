/* Simulates one week of Kuboli with a scripted child's day to judge the balancing (phase 5).
 * Usage: pet_sim [normal|forgotten|weekend_off|late_breakfast] [--csv]
 * Output: Markdown summary per day (default) or one CSV line per 15 minutes. Local time is
 * CEST (UTC+2); the week starts Monday 2026-10-19 00:00 local. */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "pet_core.h"

#define MIN 60LL
#define HOUR 3600LL
#define DAY 86400LL
#define UTC_OFFSET_MIN 120
#define WEEK_START_UTC (1792368000LL - UTC_OFFSET_MIN * MIN) /* 2026-10-19 00:00 local */
#define STEP (15 * MIN)
#define REACT_HUNGRY_PCT 40 /* child gives an extra meal below this satiety */

typedef enum { SC_NORMAL, SC_FORGOTTEN, SC_WEEKEND_OFF, SC_LATE_BREAKFAST } scenario_t;

typedef struct {
    int h, m;
    pet_action_t a;
} slot_t;

/* Weekday: kindergarten/school 07:45-13:00. The column "Stern" shows whether the day earned a
 * reward star and, if not, why (2026-10-29: "no star in the last days"). */
static const slot_t k_weekday[] = {
    {7, 10, PET_ACTION_FEED},  {7, 11, PET_ACTION_BRUSH},       {7, 12, PET_ACTION_CLEAN},
    {7, 15, PET_ACTION_PET},   {18, 40, PET_ACTION_BRUSH},      {19, 5, PET_ACTION_BRUSH},
    {13, 30, PET_ACTION_FEED}, {13, 35, PET_ACTION_PLAY},       {16, 0, PET_ACTION_PLAY},
    {16, 5, PET_ACTION_PET},   {18, 30, PET_ACTION_FEED},       {18, 35, PET_ACTION_CLEAN},
    {19, 0, PET_ACTION_PLAY},  {19, 15, PET_ACTION_GOOD_NIGHT},
};
/* Weekend: at home, more often. */
static const slot_t k_weekend[] = {
    {7, 30, PET_ACTION_FEED},        {7, 32, PET_ACTION_BRUSH},  {7, 35, PET_ACTION_PLAY},
    {8, 0, PET_ACTION_CLEAN},        {18, 40, PET_ACTION_BRUSH}, {19, 5, PET_ACTION_BRUSH},
    {10, 30, PET_ACTION_PLAY},       {10, 35, PET_ACTION_PET},   {12, 15, PET_ACTION_FEED},
    {14, 0, PET_ACTION_SHAKE},       {14, 5, PET_ACTION_PLAY},   {16, 30, PET_ACTION_FEED},
    {17, 0, PET_ACTION_PLAY},        {18, 30, PET_ACTION_FEED},  {18, 35, PET_ACTION_CLEAN},
    {19, 15, PET_ACTION_GOOD_NIGHT},
};

/* Weekend with a late breakfast at 09:00 (lunch hunger, user 2026-10-22). */
static const slot_t k_weekend_late[] = {
    {9, 0, PET_ACTION_FEED},         {9, 2, PET_ACTION_BRUSH},   {9, 5, PET_ACTION_PLAY},
    {9, 30, PET_ACTION_CLEAN},       {18, 40, PET_ACTION_BRUSH}, {19, 5, PET_ACTION_BRUSH},
    {10, 30, PET_ACTION_PLAY},       {10, 35, PET_ACTION_PET},   {12, 15, PET_ACTION_FEED},
    {14, 0, PET_ACTION_SHAKE},       {14, 5, PET_ACTION_PLAY},   {16, 30, PET_ACTION_FEED},
    {17, 0, PET_ACTION_PLAY},        {18, 30, PET_ACTION_FEED},  {18, 35, PET_ACTION_CLEAN},
    {19, 15, PET_ACTION_GOOD_NIGHT},
};

static const char *const k_day_name[7] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
static const char *const k_mood_de[PET_MOOD_COUNT] = {"froehlich", "zufrieden",   "hungrig",
                                                      "muede",     "gelangweilt", "schmutzig",
                                                      "traurig",   "schlaeft",    "verwirrt"};
static const char *const k_stage_de[PET_STAGE_COUNT] = {"Baby", "Kind", "Gross"};

static int device_on(scenario_t sc, int64_t t)
{
    if (sc != SC_WEEKEND_OFF) {
        return 1;
    }
    /* off from Friday 19:00 until Monday 07:00 of the following week */
    int64_t off_from = WEEK_START_UTC + 4 * DAY + 19 * HOUR;
    int64_t off_until = WEEK_START_UTC + 7 * DAY + 7 * HOUR;
    return t < off_from || t >= off_until;
}

static int child_active(scenario_t sc, int day)
{
    return !(sc == SC_FORGOTTEN && day == 2); /* Wednesday forgotten */
}

typedef struct {
    long mood_minutes[PET_MOOD_COUNT];
    int min_need[PET_NEED_COUNT];
    int declined;
    int extra_meals;
    int apples;
    int brushed;
    int star;     /* a reward star earned at the start of this day's night rest */
    char why[96]; /* why not, from the star diary: sad (since when, which needs), ... */
} day_stats_t;

static void diary_why(const pet_diary_day_t *e, day_stats_t *d)
{
    static const char *const k_need_de[PET_NEED_COUNT] = {"Saettigung", "Energie", "Spass",
                                                          "Sauberkeit"};
    char *w = d->why;
    w[0] = 0;
    d->star = (e->flags & PET_DIARY_STAR) != 0;
    if (e->flags & PET_DIARY_FULL) {
        strcat(w, "schon 7 Sterne offen ");
    }
    if (e->flags & PET_DIARY_SAD) {
        sprintf(w + strlen(w), "%s %02u:%02u (", d->star ? "getroestet, traurig ab" : "traurig ab",
                e->sad_min / 60u, e->sad_min % 60u);
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            if ((e->sad_needs >> n) & 1u) {
                strcat(w, k_need_de[n]);
                strcat(w, (e->sad_needs >> (4 + n)) & 1u ? "<10% " : "<30% ");
            }
        }
        w[strlen(w) - 1] = ')';
        strcat(w, " ");
    }
    if (e->flags & PET_DIARY_UNCARED) {
        strcat(w, "nicht versorgt ");
    }
    for (int n = 0; n < PET_NEED_COUNT; n++) {
        if ((e->low_needs >> n) & 1u) {
            strcat(w, k_need_de[n]);
            strcat(w, "<30% ");
        }
    }
}

int main(int argc, char **argv)
{
    scenario_t sc = SC_NORMAL;
    int csv = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "forgotten")) {
            sc = SC_FORGOTTEN;
        } else if (!strcmp(argv[i], "weekend_off")) {
            sc = SC_WEEKEND_OFF;
        } else if (!strcmp(argv[i], "late_breakfast")) {
            sc = SC_LATE_BREAKFAST;
        } else if (!strcmp(argv[i], "--csv")) {
            csv = 1;
        } else if (strcmp(argv[i], "normal")) {
            fprintf(stderr, "usage: %s [normal|forgotten|weekend_off|late_breakfast] [--csv]\n",
                    argv[0]);
            return 2;
        }
    }

    pet_config_t cfg = pet_default_config();
    cfg.utc_offset_min = UTC_OFFSET_MIN;
    pet_state_t s;
    /* born on Sunday evening before the simulated week */
    pet_init(&s, &cfg, WEEK_START_UTC - 5 * HOUR);
    pet_action(&s, &cfg, PET_ACTION_HATCH,
               WEEK_START_UTC - 5 * HOUR); /* the week starts after unwrapping */
    pet_advance(&s, &cfg, WEEK_START_UTC);

    day_stats_t days[8];
    memset(days, 0, sizeof(days));
    for (int d = 0; d < 8; d++) {
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            days[d].min_need[n] = 100;
        }
    }
    if (csv) {
        printf("tag,uhrzeit,saettigung,energie,spass,sauberkeit,stimmung,phase,an\n");
    }

    const int total_days = sc == SC_WEEKEND_OFF ? 8 : 7; /* show the Monday after switching on */
    for (int64_t t = WEEK_START_UTC; t < WEEK_START_UTC + total_days * DAY; t += MIN) {
        int day = (int)((t - WEEK_START_UTC) / DAY);
        int64_t local = t + UTC_OFFSET_MIN * MIN;
        int minute_of_day = (int)(((local % DAY) + DAY) % DAY / MIN);
        int on = device_on(sc, t);
        if (on) {
            const pet_diary_day_t before = s.diary[0];
            pet_advance(&s, &cfg, t);
            if (s.diary[0].flags && (s.diary[0].day != before.day || !before.flags)) {
                diary_why(&s.diary[0], &days[day]); /* the day ended: the firmware's verdict */
            }
            if (child_active(sc, day) && minute_of_day == 7 * 60 + 15 && s.star_pending) {
                pet_claim_star(&s); /* the child taps the waiting star in the morning */
            }
            if (child_active(sc, day)) {
                const bool late = sc == SC_LATE_BREAKFAST;
                const slot_t *plan =
                    (day % 7) >= 5 ? (late ? k_weekend_late : k_weekend) : k_weekday;
                size_t count = (day % 7) >= 5
                                   ? (late ? sizeof(k_weekend_late) / sizeof(k_weekend_late[0])
                                           : sizeof(k_weekend) / sizeof(k_weekend[0]))
                                   : sizeof(k_weekday) / sizeof(k_weekday[0]);
                for (size_t i = 0; i < count; i++) {
                    if (plan[i].h * 60 + plan[i].m == minute_of_day &&
                        pet_grow(&s, &cfg, t) == PET_RESULT_OK) {
                        /* growing is due on a birthday: the child taps the cake at its first
                         * visit of the day (user, 2026-10-21) */
                        printf("Tag %d: Kuboli wird %s (Torte angetippt)\n", day + 1,
                               k_stage_de[pet_stage(&s)]);
                    }
                    if (plan[i].h * 60 + plan[i].m == minute_of_day) {
                        if (plan[i].a == PET_ACTION_BRUSH) {
                            /* the child brushes when the toothbrush shows (teeth due) */
                            if (pet_teeth_due(&s) &&
                                pet_action(&s, &cfg, PET_ACTION_BRUSH, t) == PET_RESULT_OK) {
                                days[day].brushed++;
                            }
                        } else if (plan[i].a == PET_ACTION_FEED) {
                            /* a meal: the child offers apples until Kuboli shakes its head */
                            int apples = 0;
                            while (pet_action(&s, &cfg, PET_ACTION_FEED, t) == PET_RESULT_OK) {
                                apples++;
                            }
                            days[day].apples += apples;
                            if (apples == 0) {
                                days[day].declined++;
                            }
                        } else if (pet_action(&s, &cfg, plan[i].a, t) != PET_RESULT_OK) {
                            days[day].declined++;
                        }
                        /* the child reacts: a hungry Kuboli gets an extra meal */
                        if (plan[i].a != PET_ACTION_FEED &&
                            pet_need_percent(&s, PET_NEED_SATIETY) < REACT_HUNGRY_PCT) {
                            int apples = 0;
                            while (pet_action(&s, &cfg, PET_ACTION_FEED, t) == PET_RESULT_OK) {
                                apples++;
                            }
                            days[day].apples += apples;
                            days[day].extra_meals += apples > 0;
                        }
                    }
                }
            }
            pet_mood_t mood = pet_mood(&s, t);
            days[day].mood_minutes[mood]++;
            for (int n = 0; n < PET_NEED_COUNT; n++) {
                int p = pet_need_percent(&s, (pet_need_t)n);
                if (p < days[day].min_need[n]) {
                    days[day].min_need[n] = p;
                }
            }
        }
        if (csv && (t - WEEK_START_UTC) % STEP == 0) {
            printf("%s,%02d:%02d,%u,%u,%u,%u,%s,%s,%d\n", k_day_name[day % 7], minute_of_day / 60,
                   minute_of_day % 60, pet_need_percent(&s, PET_NEED_SATIETY),
                   pet_need_percent(&s, PET_NEED_ENERGY), pet_need_percent(&s, PET_NEED_FUN),
                   pet_need_percent(&s, PET_NEED_HYGIENE), k_mood_de[pet_mood(&s, t)],
                   k_stage_de[pet_stage(&s)], on);
        }
    }
    if (csv) {
        return 0;
    }

    static const char *const k_sc_name[] = {"normale Woche", "Mittwoch vergessen",
                                            "Geraet Fr 19:00 bis Mo 07:00 aus",
                                            "spaetes Fruehstueck am Wochenende (09:00)"};
    printf("## Szenario: %s\n\n", k_sc_name[sc]);
    printf("Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in "
           "%%.\n\n");
    printf("| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | "
           "schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | "
           "Extra-Mahlzeit | Aepfel | Zaehne | Stern |\n");
    printf("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
    for (int d = 0; d < total_days; d++) {
        long on_minutes = 0;
        for (int m = 0; m < PET_MOOD_COUNT; m++) {
            on_minutes += days[d].mood_minutes[m];
        }
        if (on_minutes == 0) {
            printf("| %s | aus | | | | | | | | | | | | | | | | |\n", k_day_name[d % 7]);
            continue;
        }
        printf("| %s |", d < 7 ? k_day_name[d] : "Mo+1");
        for (int m = 0; m <= PET_MOOD_SLEEPING; m++) {
            printf(" %.1f |", days[d].mood_minutes[m] / 60.0);
        }
        for (int n = 0; n < PET_NEED_COUNT; n++) {
            printf(" %d |", days[d].min_need[n]);
        }
        printf(" %d | %d | %d | %d | %s%s |\n", days[d].declined, days[d].extra_meals,
               days[d].apples, days[d].brushed, days[d].star ? "ja" : "nein: ",
               days[d].star     ? ""
               : days[d].why[0] ? days[d].why
                                : "aus zur Nachtruhe");
    }
    printf("\nEnde: Phase %s, Alter %.1f Tage, Stimmung %s.\n", k_stage_de[pet_stage(&s)],
           s.age_s / (double)DAY, k_mood_de[pet_mood(&s, WEEK_START_UTC + total_days * DAY)]);
    return 0;
}
