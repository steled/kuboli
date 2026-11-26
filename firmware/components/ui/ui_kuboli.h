#ifndef UI_KUBOLI_H
#define UI_KUBOLI_H

#include "lvgl.h"
#include "pet_core.h"

/* The character, built from LVGL objects like branding/kuboli-symbol.svg (ADR 0016). */

typedef enum {
    UI_REACT_EAT = 0,
    UI_REACT_PLAY,
    UI_REACT_WASH,
    UI_REACT_PET,
    UI_REACT_NO, /* shakes its "head" */
    UI_REACT_WAKE,
    UI_REACT_STROKE,      /* swiped over: content, hearts rise */
    UI_REACT_TICKLE,      /* tapped quickly: giggles and wriggles */
    UI_REACT_LOOK,        /* idle: looks left, then right */
    UI_REACT_HOP,         /* idle: two little hops */
    UI_REACT_YAWN,        /* idle: yawns (evening, low energy) */
    UI_REACT_WIGGLE,      /* idle: wiggles a little */
    UI_REACT_GREET,       /* picked up / screen on after calling: hops and beams */
    UI_REACT_GREET_NEEDY, /* greeting while a need is low: slow wave, "oh", bubble bounces */
    UI_REACT_GREET_SAD,   /* greeting while sad: one tired, low wave */
    UI_REACT_BRUSHED,     /* teeth brushed: a beaming grin, the clean teeth sparkle */
} ui_react_t;

/* Returns the touch area (stroking, tickling); the figure positions itself (centred). */
lv_obj_t *ui_kuboli_create(lv_obj_t *parent);
/* Screen coordinates of the body and of the middle of the mouth (care by dragging). */
void ui_kuboli_body_area(lv_area_t *out);
lv_point_t ui_kuboli_mouth(void);
/* Applies face, size and thought bubble; cheap if nothing changed. */
void ui_kuboli_update(pet_mood_t mood, pet_stage_t stage, pet_need_t lowest_need);
void ui_kuboli_react(ui_react_t r);
/* The timer ran out (user, 2026-11-06, mockup A3): Kuboli turns into a laughing alarm clock
 * in its look's darker colour (bells, hammer, feet, waves, notes) and hops until switched off;
 * reactions wait meanwhile. */
void ui_kuboli_set_ringing(bool on);
/* one ring: it hops and the hammer swings for a moment, then it rests until the next one */
void ui_kuboli_ring_burst(void);
/* A new look was put on (user, 2026-11-06): Kuboli, still in the old one (`from`), turns like a
 * coin, faster and faster, wears the new one from the fastest moment with a burst of stars, slows
 * down and shows it off. Without a change only the greeting. */
void ui_kuboli_transform(pet_theme_t from);
bool ui_kuboli_transforming(void);
bool ui_kuboli_ringing(void);
/* The variant of the next greeting (0 right wave, 1 left wave, 2 cheer, 3 jump with hearts,
 * 4 somersault); -1 = random again. Used by simulator scenes and for the hatching wave. */
void ui_kuboli_debug_next_greeting(int g);
/* true while a reaction plays (idle actions wait for it) */
bool ui_kuboli_busy(void);
/* true while a reaction, the unwrapping or falling over is still playing: the screen waits
 * for it before going dark (LVGL pauses while dark, the animation would freeze half-way) */
bool ui_kuboli_animating(void);
/* true while it is held upside down (its own surprised face) */
bool ui_kuboli_upside(void);
/* fallen over: the face turned by this many quarter turns clockwise (0 upright) */
uint8_t ui_kuboli_orient(void);
/* Where Kuboli looks: x -1000 (left) .. 1000 (right), y -1000 (up) .. 1000 (down), and how far
 * it slides (px) towards the low side. */
void ui_kuboli_set_gaze(int16_t gaze, int16_t gaze_y, int16_t slide_x, int16_t slide_y);
/* Upside-down pose (wide eyes, "oh" mouth, wriggling) while the device is held upside down. */
void ui_kuboli_set_upside(bool upside);
/* Something is dragged over Kuboli (backlog #8, #9): food (mouth wide open) or the soap
 * (eyes closed, enjoying it). */
typedef enum {
    UI_ANTICIPATE_NONE = 0,
    UI_ANTICIPATE_FOOD,
    UI_ANTICIPATE_SOAP,
    UI_ANTICIPATE_BRUSH, /* toothbrush at the mouth: a wide grin with the teeth */
} ui_anticipate_t;
void ui_kuboli_set_anticipate(ui_anticipate_t a);
/* Dirt spots on the body, 0 (clean) .. 255 (very dirty). */
void ui_kuboli_set_dirt(uint8_t level);
/* Dirt on the teeth shown while brushing, 0 (clean) .. 255 (not brushed yet). */
void ui_kuboli_set_teeth_dirt(uint8_t level);
/* Teeth want brushing: the thought bubble shows the toothbrush unless a need is low. */
void ui_kuboli_set_teeth(bool due);
/* Fallen onto a side (user, 2026-10-19): the face turns by quarter turns clockwise (0 upright,
 * 1 lying on its left side, 2 on its head, 3 on its right side) with a little plop. */
void ui_kuboli_set_orient(uint8_t quarter_turns);
/* Costumes for special days (user, 2026-10-31), shown unless it is the birthday: Halloween is a
 * witch hat with two bats, Nikolaus (6 December) a bishop's mitre with two filled boots,
 * Christmas (24-26 December) a red Santa hat and two presents, New Year's Eve (31 December) a
 * black party hat with gold and two fireworks, Easter (Sunday and Monday) bunny ears on a pink
 * headband and two painted eggs. */
typedef enum {
    UI_COSTUME_NONE = 0,
    UI_COSTUME_HALLOWEEN,
    UI_COSTUME_NIKOLAUS,
    UI_COSTUME_CHRISTMAS,
    UI_COSTUME_NEW_YEAR,
    UI_COSTUME_EASTER,
    UI_COSTUME_COUNT
} ui_costume_t;
/* The days a costume is worn in the given year, local time: from month/day on for `days` days
 * (Easter moves and may run into April); false for none (the tests try every costume on every
 * look on each of these days, user 2026-11-01). */
bool ui_costume_days(ui_costume_t c, int32_t year, uint8_t *month, uint8_t *day, uint8_t *days);
void ui_kuboli_set_costume(ui_costume_t costume);
/* Called when it lands after falling over (settled false: the impact, the plop belongs here, not
 * to the start of the tip) and when the landing has finished (settled true). */
void ui_kuboli_set_landed_cb(void (*cb)(uint8_t quarter_turns, bool settled));
/* Pre-stage (user, 2026-10-19): instead of Kuboli a gift box that wiggles now and then ("let me
 * out!"). ui_kuboli_unwrap() shakes it harder for a while, the lid flies off and the baby hops
 * out; done() is called when the baby is there. */
void ui_kuboli_set_gift(bool in_gift);
/* Birthday (user, 2026-10-19): a party hat on the head all day. */
void ui_kuboli_set_party(bool party);
void ui_kuboli_unwrap(void (*done)(void));
bool ui_kuboli_unwrapping(void);
bool ui_kuboli_gift_wiggling(void);
/* Theme (user, 2026-10-19): body colours and ears, nose, teeth or tongue. */
void ui_kuboli_set_theme(pet_theme_t t);
/* A still picture of Kuboli in a theme for the children's menu: body size s px, returned
 * object (not clickable) is 1.5 s square. */
lv_obj_t *ui_kuboli_preview(lv_obj_t *parent, pet_theme_t t, pet_stage_t stage, int32_t s);
/* Growing up (user, 2026-10-21): a three-tier birthday cake stands beside Kuboli, which glows
 * and wiggles; tapping the cake (or Kuboli) calls tapped(). ui_kuboli_grow() then blows out
 * the candle, swirls sparks and calls step() halfway, where the caller lets the pet grow; the
 * new size follows with a hop. */
void ui_kuboli_set_growing(bool on, void (*tapped)(void));
bool ui_kuboli_growing(void);
/* simulator checks: the glow behind the body (38 normally) */
uint8_t ui_kuboli_debug_halo_opa(void);
void ui_kuboli_grow(void (*step)(void));
/* A look's body (the silly mode draws its own Kuboli, ADR 0027): colours top and bottom, size
 * in px and corner radius in permille of the size. */
typedef struct {
    uint32_t top, bottom;
    int32_t size, radius_permille;
} ui_kuboli_look_t;
ui_kuboli_look_t ui_kuboli_look(pet_theme_t t, pet_stage_t stage);
/* Blinking on/off (off for reproducible simulator screenshots). */
void ui_kuboli_set_blink(bool on);

/* Simulator checks (ADR 0019): where Kubolis parts are on the screen; NULL = hidden. */
typedef struct {
    lv_obj_t *body, *hat, *curl, *eye[2], *mouth, *ear[2], *box, *cake;
    lv_obj_t *streak[3], *impact[3];  /* falling over: speed streaks, impact lines */
    lv_obj_t *costume_hat, *buddy[2]; /* costume: its hat, the two beside it (bats, boots) */
    lv_obj_t *nose;                   /* a nose (themes) */
    lv_obj_t *teeth, *grin_tongue;    /* the teeth while brushing; the baby's tongue there */
    lv_obj_t *sparkle[3];             /* clean teeth sparkle */
    lv_obj_t *grin_tooth;             /* a tooth shown in the grin (none in the laughing mouth) */
    /* the alarm clock (user, 2026-11-06, mockup A3): bells, hammer, feet, sound waves, notes;
     * the laughing face's extra glint in each eye and the rosy cheeks */
    lv_obj_t *bell[2], *hammer, *foot[2], *wave[2], *note[2], *glint[2], *cheek[2];
    bool ringing;
    bool transforming;      /* turning into a new look (user, 2026-11-06) */
    bool eyes_happy;        /* laughing eyes (arcs): the alarm clock's rest */
    uint8_t spin_stars;     /* the stars of its burst, shown */
    uint8_t teeth_dirt;     /* 255 dirty .. 0 clean */
    lv_area_t costume_area; /* all layers of the costume's hat together */
    ui_costume_t costume;   /* the one shown */
    pet_stage_t stage;
    pet_theme_t theme;
    uint8_t orient; /* face turned by quarter turns clockwise */
    bool reacting;
} ui_kuboli_parts_t;
void ui_kuboli_debug_parts(ui_kuboli_parts_t *p);

#endif
