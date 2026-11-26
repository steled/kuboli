#include "ui_kuboli.h"

#include "assets/ui_icons.h"
#include "timeutil.h"
#include "ui_fonts.h"
#include "ui_theme.h"

/* Geometry relative to the body size S, taken from branding/kuboli-symbol.svg (viewBox 240,
 * body 200 at 20/20): eyes at 85/155 x 112 -> 0.325/0.675 S, 0.46 S; mouth at 0.70 S. */
#define EYE_X_L 325
#define EYE_X_R 675
#define EYE_Y (k_face[k.stage].eye_y)
#define EYE_W (k_face[k.stage].eye_w)
#define EYE_H (k_face[k.stage].eye_h)
#define MOUTH_Y (k_face[k.stage].mouth_y)
/* open mouth size: bigger for the small baby so it stays visible (user, 2026-10-18) */
#define OPEN(pm) ((pm) * k_face[k.stage].open / 100)
#define REL(s, permille) ((int32_t)(s) * (permille) / 1000)
#define BODY_Y (70 + k.top_pad)  /* body top inside the root */
#define BODY_X (60 + k.side_pad) /* body left edge inside the root */

#define BOB_MS 1400
#define BOB_SLEEP_MS 2400
#define REACT_MS 1200
#define SPIN_MS 2600      /* a new look: turning like a coin (user, 2026-11-06, mockup V1) */
#define SPIN_SWAP_MS 1300 /* the new look at the fastest moment */
#define SPIN_STARS 8
#define SPIN_STARS_MS 900
#define RING_BURST_MS                                                                              \
    2000 /* the alarm clock moves this long after each ring (user, 2026-11-06)                     \
          */
#define HEARTS 3
#define HEART_RISE_PX 80
#define HEART_MS 900
#define WAVE_MS 1600
#define GREETINGS 5
#define BOX_WIGGLE_MS 2600   /* the closed box wiggles this often: "let me out!" */
#define UNWRAP_SHAKE_MS 2200 /* after a tap it shakes harder and harder for this long */
#define UI_COLOR_BOX 0xFF6B5A
#define UI_COLOR_BOX_LID 0xFF8A7A
#define UI_COLOR_RIBBON 0x5AB8FF
#define SALTO_MS 700 /* one turn while jumping (user idea, 2026-10-18) */
#define SALTO_JUMP_PX 70
/* how the raised arm moves (backlog #18, #19) */
enum { ARM_WAVE = 0, ARM_CHEER, ARM_SLOW, ARM_TIRED };
#define DIRT_SPOTS 5
#define CRUMBS 4
#define SPARKS 12
#define CAKE_PARTS 9        /* three tiers, three cream tops, ribbon, candle, flame */
#define GROW_WIGGLE_MS 2600 /* waiting to grow: a little wiggle this often */
#define GROW_SPARK_MS 1400
#define HALO_OPA 38 /* the faint glow of the logo (.15) */
#define UI_COLOR_CAKE_CREAM 0xFFF3E6
#define CHEW_MS 260 /* one bite: mouth open and closed again */
#define CHEWS 3
#define UI_COLOR_CRUMB UI_COLOR_SATIETY /* bits of apple peel */
#define UI_COLOR_STREAK 0xFFE3A3        /* speed streaks and impact lines, a light body colour */
/* Halloween (user, 2026-10-31, after a mockup): dark purple hat with a light rim, orange band,
 * yellow buckle, light purple bats */
#define UI_COLOR_WITCH 0x3B2A5A
#define UI_COLOR_WITCH_RIM 0x7A5BB5
#define UI_COLOR_WITCH_BAND 0xFF9A3C
#define UI_COLOR_WITCH_BUCKLE 0xFFD84A
#define UI_COLOR_BAT 0x8E6BD8
#define UI_COLOR_SANTA 0xD9383A
#define UI_COLOR_SANTA_RIM 0xF06A6C
#define UI_COLOR_SANTA_FUR 0xF5F2EA
#define UI_COLOR_MANDARIN 0xF39A2B /* Nikolaus: what is in the boots */
#define UI_COLOR_CHOCOLATE 0x7A4A2A
#define UI_COLOR_GIFT_RED 0xE04848
#define UI_COLOR_GIFT_GREEN 0x5BB46A
#define UI_COLOR_GIFT_GOLD 0xF2C14E
#define UI_COLOR_NEW_YEAR 0x24242C /* New Year's hat, its rim; gold stripes and tinsel */
#define UI_COLOR_NEW_YEAR_RIM 0x6A6A7C
#define UI_COLOR_FIREWORK_PINK 0xFF6FB5
#define UI_COLOR_FIREWORK_BLUE 0x5FD3F3
#define UI_COLOR_BUNNY 0xF4F4F8 /* Easter: bunny ears, their rim, inside and headband */
#define UI_COLOR_BUNNY_RIM 0xD2D2DC
#define UI_COLOR_BUNNY_PINK 0xF6A9C4
#define UI_COLOR_EGG_BLUE 0x6FB7F2 /* with a gold zigzag; the pink one with white dots */
#define UI_COLOR_EGG_PINK 0xFF8FC2
#define WITCH_LAYERS 4 /* rim, hat, band, buckle */
#define STREAKS 3
#define UI_COLOR_DIRT 0x5A3418 /* muddy brown */
/* the teeth while brushing (user, 2026-11-03): a yellowish film and brown bits on them */
#define UI_COLOR_TOOTH_LINE 0xC8C0B8
#define UI_COLOR_TOOTH_FILM 0xE8D27A
#define UI_COLOR_TOOTH_SPOT 0x8A602A
#define UI_COLOR_SPARKLE 0xFFF3A0
#define GRIN_SPOTS 5
#define GRIN_LINES 4       /* between four teeth, and between the rows */
#define GAZE_EYE_MAX 70    /* eyes move up to 7 % of the body size */
#define GAZE_EYE_MAX_Y 50  /* and up to 5 % up or down */
#define UPSIDE_SLIDE_PX 20 /* upside down: slides towards the (now lower) top edge */

typedef enum { EYES_OPEN, EYES_HALF, EYES_CLOSED, EYES_RING, EYES_HAPPY } eyes_t;
typedef enum {
    MOUTH_SMILE,
    MOUTH_BIG,
    MOUTH_FLAT,
    MOUTH_FROWN,
    MOUTH_O,
    MOUTH_TEETH,
    MOUTH_LAUGH, /* the alarm clock: wide open, the tongue, no teeth */
    MOUTH_REST,  /* the alarm clock's rest: a closed smile as wide as the laughing mouth */
} mouth_t;

static const int32_t k_body_size[PET_STAGE_COUNT] = {150, 185, 215};

/* Face per life stage, permille of the body (user, 2026-10-18: the baby should look more like a
 * baby). Baby schema: rounder body, bigger eyes set lower (large forehead), small mouth, cheeks,
 * a curl on top. The adult keeps the logo's proportions (eyes 28 x 38 of 200, at 0.46 S). */
static const struct {
    int16_t radius, eye_w, eye_h, eye_y, mouth_y, mouth_w;
    int16_t open; /* open mouth (eating, "oh", yawning) in percent of the adult's */
    bool cheeks, curl;
    int16_t grin_w, grin_h; /* the teeth while brushing (user, 2026-11-03, as on the mockup) */
} k_face[PET_STAGE_COUNT] = {
    [PET_STAGE_BABY] = {400, 205, 255, 530, 760, 140, 150, true, true, 474, 260},
    [PET_STAGE_CHILD] = {320, 165, 215, 495, 720, 175, 120, true, false, 467, 196},
    [PET_STAGE_ADULT] = {260, 140, 190, 460, 690, 200, 100, false, false, 391, 164},
};
#define UI_COLOR_CHEEK 0xFF7A8C
#define UI_COLOR_EAR_IN 0xFFB3A8
#define UI_COLOR_PUPPY_EAR 0xB8662A
#define UI_COLOR_TONGUE 0xFF6B8A
#define UI_COLOR_RING UI_COLOR_ENERGY /* the alarm clock's sound waves and notes */

/* Themes (user, 2026-10-19, sketches approved): the cube stays; a theme adds ears, a nose,
 * teeth or a tongue, or only changes the colours of the body. */
typedef enum { EARS_NONE, EARS_ROUND, EARS_POINTY, EARS_FLOPPY } ears_t;
static const struct {
    uint32_t top, bottom;
    uint8_t ears;  /* ears_t */
    uint32_t nose; /* 0: none */
    bool pouches, teeth, whiskers, tongue;
} k_theme[PET_THEME_COUNT] = {
    [PET_THEME_CLASSIC] = {UI_COLOR_BODY_TOP, UI_COLOR_BODY_BOTTOM, EARS_NONE, 0, false, false,
                           false, false},
    [PET_THEME_HAMSTER] = {UI_COLOR_BODY_TOP, UI_COLOR_BODY_BOTTOM, EARS_ROUND, 0, true, true,
                           false, false},
    [PET_THEME_KITTEN] = {UI_COLOR_BODY_TOP, UI_COLOR_BODY_BOTTOM, EARS_POINTY, UI_COLOR_CHEEK,
                          false, false, true, false},
    [PET_THEME_PUPPY] = {UI_COLOR_BODY_TOP, UI_COLOR_BODY_BOTTOM, EARS_FLOPPY, UI_COLOR_FACE, false,
                         false, false, true},
    [PET_THEME_BLUE] = {0x9AD8FF, 0x4A9CFF, EARS_NONE, 0, false, false, false, false},
    [PET_THEME_GREEN] = {0xB6F08A, 0x4FC46B, EARS_NONE, 0, false, false, false, false},
    [PET_THEME_PURPLE] = {0xE2B6FF, 0xA46BFF, EARS_NONE, 0, false, false, false, false},
};

/* Left ear in permille of the body (upright, top-left corner and size); the right one is
 * mirrored. Round and pointy ears sit behind the head, floppy ones hang in front. */
static const int16_t k_ear_box[4][4] = {
    [EARS_NONE] = {0, 0, 0, 0},
    [EARS_ROUND] = {20, -120, 300, 300},
    [EARS_POINTY] = {40, -180, 300, 300},
    [EARS_FLOPPY] = {-140, 40, 260, 620},
};

static struct {
    lv_obj_t *root, *halo, *arm[2], *stick[2], *hand[2], *finger[2][4], *body, *shine, *eye[2],
        *spark[2], *mouth, *mouth_o, *bubble, *bubble_icon, *cheek[2], *curl;
    lv_obj_t *zzz, *heart[HEARTS], *dirt_spot[DIRT_SPOTS], *crumb[CRUMBS];
    lv_obj_t *streak[STREAKS], *impact[STREAKS]; /* falling over (user, 2026-10-29) */
    lv_obj_t *witch[WITCH_LAYERS], *bat[2];      /* costume layers, the two beside it */
    lv_obj_t *ribbon[2], *treat[2][2];           /* presents' ribbons, the boots' mandarin and
                                                  * chocolate */
    ui_costume_t costume;
    lv_obj_t *touch; /* stroking = touching Kuboli; leaves out the room for raised hands */
    lv_timer_t *blink, *react_end, *glide;
    int32_t size;
    int32_t top_pad;          /* room above the body for raised hands (not touchable) */
    int32_t bottom_pad;       /* room below for the party hat or ears when upside down */
    int32_t side_pad;         /* room beside it for the hat when it has fallen over */
    int16_t gaze, gaze_y;     /* -1000 (left/up) .. 1000 (right/down) */
    int16_t look;             /* idle glance, added to gaze */
    int16_t slide_x, slide_y; /* target slide, px */
    int16_t pos_x, pos_y;     /* current slide, px */
    bool upside;
    ui_anticipate_t anticipate; /* food or soap dragged over Kuboli */
    uint8_t dirt;
    uint8_t arm_mode;       /* ARM_WAVE, ARM_CHEER, ARM_SLOW or ARM_TIRED */
    uint8_t greeting;       /* last greeting variant, so the next one differs */
    int8_t forced_greeting; /* simulator scenes: next variant, -1 = random */
    pet_mood_t mood;
    pet_stage_t stage;
    pet_need_t lowest;
    eyes_t eyes;
    bool reacting, initialized, teeth;
    uint8_t orient;        /* face turned by this many quarter turns clockwise (fallen over) */
    bool gift, unwrapping; /* pre-stage: the gift box is shown instead of Kuboli */
    bool party;            /* birthday: party hat */
    lv_obj_t *hat;
    /* the alarm clock (user, 2026-11-06, mockup A3): two bells on the head, a hammer between
     * them, little feet, sound waves and notes beside it, an extra glint in each eye */
    lv_obj_t *bell[2], *hammer, *ham_stick, *foot[2], *wave[2], *note[2], *glint[2];
    lv_obj_t *happy_eye[2]; /* the laughing eyes of the rest (user, 2026-11-07, mockup P3) */
    bool ringing, bursting; /* bursting: moving for RING_BURST_MS after each ring, then a rest */
    lv_timer_t *ring_rest;
    /* turning into a new look: the target, the burst of stars */
    bool transforming;
    pet_theme_t spin_to;
    lv_obj_t *spin_star[SPIN_STARS];
    int16_t ham_dx, ham_dy; /* the hammer's swing, on top of the body's own movement */
    int16_t ham_amp;        /* px: from the middle to touching a bell */
    /* growing up (user, 2026-10-21): a three-tier birthday cake beside Kuboli */
    lv_obj_t *cake, *cake_part[CAKE_PARTS], *flame, *smoke, *glitter[SPARKS];
    bool growing, grow_playing;
    lv_timer_t *grow_wiggle;
    void (*grow_tapped)(void);
    void (*grow_step)(void);
    lv_obj_t *box, *box_base, *box_band, *box_lid, *lid_band, *bow[2];
    lv_timer_t *box_wiggle;
    pet_theme_t theme;
    lv_obj_t *ear_back[2], *ear_in[2], *ear_front[2]; /* theme ears, outside the body */
    lv_obj_t *nose, *whisker[4], *incisors, *teeth_gap, *tongue;
    /* the teeth while brushing (user, 2026-11-03): a frame (the baby's open mouth inside it),
     * the teeth with their film, the lines between them, brown bits, the baby's tongue */
    lv_obj_t *grin, *grin_back, *grin_teeth[2], *grin_film[2], *grin_line[GRIN_LINES],
        *grin_spot[GRIN_SPOTS], *grin_tongue, *sparkle[3];
    uint8_t teeth_dirt; /* 255 dirty .. 0 clean */
    void (*unwrapped)(void);
} k;

static void glide_cb(lv_timer_t *t);
static void cake_create(void);
static void cake_layout(void);
static void set_squash(void *obj, int32_t v);
static void hearts(void);
static void box_layout(void);
static void box_wiggle_cb(lv_timer_t *t);
static void chew(void);
static void greet(void);
static void arm_up(int side);
static void show(lv_obj_t *o, bool on);
static void ring_motion(void);
static void ring_still(void);
static void ring_rest_cb(lv_timer_t *t);

/* the baby curl sits behind the body and moves with it */
static void set_ty(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, v, 0);
    if (obj == k.body) {
        lv_obj_set_style_translate_y(k.curl, v, 0);
        lv_obj_set_style_translate_y(k.hat, v, 0);
        for (int i = 0; i < 2; i++) {
            lv_obj_set_style_translate_y(k.ear_back[i], v, 0);
            lv_obj_set_style_translate_y(k.ear_front[i], v, 0);
        }
        if (k.hammer) { /* the alarm clock's parts, while it rings */
            for (int i = 0; i < 2; i++) {
                lv_obj_set_style_translate_y(k.bell[i], v, 0);
                lv_obj_set_style_translate_y(k.foot[i], v, 0);
            }
            lv_obj_set_style_translate_y(k.hammer, v + k.ham_dy, 0);
            lv_obj_set_style_translate_y(k.ham_stick, v + k.ham_dy, 0);
        }
    }
}

static void set_tx(void *obj, int32_t v)
{
    lv_obj_set_style_translate_x(obj, v, 0);
    if (obj == k.body) {
        lv_obj_set_style_translate_x(k.curl, v, 0);
        lv_obj_set_style_translate_x(k.hat, v, 0);
        for (int i = 0; i < 2; i++) {
            lv_obj_set_style_translate_x(k.ear_back[i], v, 0);
            lv_obj_set_style_translate_x(k.ear_front[i], v, 0);
        }
        if (k.hammer) {
            for (int i = 0; i < 2; i++) {
                lv_obj_set_style_translate_x(k.bell[i], v, 0);
                lv_obj_set_style_translate_x(k.foot[i], v, 0);
            }
            lv_obj_set_style_translate_x(k.hammer, v + k.ham_dx, 0);
            lv_obj_set_style_translate_x(k.ham_stick, v + k.ham_dx, 0);
        }
    }
}

static void anim(void *obj, lv_anim_exec_xcb_t cb, int32_t from, int32_t to, uint32_t ms,
                 uint32_t repeat, bool playback, lv_anim_path_cb_t path)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_repeat_count(&a, repeat);
    if (playback) {
        lv_anim_set_reverse_duration(&a, ms);
    }
    lv_anim_set_path_cb(&a, path);
    lv_anim_start(&a);
}

/* Swinging side to side, `swings` times there and back (the user data), starting and ending in
 * the middle: a playback animation from -a to a ended at -a, and Kuboli stood off-centre until
 * the reaction ended (2026-11-03). */
static int32_t swing_path(const lv_anim_t *a)
{
    const int32_t swings = (int32_t)(intptr_t)lv_anim_get_user_data(a);
    const int32_t t = LV_CLAMP(0, a->act_time, a->duration);
    const int32_t deg = (int32_t)((int64_t)t * 360 * swings / LV_MAX(a->duration, 1));
    const int32_t mid = (a->start_value + a->end_value) / 2;
    const int32_t amp = (a->end_value - a->start_value) / 2;
    return mid + amp * lv_trigo_sin((int16_t)(deg % 360)) / LV_TRIGO_SIN_MAX;
}

static void shake(int32_t amp, uint32_t half_ms, uint32_t swings)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, k.body);
    lv_anim_set_exec_cb(&a, set_tx);
    lv_anim_set_values(&a, -amp, amp);
    lv_anim_set_duration(&a, 2 * half_ms * swings);
    lv_anim_set_path_cb(&a, swing_path);
    lv_anim_set_user_data(&a, (void *)(intptr_t)swings);
    lv_anim_start(&a);
}

/* Kuboli fallen onto a side (user, 2026-10-19): the cube looks the same after a quarter turn,
 * so only the face is laid out turned. place_part() takes an upright layout (top-left x/y and size
 * in body coordinates) and turns it around the body centre by k.orient quarter turns. */
static void place_part_at(lv_obj_t *o, int32_t x, int32_t y, int32_t w, int32_t h, int32_t ox,
                          int32_t oy);

static void place_part(lv_obj_t *o, int32_t x, int32_t y, int32_t w, int32_t h)
{
    place_part_at(o, x, y, w, h, 0, 0);
}

/* the same for a part outside the body (the curl in the root): ox/oy = body origin there */
static void place_part_at(lv_obj_t *o, int32_t x, int32_t y, int32_t w, int32_t h, int32_t ox,
                          int32_t oy)
{
    const int32_t c = k.size / 2;
    int32_t dx = x + w / 2 - c, dy = y + h / 2 - c;
    for (uint8_t i = 0; i < k.orient; i++) { /* one quarter turn clockwise (y points down) */
        const int32_t t = dx;
        dx = -dy;
        dy = t;
    }
    if (k.orient & 1) {
        const int32_t t = w;
        w = h;
        h = t;
    }
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, ox + c + dx - w / 2, oy + c + dy - h / 2);
}

/* Arc angles (clockwise from 3 o'clock) turned with the face. */
static void arc_angles(lv_obj_t *arc, int32_t start, int32_t end)
{
    const int32_t off = k.orient * 90;
    lv_arc_set_angles(arc, (start + off) % 360, (end + off) % 360);
}

static void layout_eyes(eyes_t e)
{
    k.eyes = e;
    const int32_t s = k.size, w = REL(s, EYE_W);
    int32_t h = REL(s, EYE_H);
    if (e == EYES_HALF) {
        h = h * 45 / 100;
    } else if (e == EYES_CLOSED) {
        h = LV_MAX(4, REL(s, 25));
    }
    for (int i = 0; i < 2; i++) {
        const int32_t g = LV_CLAMP(-1000, (int32_t)k.gaze + k.look, 1000);
        const int32_t gx = REL(s, GAZE_EYE_MAX) * g / 1000;
        const int32_t gy = REL(s, GAZE_EYE_MAX_Y) * k.gaze_y / 1000;
        place_part(k.eye[i], REL(s, i ? EYE_X_R : EYE_X_L) - w / 2 + gx, REL(s, EYE_Y) - h / 2 + gy,
                   w, h);
        const bool ring = e == EYES_RING, happy = e == EYES_HAPPY && k.happy_eye[i];
        lv_obj_set_style_bg_opa(k.eye[i], ring ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(k.eye[i], ring ? LV_MAX(3, w / 5) : 0, 0);
        /* laughing eyes (the alarm clock's rest): an arc instead of the eye, turned with the
         * face */
        show(k.eye[i], !happy);
        if (k.happy_eye[i]) {
            const int32_t d = w * 13 / 10;
            place_part(k.happy_eye[i], REL(s, i ? EYE_X_R : EYE_X_L) - d / 2 + gx,
                       REL(s, EYE_Y) - d / 4 + gy, d, d);
            lv_obj_set_style_arc_width(k.happy_eye[i], LV_MAX(3, w / 4), LV_PART_INDICATOR);
            arc_angles(k.happy_eye[i], 205, 335);
            show(k.happy_eye[i], happy);
        }
        /* sparkle only on open eyes */
        const int32_t sp = REL(s, 50);
        place_part(k.spark[i], REL(s, i ? EYE_X_R : EYE_X_L) + REL(s, 25) - sp / 2 + gx,
                   REL(s, EYE_Y) - REL(s, 35) - sp / 2 + gy, sp, sp);
        if (e == EYES_OPEN) {
            lv_obj_set_hidden(k.spark[i], false);
        } else {
            lv_obj_set_hidden(k.spark[i], true);
        }
        /* glittering while it rings: a second, smaller glint low on the other side */
        const int32_t gl = LV_MAX(3, REL(s, 26));
        if (!k.glint[i]) {
            continue;
        }
        place_part(k.glint[i], REL(s, i ? EYE_X_R : EYE_X_L) - REL(s, 30) - gl / 2 + gx,
                   REL(s, EYE_Y) + REL(s, 45) - gl / 2 + gy, gl, gl);
        show(k.glint[i], e == EYES_OPEN && k.ringing);
    }
}

/* A theme's nose between the eyes and the mouth: centre (permille of the body) and size (px). */
static void nose_box(int32_t *y, int32_t *w, int32_t *h)
{
    const bool big = k.theme == PET_THEME_PUPPY;
    *y = (EYE_Y + EYE_H / 2 + MOUTH_Y - 60) / 2;
    *w = REL(k.size, big ? 150 : 90);
    *h = REL(k.size, big ? 95 : 60);
}

/* Hamster teeth and puppy tongue hang from the lower edge of the mouth line (y = that edge);
 * the line is drawn over their top. y < 0 hides them (open or frowning mouth). */
static void layout_under_mouth(int32_t y)
{
    const int32_t s = k.size;
    const bool teeth = k_theme[k.theme].teeth && y >= 0;
    const bool tongue = k_theme[k.theme].tongue && y >= 0;
    if (teeth) {
        const int32_t w = REL(s, 120), h = REL(s, 85), gap = LV_MAX(2, REL(s, 14));
        place_part(k.incisors, s / 2 - w / 2, y - REL(s, 30), w, h);
        place_part(k.teeth_gap, s / 2 - gap / 2, y - REL(s, 30), gap, h);
    }
    if (tongue) {
        const int32_t w = REL(s, 120), h = REL(s, 130);
        place_part(k.tongue, s / 2 - w / 2, y - REL(s, 40), w, h);
    }
    lv_obj_t *const parts[3] = {k.incisors, k.teeth_gap, k.tongue};
    const bool show[3] = {teeth, teeth, tongue};
    for (int i = 0; i < 3; i++) {
        if (show[i]) {
            lv_obj_set_hidden(parts[i], false);
        } else {
            lv_obj_set_hidden(parts[i], true);
        }
    }
}

static void sparkle_opa(void *obj, int32_t v)
{
    lv_obj_set_style_image_opa(obj, (lv_opa_t)v, 0);
}

/* The film and the brown bits on the teeth fade with the brushing (user, 2026-11-03: like the
 * face with the soap). */
static void grin_dirt(void)
{
    if (lv_obj_is_hidden(k.grin)) {
        return;
    }
    const bool open = k.stage == PET_STAGE_BABY;
    const uint8_t d = k.teeth_dirt;
    for (int i = 0; i < 2; i++) {
        lv_obj_set_style_bg_opa(k.grin_film[i], (lv_opa_t)(d * (open ? 170 : 160) / 255), 0);
        show(k.grin_film[i], d && (open || i == 0));
    }
    for (int i = 0; i < GRIN_SPOTS; i++) {
        lv_obj_set_style_bg_opa(k.grin_spot[i], d, 0);
        show(k.grin_spot[i], d && (!open || i < 2));
    }
}

/* The alarm clock's laughing mouth (mockup A3, sized per stage; user: the baby's was too big),
 * clear below the eyes and a theme's nose, not into the round lower corners: its width and
 * height, the top (body coordinates). The closed smile of the rest uses the same width (user,
 * 2026-11-07). */
static void laugh_box(int32_t *w, int32_t *h, int32_t *y)
{
    static const int16_t k_laugh[PET_STAGE_COUNT][2] = {{290, 190}, {350, 230}, {400, 250}};
    const int32_t s = k.size;
    *w = REL(s, k_laugh[k.stage][0]);
    *h = REL(s, k_laugh[k.stage][1]);
    *y = REL(s, EYE_Y + EYE_H / 2 + 80);
    if (k_theme[k.theme].nose) {
        int32_t ny, nw, nh;
        nose_box(&ny, &nw, &nh);
        *y = LV_MAX(*y, REL(s, ny) + nh / 2 + REL(s, 20));
    }
    const int32_t room = REL(s, 930) - *y;
    if (*h > room) {
        *w = *w * room / *h;
        *h = room;
    }
}

/* The teeth while brushing (user, 2026-11-03, mockup B): both rows four teeth wide in a rounded
 * frame; the baby grins open with two little teeth and its tongue (mockup A, user: children
 * should not be put off). Centred on the mouth, below a theme's nose, turned with the face; the
 * baby's open mouth is the lower half of an oval, cut by the frame. `laugh`: the alarm clock's
 * laughing mouth (mockup A3), open like the baby's at every stage, the tongue but no teeth. */
static void layout_grin(bool on, bool laugh)
{
    for (int i = 0; i < 3; i++) {
        lv_anim_delete(k.sparkle[i], NULL);
        show(k.sparkle[i], false);
    }
    show(k.grin, on);
    show(k.grin_tongue, false);
    for (int i = 0; i < 2; i++) {
        show(k.grin_teeth[i], false);
        show(k.grin_film[i], false);
    }
    for (int i = 0; i < GRIN_LINES; i++) {
        show(k.grin_line[i], false);
    }
    for (int i = 0; i < GRIN_SPOTS; i++) {
        show(k.grin_spot[i], false);
    }
    if (!on) {
        return;
    }
    const int32_t s = k.size;
    const bool open = laugh || k.stage == PET_STAGE_BABY;
    int32_t w = REL(s, k_face[k.stage].grin_w), h = REL(s, k_face[k.stage].grin_h);
    const int32_t b = open ? 0 : LV_MAX(2, REL(s, 9)); /* the frame around the rows */
    int32_t y = REL(s, MOUTH_Y) - h / 2 - b;
    if (laugh) {
        laugh_box(&w, &h, &y);
    } else {
        if (k_theme[k.theme].nose) {
            int32_t ny, nw, nh;
            nose_box(&ny, &nw, &nh);
            y = LV_MAX(y, REL(s, ny) + nh / 2 + REL(s, 20));
        }
        const int32_t room = REL(s, 930) - y - 2 * b; /* not into the round lower corners */
        if (h > room) {
            w = w * room / h;
            h = room;
        }
    }
    const int32_t x = s / 2 - w / 2, ty = y + b; /* the teeth inside the frame */
    place_part(k.grin, x - b, y, w + 2 * b, h + 2 * b);
    place_part(k.grin_back, x - b, open ? y - h : y, w + 2 * b, open ? 2 * h : h + 2 * b);
    lv_obj_set_pos(k.grin_back, lv_obj_get_style_x(k.grin_back, 0) - lv_obj_get_style_x(k.grin, 0),
                   lv_obj_get_style_y(k.grin_back, 0) - lv_obj_get_style_y(k.grin, 0));
    if (open) {
        const int32_t tw = w * 15 / 100, th = h * 42 / 100, gap = LV_MAX(1, w / 100);
        const int32_t d = LV_MIN(tw, th) * 44 / 100;
        for (int i = 0; i < 2; i++) {
            const int32_t tx = i ? s / 2 + gap : s / 2 - gap - tw;
            place_part(k.grin_teeth[i], tx, ty, tw, th);
            place_part(k.grin_film[i], tx, ty, tw, th);
            lv_obj_set_style_radius(k.grin_teeth[i], tw * 3 / 10, 0);
            lv_obj_set_style_radius(k.grin_film[i], tw * 3 / 10, 0);
            place_part(k.grin_spot[i], tx + tw / 2 - d / 2, ty + th * 6 / 10 - d / 2, d, d);
            show(k.grin_teeth[i], !laugh);
        }
        place_part(k.grin_tongue, s / 2 - w * 22 / 100, ty + h / 2, w * 44 / 100, h * 40 / 100);
        show(k.grin_tongue, true);
    } else {
        /* brown bits, permille of the rows: lower, upper, lower, ... */
        static const int16_t k_spot[GRIN_SPOTS][2] = {
            {150, 720}, {330, 300}, {500, 720}, {670, 300}, {850, 720}};
        place_part(k.grin_teeth[0], x, ty, w, h);
        place_part(k.grin_film[0], x, ty, w, h);
        lv_obj_set_style_radius(k.grin_teeth[0], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_radius(k.grin_film[0], LV_RADIUS_CIRCLE, 0);
        show(k.grin_teeth[0], true);
        const int32_t lw = LV_MAX(1, REL(s, 5)), d = LV_MAX(3, w / 14);
        for (int i = 0; i < GRIN_LINES - 1; i++) {
            place_part(k.grin_line[i], x + w * (i + 1) / 4 - lw / 2, ty + 2, lw, h - 4);
        }
        place_part(k.grin_line[GRIN_LINES - 1], x + h / 4, ty + h / 2 - lw / 2, w - h / 2, lw);
        for (int i = 0; i < GRIN_LINES; i++) {
            show(k.grin_line[i], true);
        }
        for (int i = 0; i < GRIN_SPOTS; i++) {
            place_part(k.grin_spot[i], x + w * k_spot[i][0] / 1000 - d / 2,
                       ty + h * k_spot[i][1] / 1000 - d / 2, d, d);
        }
    }
    /* sparkles of clean teeth (the reaction shows them): beside them right and left, on them;
     * clear of the eyes, where they looked like the eyes' glints */
    static const int16_t k_sparkle[3][2] = {{1100, -100}, {-100, 900}, {600, 500}};
    for (int i = 0; i < 3; i++) {
        const int32_t sz = i ? 12 : 18;
        const int32_t sy = i == 2 && open ? 250 : k_sparkle[i][1];
        place_part(k.sparkle[i], x + w * k_sparkle[i][0] / 1000 - sz / 2,
                   ty + h * sy / 1000 - sz / 2, sz, sz);
    }
    if (!laugh) {
        grin_dirt();
    }
}

static void layout_mouth(mouth_t m)
{
    const int32_t s = k.size;
    const int32_t mw = k_face[k.stage].mouth_w;
    const int32_t w = REL(s, m == MOUTH_BIG ? mw * 3 / 2 : mw);
    lv_obj_set_hidden(k.mouth_o, true);
    lv_obj_set_hidden(k.mouth, false);
    lv_obj_set_style_arc_width(k.mouth, LV_MAX(4, REL(s, 45)), LV_PART_INDICATOR);
    layout_grin(m == MOUTH_TEETH || m == MOUTH_LAUGH, m == MOUTH_LAUGH);
    switch (m) {
    case MOUTH_REST: {
        /* a smile arc whose drawn width, round ends included, is the laughing mouth's width:
         * the ends at 25 degrees below the middle line, so half the width = r * cos 25 + t / 2
         * on the stroke's middle radius r (checked on the drawn pixels, test_alarm.c) */
        int32_t lw, lh, ly;
        laugh_box(&lw, &lh, &ly);
        const int32_t t = LV_MAX(4, REL(s, 45));
        const int32_t r = (lw / 2 - t / 2) * 1000 / 906;
        const int32_t d = 2 * r + t;
        const int32_t end_y = ly + lh * 3 / 10;    /* where the corners of the mouth are */
        const int32_t cy = end_y - r * 423 / 1000; /* sin 25 */
        lv_obj_set_style_arc_width(k.mouth, t, LV_PART_INDICATOR);
        arc_angles(k.mouth, 25, 155);
        place_part(k.mouth, s / 2 - d / 2, cy - d / 2, d, d);
        layout_under_mouth(-1);
        return;
    }
    case MOUTH_LAUGH:
    case MOUTH_TEETH:
        lv_obj_set_hidden(k.mouth, true);
        layout_under_mouth(-1);
        return;
    case MOUTH_O: {
        const int32_t d = REL(s, OPEN(110));
        lv_obj_set_hidden(k.mouth, true);
        lv_obj_set_hidden(k.mouth_o, false);
        place_part(k.mouth_o, s / 2 - d / 2, REL(s, MOUTH_Y) - d / 2, d, d);
        layout_under_mouth(-1);
        return;
    }
    case MOUTH_FLAT:
        arc_angles(k.mouth, 80, 100); /* short bottom stroke */
        place_part(k.mouth, s / 2 - w * 3 / 2, REL(s, MOUTH_Y) - w * 3 + REL(s, 20), w * 3, w * 3);
        layout_under_mouth(REL(s, MOUTH_Y) + REL(s, 20));
        return;
    case MOUTH_FROWN:
        arc_angles(k.mouth, 220, 320);
        place_part(k.mouth, s / 2 - w / 2, REL(s, MOUTH_Y) - REL(s, 40), w, w);
        layout_under_mouth(-1);
        return;
    case MOUTH_BIG:
    case MOUTH_SMILE:
    default:
        arc_angles(k.mouth, 30, 150);
        place_part(k.mouth, s / 2 - w / 2, REL(s, MOUTH_Y) - w / 2 - REL(s, 60), w, w);
        layout_under_mouth(REL(s, MOUTH_Y) + w / 2 - REL(s, 60));
        return;
    }
}

static void bob(bool sleeping)
{
    lv_anim_delete(k.root, set_ty);
    anim(k.root, set_ty, 0, sleeping ? 4 : -8, sleeping ? BOB_SLEEP_MS : BOB_MS,
         LV_ANIM_REPEAT_INFINITE, true, lv_anim_path_ease_in_out);
}

static void apply_face(void)
{
    if (k.gift || k.unwrapping) {
        return; /* still wrapped, or hopping out of the box: nothing may stop that now */
    }
    const pet_mood_t m = k.mood;
    lv_anim_delete(k.body, set_tx);
    set_tx(k.body, 0);
    lv_obj_set_hidden(k.zzz, true);
    if (k.ringing) { /* the alarm clock: laughs and rings, whatever the mood */
        lv_obj_set_hidden(k.bubble, true);
        if (k.bursting) {
            layout_eyes(EYES_OPEN);
            layout_mouth(MOUTH_LAUGH);
            ring_motion();
        } else { /* the rest: laughing eyes, the mouth closed (user, 2026-11-07, mockup P3) */
            layout_eyes(EYES_HAPPY);
            layout_mouth(MOUTH_REST);
            ring_still();
        }
        return;
    }
    if (k.upside && m != PET_MOOD_SLEEPING) { /* "whoa, upside down!" */
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_O);
        anim(k.body, set_tx, -9, 9, 140, LV_ANIM_REPEAT_INFINITE, true, lv_anim_path_ease_in_out);
        lv_obj_set_hidden(k.bubble, true);
        bob(false);
        return;
    }
    if (k.anticipate == UI_ANTICIPATE_BRUSH && m != PET_MOOD_SLEEPING) { /* "iiih", the teeth */
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_TEETH);
        bob(false);
        return;
    }
    if (k.anticipate == UI_ANTICIPATE_SOAP && m != PET_MOOD_SLEEPING) { /* "aah, bubbles" */
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_BIG);
        bob(false);
        return;
    }
    if (k.anticipate == UI_ANTICIPATE_FOOD && m != PET_MOOD_SLEEPING) { /* "yum, here it comes" */
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_O);
        place_part(k.mouth_o, k.size / 2 - REL(k.size, OPEN(75)), /* wide open */
                   REL(k.size, MOUTH_Y) - REL(k.size, OPEN(80)), REL(k.size, OPEN(150)),
                   REL(k.size, OPEN(160)));
        bob(false);
        return;
    }
    switch (m) {
    case PET_MOOD_HAPPY:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_BIG);
        break;
    case PET_MOOD_CONTENT:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_SMILE);
        break;
    case PET_MOOD_TIRED:
        layout_eyes(EYES_HALF);
        layout_mouth(MOUTH_FLAT);
        break;
    case PET_MOOD_SAD:
        layout_eyes(EYES_HALF);
        layout_mouth(MOUTH_FROWN);
        break;
    case PET_MOOD_SLEEPING:
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_FLAT);
        lv_obj_set_hidden(k.zzz, false);
        break;
    case PET_MOOD_DIZZY:
        layout_eyes(EYES_RING);
        layout_mouth(MOUTH_O);
        anim(k.body, set_tx, -10, 10, 180, LV_ANIM_REPEAT_INFINITE, true, lv_anim_path_ease_in_out);
        break;
    case PET_MOOD_HUNGRY:
    case PET_MOOD_BORED:
    case PET_MOOD_DIRTY:
    default:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_FLAT);
        break;
    }
    bob(m == PET_MOOD_SLEEPING);

    /* thought bubble with the icon of the lowest need, for any need-driven mood */
    static const lv_image_dsc_t *const k_need_icon[PET_NEED_COUNT] = {&icon_apple_40, &icon_bolt_40,
                                                                      &icon_star_40, &icon_drop_40};
    static const uint32_t k_need_color[PET_NEED_COUNT] = {UI_COLOR_SATIETY, UI_COLOR_ENERGY,
                                                          UI_COLOR_FUN, UI_COLOR_HYGIENE};
    const bool need_mood = m == PET_MOOD_HUNGRY || m == PET_MOOD_TIRED || m == PET_MOOD_BORED ||
                           m == PET_MOOD_DIRTY || m == PET_MOOD_SAD;
    if (need_mood && k.lowest < PET_NEED_COUNT) {
        lv_image_set_src(k.bubble_icon, k_need_icon[k.lowest]);
        lv_obj_set_style_image_recolor(k.bubble_icon, lv_color_hex(k_need_color[k.lowest]), 0);
        lv_obj_set_hidden(k.bubble, false);
    } else if (k.teeth && m != PET_MOOD_SLEEPING && m != PET_MOOD_DIZZY) {
        lv_image_set_src(k.bubble_icon, &icon_toothbrush_40); /* brush my teeth, please */
        lv_obj_set_style_image_recolor(k.bubble_icon, lv_color_hex(UI_COLOR_HYGIENE), 0);
        lv_obj_set_hidden(k.bubble, false);
    } else {
        lv_obj_set_hidden(k.bubble, true);
    }
}

/* Pointy ears are triangles, drawn turned with the face (k.orient). The object's user data
 * says which side (1 = right: the tip leans outwards). */
static void pointy_ear_draw_cb(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    if (lv_obj_get_style_bg_opa(o, 0) != LV_OPA_TRANSP) {
        return; /* a round ear: drawn as a plain circle */
    }
    const uint8_t orient = *(const uint8_t *)lv_event_get_user_data(e);
    const bool right = lv_obj_get_user_data(o) != NULL;
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const int32_t w = lv_area_get_width(&a) - 1, h = lv_area_get_height(&a) - 1;
    /* permille of the box, upright: outer tip and base, then the pink inside */
    const int16_t tri[2][3][2] = {
        {{right ? 650 : 350, 0}, {0, 1000}, {1000, 1000}},
        {{right ? 610 : 390, 300}, {250, 1000}, {750, 1000}},
    };
    const uint32_t color[2] = {k_theme[PET_THEME_KITTEN].bottom, UI_COLOR_EAR_IN};
    for (int t = 0; t < 2; t++) {
        lv_draw_triangle_dsc_t d;
        lv_draw_triangle_dsc_init(&d);
        d.color = lv_color_hex(color[t]);
        d.opa = LV_OPA_COVER;
        for (int i = 0; i < 3; i++) {
            int32_t x = tri[t][i][0], y = tri[t][i][1];
            for (uint8_t q = 0; q < orient; q++) { /* a quarter turn clockwise */
                const int32_t tmp = x;
                x = 1000 - y;
                y = tmp;
            }
            d.p[i].x = a.x1 + w * x / 1000;
            d.p[i].y = a.y1 + h * y / 1000;
        }
        lv_draw_triangle(lv_event_get_layer(e), &d);
    }
}

static void show(lv_obj_t *o, bool on)
{
    lv_obj_set_hidden(o, !on);
}

/* Colours and the extra parts of the current theme, turned with the face. */
static void layout_theme(void)
{
    const int32_t s = k.size;
    const ears_t ears = (ears_t)k_theme[k.theme].ears;
    const lv_color_t top = lv_color_hex(k_theme[k.theme].top);
    const lv_color_t bottom = lv_color_hex(k_theme[k.theme].bottom);
    lv_obj_set_style_bg_color(k.body, top, 0);
    lv_obj_set_style_bg_grad_color(k.body, bottom, 0);
    lv_obj_set_style_bg_color(k.halo, bottom, 0);
    lv_obj_set_style_arc_color(k.curl, top, LV_PART_INDICATOR);
    for (int i = 0; i < 2; i++) {
        lv_obj_set_style_bg_color(k.stick[i], bottom, 0);
        lv_obj_set_style_bg_color(k.hand[i], top, 0);
        for (int f = 0; f < 4; f++) {
            lv_obj_set_style_bg_color(k.finger[i][f], top, 0);
        }
        const int16_t *b = k_ear_box[ears];
        const int32_t x = i ? 1000 - b[0] - b[2] : b[0];
        lv_obj_t *ear = ears == EARS_FLOPPY ? k.ear_front[i] : k.ear_back[i];
        if (ears != EARS_NONE) {
            place_part_at(ear, REL(s, x), REL(s, b[1]), REL(s, b[2]), REL(s, b[3]), BODY_X, BODY_Y);
        }
        lv_obj_set_style_bg_opa(k.ear_back[i], ears == EARS_ROUND ? LV_OPA_COVER : LV_OPA_TRANSP,
                                0);
        lv_obj_set_style_bg_color(k.ear_back[i], bottom, 0);
        lv_obj_set_size(k.ear_in[i], REL(s, 170), REL(s, 170));
        lv_obj_center(k.ear_in[i]);
        show(k.ear_in[i], ears == EARS_ROUND);
        /* ringing, the bells take the ears' place (user, 2026-11-06) */
        show(k.ear_back[i], (ears == EARS_ROUND || ears == EARS_POINTY) && !k.gift && !k.ringing);
        show(k.ear_front[i], ears == EARS_FLOPPY && !k.gift);
    }
    /* nose between the eyes and the mouth, whiskers beside it */
    const uint32_t nose = k_theme[k.theme].nose;
    int32_t ny, nw, nh;
    nose_box(&ny, &nw, &nh);
    if (nose) {
        lv_obj_set_style_bg_color(k.nose, lv_color_hex(nose), 0);
        place_part(k.nose, s / 2 - nw / 2, REL(s, ny) - nh / 2, nw, nh);
    }
    show(k.nose, nose != 0);
    const int32_t wt = LV_MAX(2, REL(s, 18));
    for (int i = 0; i < 4; i++) {
        place_part(k.whisker[i], REL(s, i & 1 ? 780 : 0), REL(s, ny + (i < 2 ? 0 : 75)),
                   REL(s, 220), wt);
        show(k.whisker[i], k_theme[k.theme].whiskers);
    }
}

/* Above the body's top right corner like LV_ALIGN_OUT_TOP_RIGHT, but from the layout, not from
 * where the body is this moment: aligned during a shake, "z Z" kept the shake's offset and lay
 * on the body (random test, 2026-10-22). */
static void above_right(lv_obj_t *o, int32_t dx, int32_t dy)
{
    lv_obj_update_layout(o); /* its own size (a label sizes itself to its text) */
    lv_obj_set_pos(o, BODY_X + k.size - lv_obj_get_width(o) + dx,
                   BODY_Y - lv_obj_get_height(o) + dy);
}

/* Halloween (user, 2026-10-31): the witch hat sits in the middle of the head (on the mockup it
 * stuck out over the right edge of the baby) and turns with the face like the party hat; two
 * bats hover beside Kuboli. The hat comes in layers: rim and hat fill its square, band and
 * buckle are cut to their own area of it (tenths of the 64-unit drawing), so no full squares of
 * nothing are stored (user, 2026-11-01: no unneeded ballast).
 * Christmas (user, 2026-11-02, W1; Nikolaus wore it first): a red Santa hat leaning to the right
 * with a white fur rim and pompom, two presents beside it. Its layers (rim, hat, fur rim, pompom)
 * are drawn in the big body's pixels and each cut to its own area, placed at that area scaled to
 * the body. Nikolaus (user, 2026-11-02, mockup A): a bishop's mitre with golden bands, two boots
 * with a mandarin and chocolate in them. The hats go behind the need bar (user, 2026-11-02). */
/* A costume drawn in the big body's pixels (215): each layer at its area there (the viewBox of
 * its SVG), scaled to the body; NULL: the layer is not used */
typedef struct {
    const lv_image_dsc_t *img[PET_STAGE_COUNT][WITCH_LAYERS];
    int16_t at[WITCH_LAYERS][2];
    uint32_t color[WITCH_LAYERS];
} body_costume_t;

static const body_costume_t *body_costume(ui_costume_t c)
{
    static const body_costume_t k_mitre = {
        /* Nikolaus (user, 2026-11-02, mockup A) */
        .img = {{&icon_mitre_rim_75, &icon_mitre_75, &icon_mitre_band_11, &icon_mitre_stripe_60},
                {&icon_mitre_rim_93, &icon_mitre_93, &icon_mitre_band_14, &icon_mitre_stripe_74},
                {&icon_mitre_rim_108, &icon_mitre_108, &icon_mitre_band_16, &icon_mitre_stripe_86}},
        .at = {{57, -107}, {57, -107}, {57, -17}, {100, -99}},
        .color = {UI_COLOR_SANTA_RIM, UI_COLOR_SANTA, UI_COLOR_GIFT_GOLD, UI_COLOR_GIFT_GOLD}};
    static const body_costume_t k_santa = {
        /* Christmas (user, 2026-11-02, W1: the Santa hat Nikolaus had first) */
        .img = {{&icon_santahat_rim_63, &icon_santahat_63, &icon_santahat_band_20,
                 &icon_santahat_pompom_22},
                {&icon_santahat_rim_77, &icon_santahat_77, &icon_santahat_band_24,
                 &icon_santahat_pompom_28},
                {&icon_santahat_rim_90, &icon_santahat_90, &icon_santahat_band_28,
                 &icon_santahat_pompom_32}},
        .at = {{24, -78}, {24, -78}, {16, -7}, {199, -46}},
        .color = {UI_COLOR_SANTA_RIM, UI_COLOR_SANTA, UI_COLOR_SANTA_FUR, UI_COLOR_SANTA_FUR}};
    static const body_costume_t k_new_year = {
        /* New Year's Eve (user, 2026-11-02, mockup D) */
        .img = {{&icon_newyearhat_rim_69, &icon_newyearhat_69, &icon_newyearhat_stripes_37,
                 &icon_newyearhat_tinsel_17},
                {&icon_newyearhat_rim_85, &icon_newyearhat_85, &icon_newyearhat_stripes_46,
                 &icon_newyearhat_tinsel_21},
                {&icon_newyearhat_rim_99, &icon_newyearhat_99, &icon_newyearhat_stripes_53,
                 &icon_newyearhat_tinsel_24}},
        .at = {{60, -91}, {60, -91}, {71, -49}, {96, -107}},
        .color = {UI_COLOR_NEW_YEAR_RIM, UI_COLOR_NEW_YEAR, UI_COLOR_GIFT_GOLD,
                  UI_COLOR_GIFT_GOLD}};
    static const body_costume_t k_easter = {
        /* Easter (user, 2026-11-02, mockup A) */
        .img = {{&icon_bunnyears_rim_66, &icon_bunnyears_66, &icon_bunnyears_inner_45,
                 &icon_bunnyears_band_13},
                {&icon_bunnyears_rim_81, &icon_bunnyears_81, &icon_bunnyears_inner_55,
                 &icon_bunnyears_band_16},
                {&icon_bunnyears_rim_94, &icon_bunnyears_94, &icon_bunnyears_inner_64,
                 &icon_bunnyears_band_19}},
        .at = {{45, -92}, {45, -92}, {56, -73}, {39, -9}},
        .color = {UI_COLOR_BUNNY_RIM, UI_COLOR_BUNNY, UI_COLOR_BUNNY_PINK, UI_COLOR_BUNNY_PINK}};
    return c == UI_COSTUME_NIKOLAUS    ? &k_mitre
           : c == UI_COSTUME_CHRISTMAS ? &k_santa
           : c == UI_COSTUME_NEW_YEAR  ? &k_new_year
           : c == UI_COSTUME_EASTER    ? &k_easter
                                       : NULL;
}

static void costume_layout(void)
{
    const int32_t s = k.size;
    const bool on = k.costume != UI_COSTUME_NONE && !k.gift && !k.party && !k.ringing;
    const bool nikolaus = k.costume == UI_COSTUME_NIKOLAUS;
    const bool xmas = k.costume == UI_COSTUME_CHRISTMAS;
    const bool new_year = k.costume == UI_COSTUME_NEW_YEAR, easter = k.costume == UI_COSTUME_EASTER;
    static const lv_image_dsc_t *const k_hat[PET_STAGE_COUNT][WITCH_LAYERS] = {
        {&icon_witchhat_rim_96, &icon_witchhat_96, &icon_witchhat_band_11,
         &icon_witchhat_buckle_14},
        {&icon_witchhat_rim_112, &icon_witchhat_112, &icon_witchhat_band_12,
         &icon_witchhat_buckle_16},
        {&icon_witchhat_rim_128, &icon_witchhat_128, &icon_witchhat_band_14,
         &icon_witchhat_buckle_18},
    };
    static const uint32_t k_witch_color[WITCH_LAYERS] = {
        UI_COLOR_WITCH_RIM, UI_COLOR_WITCH, UI_COLOR_WITCH_BAND, UI_COLOR_WITCH_BUCKLE};
    static const int16_t k_at[WITCH_LAYERS][2] = {{0, 0}, {0, 0}, {150, 435}, {260, 425}};
    const body_costume_t *bc = body_costume(k.costume);
    const int32_t hs = (int32_t)k_hat[k.stage][0]->header.w;             /* the hat's square */
    const int32_t hx = s / 2 - hs / 2 + REL(s, 40), hy = -hs * 84 / 100; /* brim on the top */
    for (int i = 0; i < WITCH_LAYERS; i++) {
        const lv_image_dsc_t *img = bc ? bc->img[k.stage][i] : k_hat[k.stage][i];
        if (!img) { /* this costume has fewer layers */
            lv_obj_set_hidden(k.witch[i], true);
            continue;
        }
        const int32_t w = (int32_t)img->header.w, h = (int32_t)img->header.h;
        lv_image_set_src(k.witch[i], img);
        lv_obj_set_style_image_recolor(k.witch[i],
                                       lv_color_hex(bc ? bc->color[i] : k_witch_color[i]), 0);
        if (bc) {
            place_part_at(k.witch[i], bc->at[i][0] * s / 215, bc->at[i][1] * s / 215, w, h, BODY_X,
                          BODY_Y);
        } else {
            place_part_at(k.witch[i], hx + hs * k_at[i][0] / 640, hy + hs * k_at[i][1] / 640, w, h,
                          BODY_X, BODY_Y);
        }
        lv_image_set_pivot(k.witch[i], w / 2, h / 2);
        lv_image_set_rotation(k.witch[i], k.orient * 900);
        lv_obj_set_hidden(k.witch[i], !on);
    }
    /* the two beside it (bats, boots, presents, fireworks, eggs), upper left and right of the
     * middle, clear of the body */
    lv_obj_set_pos(k.bat[0], BODY_X - REL(s, 550), BODY_Y - REL(s, 50));
    lv_obj_set_pos(k.bat[1], BODY_X + s + REL(s, 300), BODY_Y + REL(s, 400));
    static const uint32_t k_gift[2][2] = {{UI_COLOR_GIFT_RED, UI_COLOR_GIFT_GOLD},
                                          {UI_COLOR_GIFT_GREEN, UI_COLOR_GIFT_RED}};
    static const uint32_t k_firework[2] = {UI_COLOR_FIREWORK_PINK, UI_COLOR_FIREWORK_BLUE};
    static const uint32_t k_egg[2][2] = {{UI_COLOR_EGG_BLUE, UI_COLOR_GIFT_GOLD},
                                         {UI_COLOR_EGG_PINK, 0xFFFFFF}};
    static const lv_image_dsc_t *const k_egg_paint[2] = {&icon_egg_zigzag_40, &icon_egg_dots_40};
    for (int i = 0; i < 2; i++) {
        lv_image_set_src(k.bat[i], xmas       ? &icon_gift_40
                                   : nikolaus ? &icon_boot_58
                                   : new_year ? &icon_firework_40
                                   : easter   ? &icon_egg_40
                                              : &icon_bat_40);
        lv_obj_set_style_image_recolor(k.bat[i],
                                       lv_color_hex(xmas       ? k_gift[i][0]
                                                    : nikolaus ? UI_COLOR_SANTA
                                                    : new_year ? k_firework[i]
                                                    : easter   ? k_egg[i][0]
                                                               : UI_COLOR_BAT),
                                       0);
        /* the present's ribbon, the egg's paint or the boot's fur cuff on it */
        lv_image_set_src(k.ribbon[i], easter     ? k_egg_paint[i]
                                      : nikolaus ? &icon_boot_cuff_9
                                                 : &icon_gift_ribbon_40);
        lv_obj_set_style_image_recolor(k.ribbon[i],
                                       lv_color_hex(easter     ? k_egg[i][1]
                                                    : nikolaus ? UI_COLOR_SANTA_FUR
                                                               : k_gift[i][1]),
                                       0);
        lv_obj_set_pos(k.ribbon[i], 0, nikolaus ? 13 : 0); /* the cuff's area in boot.svg */
        lv_obj_set_hidden(k.ribbon[i], !xmas && !easter && !nikolaus);
        for (int t = 0; t < 2; t++) {
            lv_obj_set_hidden(k.treat[i][t], !nikolaus);
        }
        lv_obj_set_hidden(k.bat[i], !on);
    }
}

bool ui_costume_days(ui_costume_t c, int32_t year, uint8_t *month, uint8_t *day, uint8_t *days)
{
    if (c == UI_COSTUME_EASTER) { /* Easter Sunday and Monday (user, 2026-11-02) */
        timeutil_easter(year, month, day);
        *days = 2;
        return true;
    }
    static const uint8_t k_days[UI_COSTUME_COUNT][3] = {
        [UI_COSTUME_HALLOWEEN] = {10, 31, 1}, /* user, 2026-10-31 */
        [UI_COSTUME_NIKOLAUS] = {12, 6, 1},   /* user, 2026-11-01 */
        [UI_COSTUME_CHRISTMAS] = {12, 24, 3}, /* user, 2026-11-01 */
        [UI_COSTUME_NEW_YEAR] = {12, 31, 1},  /* user, 2026-11-02 */
    };
    if (c <= UI_COSTUME_NONE || c >= UI_COSTUME_COUNT || !k_days[c][0]) {
        return false;
    }
    *month = k_days[c][0];
    *day = k_days[c][1];
    *days = k_days[c][2];
    return true;
}

static void bats_fly(bool on)
{
    for (int i = 0; i < 2; i++) {
        lv_anim_delete(k.bat[i], set_ty);
        set_ty(k.bat[i], 0);
        if (on) { /* hovering up and down, each at its own pace */
            anim(k.bat[i], set_ty, -6, 6, i ? 1900 : 1500, LV_ANIM_REPEAT_INFINITE, true,
                 lv_anim_path_ease_in_out);
        }
    }
}

static void apply_size(void);
static void ring_layout(void);

void ui_kuboli_set_costume(ui_costume_t costume)
{
    if (!k.initialized || costume == k.costume) {
        return;
    }
    k.costume = costume;
    apply_size();
    bats_fly(costume != UI_COSTUME_NONE);
}

static void apply_size(void)
{
    const int32_t s = k.size = k_body_size[k.stage];
    k.top_pad = REL(s, 220);
    /* the root clipped the hat when Kuboli lay on its head (user, 2026-10-21); the body stays
     * where it was, the root only grows downwards */
    k.bottom_pad = REL(s, 450) & ~1; /* even: the root centre moves by half of it */
    /* the hat lies ~0.4 S beside the body when fallen over, the birthday cake ~0.6 S */
    k.side_pad = REL(s, 360);
    lv_obj_set_size(k.root, s + 120 + 2 * k.side_pad, s + 90 + k.top_pad + k.bottom_pad);
    lv_obj_set_size(k.body, s, s);
    lv_obj_set_pos(k.body, BODY_X, BODY_Y);
    const int32_t radius = REL(s, k_face[k.stage].radius);
    lv_obj_set_style_radius(k.body, radius, 0);
    lv_obj_set_size(k.halo, s + 24, s + 24);
    lv_obj_set_pos(k.halo, BODY_X - 12, BODY_Y - 12);
    lv_obj_set_style_radius(k.halo, radius + 12, 0);
    const bool pouches = k_theme[k.theme].pouches; /* hamster: big cheek pouches */
    for (int i = 0; i < 2; i++) {                  /* cheeks below the outer corners of the eyes */
        if (pouches) {
            place_part(k.cheek[i], REL(s, i ? 740 : 20), REL(s, 580), REL(s, 240), REL(s, 160));
        } else {
            place_part(k.cheek[i], REL(s, i ? 790 : 40), REL(s, 650), REL(s, 170), REL(s, 95));
        }
        lv_obj_set_style_bg_opa(k.cheek[i], pouches ? 140 : 110, 0);
        if (k_face[k.stage].cheeks || pouches || k.ringing) { /* rosy while it laughs */
            lv_obj_set_hidden(k.cheek[i], false);
        } else {
            lv_obj_set_hidden(k.cheek[i], true);
        }
    }
    const int32_t cd = REL(s, 340); /* the curl: half a ring rising from the top edge */
    lv_obj_set_size(k.curl, cd, cd);
    lv_obj_set_style_arc_width(k.curl, LV_MAX(4, REL(s, 65)), LV_PART_INDICATOR);
    place_part_at(k.curl, s / 2 - cd + REL(s, 30), -cd / 2 + REL(s, 30), cd, cd, BODY_X, BODY_Y);
    arc_angles(k.curl, 150, 330); /* a hook-shaped lock of hair, open at the bottom */
    /* the party hat sits on the head (upright only); the baby curl hides under it */
    /* about 45 % of the body width at every stage (user: the hat looked too big on the child) */
    const lv_image_dsc_t *hat = k.stage == PET_STAGE_BABY    ? &icon_partyhat_64
                                : k.stage == PET_STAGE_CHILD ? &icon_partyhat_80
                                                             : &icon_partyhat_96;
    lv_image_set_src(k.hat, hat);
    /* the hat sits on the head and turns with the face when Kuboli has fallen over (user,
     * 2026-10-21); the icon is square, so place_part_at() keeps its size */
    const int32_t hw = (int32_t)hat->header.w, hh = (int32_t)hat->header.h;
    place_part_at(k.hat, s / 2 - hw / 2 + REL(s, 140), -hh * 85 / 100, hw, hh, BODY_X, BODY_Y);
    lv_image_set_pivot(k.hat, hw / 2, hh / 2);
    lv_image_set_rotation(k.hat, k.orient * 900);
    if (k.party && !k.gift && !k.ringing) { /* the bells take the head while it rings */
        lv_obj_set_hidden(k.hat, false);
    } else {
        lv_obj_set_hidden(k.hat, true);
    }
    costume_layout();
    /* the baby keeps its curl under the party hat (user, 2026-10-21); under a costume hat it
     * may hide (user, 2026-10-31 and 2026-11-01) */
    if (k_face[k.stage].curl && !k.gift && !k.ringing && k_theme[k.theme].ears == EARS_NONE &&
        lv_obj_is_hidden(k.witch[0])) {
        lv_obj_set_hidden(k.curl, false);
    } else {
        lv_obj_set_hidden(k.curl, true);
    }
    layout_theme();
    place_part(k.shine, REL(s, 70), REL(s, 50), REL(s, 860), REL(s, 310)); /* light from above */
    lv_obj_set_style_radius(k.shine, LV_RADIUS_CIRCLE, 0);
    /* dirt spots (x, y, size in permille of the body), clear of eyes and mouth */
    static const int16_t k_spot[DIRT_SPOTS][3] = {
        {60, 600, 200}, {720, 700, 170}, {660, 90, 150}, {120, 140, 120}, {420, 840, 130}};
    for (int i = 0; i < DIRT_SPOTS; i++) {
        place_part(k.dirt_spot[i], REL(s, k_spot[i][0]), REL(s, k_spot[i][1]), REL(s, k_spot[i][2]),
                   REL(s, k_spot[i][2] * 4 / 5));
    }
    above_right(k.bubble, 50, 30);
    /* clear of the corner, and of floppy ears that hang out beside the head */
    const int32_t ear_out =
        k_theme[k.theme].ears == EARS_FLOPPY ? -REL(s, k_ear_box[EARS_FLOPPY][0]) : 0;
    above_right(k.zzz, 36 + ear_out, 20);
    lv_obj_set_size(k.touch, s + 120, s + 90);
    lv_obj_set_pos(k.touch, k.side_pad,
                   k.top_pad); /* the need bar above stays free for its touches */
    lv_obj_align(k.root, LV_ALIGN_CENTER, 0, k.pos_y - k.top_pad / 2 + k.bottom_pad / 2);
    if (k.gift) {
        box_layout();
    }
    ring_layout();
}

static void blink_cb(lv_timer_t *t)
{
    (void)t;
    lv_timer_set_period(k.blink, 2500 + (lv_rand(0, 3500)));
    if (k.reacting || k.eyes != EYES_OPEN) {
        return;
    }
    layout_eyes(EYES_CLOSED);
    k.eyes = EYES_OPEN; /* reopened by the react_end timer below */
    lv_timer_reset(k.react_end);
    lv_timer_set_period(k.react_end, 140);
    lv_timer_resume(k.react_end);
}

static void react_end_cb(lv_timer_t *t)
{
    lv_timer_pause(t);
    k.reacting = false;
    apply_face();
}

static lv_obj_t *plain(lv_obj_t *parent, uint32_t color)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

/* one recoloured costume part in the root, hidden until a costume shows it */
static lv_obj_t *costume_image(uint32_t color)
{
    lv_obj_t *o = lv_image_create(k.root);
    lv_obj_set_style_image_recolor(o, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_clickable(o, false);
    lv_obj_set_hidden(o, true);
    return o;
}

lv_obj_t *ui_kuboli_create(lv_obj_t *parent)
{
    k.root = lv_obj_create(parent);
    lv_obj_remove_style_all(k.root);
    lv_obj_set_scrollable(k.root, false);
    lv_obj_set_overflow_visible(k.root, true); /* theme ears when upside down */
    ui_mark_offset(k.root);                    /* slides with the tilt */
    /* the root reaches up into the need bar (room for raised hands) and swallowed the long
     * press for the parents' menu; touches on Kuboli go to k.touch */
    lv_obj_set_clickable(k.root, false);

    /* the "glow" of the logo: a faint larger shape behind the body. A real shadow (blur) costs
     * ~70 ms per frame in the software renderer on the ESP32-S3 (measured, docs/hardware.md). */
    k.halo = plain(k.root, UI_COLOR_BODY_BOTTOM);
    lv_obj_set_style_bg_opa(k.halo, HALO_OPA, 0);
    /* temporary arms for greeting (user idea), behind the body until they are needed; each
     * ends in a mitten hand: palm, thumb towards the head and three finger tips */
    for (int i = 0; i < 2; i++) {
        /* a transparent box that holds the whole arm and hand, so moving it redraws all */
        k.arm[i] = plain(k.root, UI_COLOR_BODY_BOTTOM);
        lv_obj_set_style_bg_opa(k.arm[i], LV_OPA_TRANSP, 0);
        lv_obj_set_hidden(k.arm[i], true);
        k.stick[i] = plain(k.arm[i], UI_COLOR_BODY_BOTTOM);
        lv_obj_set_style_radius(k.stick[i], LV_RADIUS_CIRCLE, 0);
        for (int f = 0; f < 4; f++) {
            k.finger[i][f] = plain(k.arm[i], UI_COLOR_BODY_TOP);
            lv_obj_set_style_radius(k.finger[i][f], LV_RADIUS_CIRCLE, 0);
        }
        k.hand[i] = plain(k.arm[i], UI_COLOR_BODY_TOP);
        lv_obj_set_style_radius(k.hand[i], LV_RADIUS_CIRCLE, 0);
    }
    k.greeting = 3; /* the first greeting is one of the arm variants */
    k.forced_greeting = -1;
    k.curl = lv_arc_create(k.root); /* baby curl behind the body; follows it in set_tx/set_ty */
    lv_obj_remove_style_all(k.curl);
    lv_obj_set_clickable(k.curl, false);
    lv_obj_set_style_arc_color(k.curl, lv_color_hex(UI_COLOR_BODY_TOP), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(k.curl, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(k.curl, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(k.curl, 0, 0);
    lv_arc_set_angles(k.curl, 150, 330); /* a hook-shaped lock of hair, open at the bottom */
    for (int i = 0; i < 2; i++) {        /* theme ears behind the head: round or pointy */
        k.ear_back[i] = plain(k.root, UI_COLOR_BODY_BOTTOM);
        lv_obj_set_style_radius(k.ear_back[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_user_data(k.ear_back[i], (void *)(uintptr_t)i);
        lv_obj_add_event_cb(k.ear_back[i], pointy_ear_draw_cb, LV_EVENT_DRAW_MAIN, &k.orient);
        k.ear_in[i] = plain(k.ear_back[i], UI_COLOR_EAR_IN);
        lv_obj_set_style_radius(k.ear_in[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.ear_back[i], true);
    }
    for (int i = 0; i < STREAKS; i++) { /* speed streaks trail behind the body */
        k.streak[i] = plain(k.root, UI_COLOR_STREAK);
        lv_obj_set_style_bg_grad_color(k.streak[i], lv_color_hex(UI_COLOR_STREAK), 0);
        lv_obj_set_style_radius(k.streak[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.streak[i], true);
    }
    k.body = plain(k.root, UI_COLOR_BODY_TOP);
    lv_obj_set_style_bg_grad_color(k.body, lv_color_hex(UI_COLOR_BODY_BOTTOM), 0);
    lv_obj_set_style_bg_grad_dir(k.body, LV_GRAD_DIR_VER, 0);
    for (int i = 0; i < 2; i++) { /* floppy puppy ears hang in front of the head */
        k.ear_front[i] = plain(k.root, UI_COLOR_PUPPY_EAR);
        lv_obj_set_style_radius(k.ear_front[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.ear_front[i], true);
    }

    k.shine = plain(k.body, 0xFFFFFF);
    lv_obj_set_style_bg_opa(k.shine, 56, 0); /* .22 like the logo */
    for (int i = 0; i < DIRT_SPOTS; i++) {   /* shown when Kuboli needs a wash (user, 2026-10-18) */
        k.dirt_spot[i] = plain(k.body, UI_COLOR_DIRT);
        lv_obj_set_style_radius(k.dirt_spot[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.dirt_spot[i], true);
    }
    for (int i = 0; i < 2; i++) {
        k.cheek[i] = plain(k.body, UI_COLOR_CHEEK);
        lv_obj_set_style_radius(k.cheek[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(k.cheek[i], 110, 0);
    }
    for (int i = 0; i < 2; i++) {
        k.eye[i] = plain(k.body, UI_COLOR_FACE);
        lv_obj_set_style_radius(k.eye[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_color(k.eye[i], lv_color_hex(UI_COLOR_FACE), 0);
        k.spark[i] = plain(k.body, 0xFFFFFF);
        lv_obj_set_style_radius(k.spark[i], LV_RADIUS_CIRCLE, 0);
    }
    k.nose = plain(k.body, UI_COLOR_FACE); /* theme parts; the mouth line covers their tops */
    lv_obj_set_style_radius(k.nose, LV_RADIUS_CIRCLE, 0);
    for (int i = 0; i < 4; i++) {
        k.whisker[i] = plain(k.body, UI_COLOR_FACE);
        lv_obj_set_style_bg_opa(k.whisker[i], 200, 0);
        lv_obj_set_style_radius(k.whisker[i], LV_RADIUS_CIRCLE, 0);
    }
    k.incisors = plain(k.body, 0xFFFFFF);
    lv_obj_set_style_radius(k.incisors, 3, 0);
    k.teeth_gap = plain(k.body, UI_COLOR_FACE);
    k.tongue = plain(k.body, UI_COLOR_TONGUE);
    lv_obj_set_style_radius(k.tongue, LV_RADIUS_CIRCLE, 0);
    k.mouth = lv_arc_create(k.body);
    lv_obj_remove_style_all(k.mouth);
    lv_obj_set_clickable(k.mouth, false);
    lv_obj_set_style_arc_color(k.mouth, lv_color_hex(UI_COLOR_FACE), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(k.mouth, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(k.mouth, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(k.mouth, 0, 0);
    k.mouth_o = plain(k.body, UI_COLOR_FACE);
    lv_obj_set_style_radius(k.mouth_o, LV_RADIUS_CIRCLE, 0);
    /* the teeth while brushing, in the mouth's place (user, 2026-11-03) */
    k.grin = plain(k.body, UI_COLOR_FACE);
    lv_obj_set_style_bg_opa(k.grin, LV_OPA_TRANSP, 0);
    k.grin_back = plain(k.grin, UI_COLOR_FACE);
    lv_obj_set_style_radius(k.grin_back, LV_RADIUS_CIRCLE, 0);
    ui_mark_free(k.grin_back, true); /* the baby's: the frame cuts off its upper half */
    k.grin_tongue = plain(k.body, UI_COLOR_TONGUE);
    lv_obj_set_style_radius(k.grin_tongue, LV_RADIUS_CIRCLE, 0);
    for (int i = 0; i < 2; i++) {
        k.grin_teeth[i] = plain(k.body, 0xFFFFFF);
    }
    for (int i = 0; i < GRIN_LINES; i++) {
        k.grin_line[i] = plain(k.body, UI_COLOR_TOOTH_LINE);
    }
    for (int i = 0; i < 2; i++) {
        k.grin_film[i] = plain(k.body, UI_COLOR_TOOTH_FILM);
    }
    for (int i = 0; i < GRIN_SPOTS; i++) {
        k.grin_spot[i] = plain(k.body, UI_COLOR_TOOTH_SPOT);
        lv_obj_set_style_radius(k.grin_spot[i], LV_RADIUS_CIRCLE, 0);
    }
    for (int i = 0; i < 3; i++) {
        k.sparkle[i] = lv_image_create(k.body);
        lv_image_set_src(k.sparkle[i], i ? &icon_sparkle_12 : &icon_sparkle_18);
        lv_obj_set_style_image_recolor(k.sparkle[i], lv_color_hex(UI_COLOR_SPARKLE), 0);
        lv_obj_set_style_image_recolor_opa(k.sparkle[i], LV_OPA_COVER, 0);
        lv_obj_set_clickable(k.sparkle[i], false);
    }
    k.teeth_dirt = 255;
    layout_grin(false, false);

    k.bubble = plain(k.root, UI_COLOR_PANEL);
    lv_obj_set_size(k.bubble, 64, 64);
    lv_obj_set_style_radius(k.bubble, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(k.bubble, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_border_width(k.bubble, 2, 0);
    k.bubble_icon = lv_image_create(k.bubble);
    lv_obj_center(k.bubble_icon);
    lv_obj_set_style_image_recolor_opa(k.bubble_icon, LV_OPA_COVER, 0);

    for (int i = 0; i < STREAKS; i++) { /* impact lines at the new floor, in front */
        k.impact[i] = lv_line_create(k.root);
        lv_obj_set_style_line_color(k.impact[i], lv_color_hex(UI_COLOR_STREAK), 0);
        lv_obj_set_style_line_rounded(k.impact[i], true, 0);
        lv_obj_set_clickable(k.impact[i], false);
        lv_obj_set_hidden(k.impact[i], true);
    }
    k.zzz = lv_label_create(k.root);
    lv_label_set_text(k.zzz, "z Z");
    lv_obj_set_style_text_color(k.zzz, lv_color_hex(UI_COLOR_MUTED), 0);
    lv_obj_set_style_text_font(k.zzz, &kuboli_font_24, 0);
    for (int i = 0; i < CRUMBS; i++) { /* apple crumbs while munching, in front of the body */
        k.crumb[i] = plain(k.root, UI_COLOR_CRUMB);
        lv_obj_set_style_radius(k.crumb[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.crumb[i], true);
    }
    for (int i = 0; i < HEARTS; i++) {
        k.heart[i] = lv_image_create(k.root);
        lv_image_set_src(k.heart[i], &icon_heart_40);
        lv_obj_set_style_image_recolor(k.heart[i], lv_color_hex(UI_COLOR_HEART), 0);
        lv_obj_set_style_image_recolor_opa(k.heart[i], LV_OPA_COVER, 0);
        lv_obj_set_hidden(k.heart[i], true);
    }

    k.hat = lv_image_create(k.root); /* birthday party hat, above the body */
    lv_obj_set_style_image_recolor(k.hat, lv_color_hex(UI_COLOR_HEART), 0);
    lv_obj_set_style_image_recolor_opa(k.hat, LV_OPA_COVER, 0);
    lv_obj_set_clickable(k.hat, false);
    lv_obj_set_hidden(k.hat, true);
    static const uint32_t k_witch_color[WITCH_LAYERS] = {
        UI_COLOR_WITCH_RIM, UI_COLOR_WITCH, UI_COLOR_WITCH_BAND, UI_COLOR_WITCH_BUCKLE};
    for (int i = 0; i < WITCH_LAYERS; i++) { /* the Halloween witch hat, layer by layer */
        k.witch[i] = costume_image(k_witch_color[i]);
    }
    for (int i = 0; i < 2; i++) {
        k.bat[i] = costume_image(UI_COLOR_BAT);
        lv_image_set_src(k.bat[i], &icon_bat_40);
        /* Nikolaus: a mandarin and a chocolate bar in the boot, behind its fur cuff */
        static const lv_image_dsc_t *const k_treat[2] = {&icon_mandarin_16, &icon_chocolate_16};
        static const uint32_t k_treat_color[2] = {UI_COLOR_MANDARIN, UI_COLOR_CHOCOLATE};
        static const int16_t k_treat_at[2][2] = {{3, 2}, {18, 0}}; /* their areas in boot.svg */
        for (int t = 0; t < 2; t++) {
            k.treat[i][t] = lv_image_create(k.bat[i]);
            lv_image_set_src(k.treat[i][t], k_treat[t]);
            lv_obj_set_style_image_recolor(k.treat[i][t], lv_color_hex(k_treat_color[t]), 0);
            lv_obj_set_style_image_recolor_opa(k.treat[i][t], LV_OPA_COVER, 0);
            lv_obj_set_pos(k.treat[i][t], k_treat_at[t][0], k_treat_at[t][1]);
            lv_obj_set_clickable(k.treat[i][t], false);
            lv_obj_set_hidden(k.treat[i][t], true);
        }
        /* Christmas: the present's ribbon on it, Easter the egg's paint, Nikolaus the boot's
         * fur cuff */
        k.ribbon[i] = lv_image_create(k.bat[i]);
        lv_image_set_src(k.ribbon[i], &icon_gift_ribbon_40);
        lv_obj_set_style_image_recolor_opa(k.ribbon[i], LV_OPA_COVER, 0);
        lv_obj_set_clickable(k.ribbon[i], false);
        lv_obj_set_hidden(k.ribbon[i], true);
    }

    k.box = lv_obj_create(k.root); /* pre-stage gift box, hidden once unwrapped */
    lv_obj_remove_style_all(k.box);
    lv_obj_set_scrollable(k.box, false);
    lv_obj_set_clickable(k.box, false);
    k.box_base = plain(k.box, UI_COLOR_BOX);
    lv_obj_set_style_radius(k.box_base, 10, 0);
    k.box_band = plain(k.box, UI_COLOR_RIBBON);
    k.box_lid = plain(k.box, UI_COLOR_BOX_LID);
    lv_obj_set_style_radius(k.box_lid, 10, 0);
    k.lid_band = plain(k.box_lid, UI_COLOR_RIBBON);
    for (int i = 0; i < 2; i++) {
        k.bow[i] = lv_arc_create(k.box);
        lv_obj_remove_style_all(k.bow[i]);
        lv_obj_set_clickable(k.bow[i], false);
        lv_obj_set_style_arc_color(k.bow[i], lv_color_hex(UI_COLOR_RIBBON), LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(k.bow[i], true, LV_PART_INDICATOR);
        lv_obj_set_style_arc_opa(k.bow[i], LV_OPA_COVER, LV_PART_INDICATOR);
        lv_arc_set_bg_angles(k.bow[i], 0, 0);
        lv_arc_set_angles(k.bow[i], 0, 360);
    }
    lv_obj_set_hidden(k.box, true);
    k.box_wiggle = lv_timer_create(box_wiggle_cb, BOX_WIGGLE_MS, NULL);
    cake_create();

    k.blink = lv_timer_create(blink_cb, 3000, NULL);
    k.react_end = lv_timer_create(react_end_cb, REACT_MS, NULL);
    lv_timer_pause(k.react_end);
    k.ring_rest = lv_timer_create(ring_rest_cb, RING_BURST_MS, NULL);
    lv_timer_pause(k.ring_rest);
    k.glide = lv_timer_create(glide_cb, 16, NULL);
    lv_timer_pause(k.glide);

    k.stage = PET_STAGE_BABY;
    k.mood = PET_MOOD_CONTENT;
    k.lowest = PET_NEED_COUNT;
    k.touch = lv_obj_create(k.root); /* on top of everything, transparent */
    lv_obj_remove_style_all(k.touch);
    lv_obj_set_scrollable(k.touch, false);
    apply_size();
    apply_face();
    k.initialized = true;
    return k.touch;
}

void ui_kuboli_update(pet_mood_t mood, pet_stage_t stage, pet_need_t lowest_need)
{
    if (!k.initialized) {
        return;
    }
    if (stage != k.stage) {
        k.stage = stage;
        apply_size();
        k.mood = PET_MOOD_COUNT; /* force a relayout of the face */
    }
    if (mood == k.mood && lowest_need == k.lowest) {
        return;
    }
    k.mood = mood;
    k.lowest = lowest_need;
    if (!k.reacting) {
        apply_face();
    }
}

/* glance timeline over 1800 ms: left, hold, right, hold, back to the middle */
static void look_cb(void *obj, int32_t t)
{
    (void)obj;
    int32_t v;
    if (t < 300) {
        v = -800 * t / 300;
    } else if (t < 800) {
        v = -800;
    } else if (t < 1200) {
        v = -800 + 1600 * (t - 800) / 400;
    } else if (t < 1500) {
        v = 800;
    } else {
        v = 800 - 800 * (t - 1500) / 300;
    }
    k.look = (int16_t)v;
    layout_eyes(k.eyes);
}

bool ui_kuboli_busy(void)
{
    return k.reacting || k.upside;
}

uint8_t ui_kuboli_orient(void)
{
    return k.orient;
}

bool ui_kuboli_upside(void)
{
    return k.upside;
}

void ui_kuboli_react(ui_react_t r)
{
    if (!k.initialized || k.gift || k.ringing || k.transforming) {
        return; /* ringing: it keeps laughing until the alarm is switched off; turning: it shows
                 * off its new look afterwards */
    }
    k.reacting = true;
    uint32_t duration = REACT_MS;
    lv_anim_delete(k.mouth_o, NULL); /* a new reaction ends the chewing */
    lv_anim_delete(k.root, look_cb);
    k.look = 0;
    lv_anim_delete(k.body, set_tx);
    lv_anim_delete(k.body, set_ty);
    set_tx(k.body, 0);
    set_ty(k.body, 0);
    lv_obj_set_hidden(k.zzz, true);
    lv_obj_set_hidden(k.bubble, true);
    switch (r) {
    case UI_REACT_EAT: /* munching: the mouth opens and closes, crumbs fall (user) */
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_O);
        chew();
        anim(k.body, set_ty, 0, -6, CHEW_MS, CHEWS * 2 - 1, true, lv_anim_path_ease_out);
        duration = CHEW_MS * 2 * CHEWS + 200;
        break;
    case UI_REACT_PLAY:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_BIG);
        anim(k.body, set_ty, 0, -30, 260, 1, true, lv_anim_path_ease_out);
        break;
    case UI_REACT_WASH:
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_SMILE);
        shake(14, 120, 4);
        break;
    case UI_REACT_PET:
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_BIG);
        anim(k.body, set_ty, 0, 6, 300, 1, true, lv_anim_path_ease_in_out);
        break;
    case UI_REACT_STROKE:
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_BIG);
        anim(k.body, set_ty, 0, 5, 260, 2, true, lv_anim_path_ease_in_out);
        hearts();
        break;
    case UI_REACT_TICKLE:
        layout_eyes(EYES_CLOSED);
        layout_mouth(MOUTH_O);
        shake(12, 70, 6);
        anim(k.body, set_ty, 0, -8, 140, 3, true, lv_anim_path_ease_out);
        break;
    case UI_REACT_WAKE:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_O);
        anim(k.body, set_ty, 0, -20, 200, 1, true, lv_anim_path_ease_out);
        break;
    case UI_REACT_LOOK:
        layout_eyes(EYES_OPEN);
        layout_mouth(k.mood == PET_MOOD_HAPPY ? MOUTH_BIG : MOUTH_SMILE);
        anim(k.root, look_cb, 0, 1800, 1800, 1, false, lv_anim_path_linear);
        duration = 1900;
        break;
    case UI_REACT_HOP:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_BIG);
        anim(k.body, set_ty, 0, -22, 180, 2, true, lv_anim_path_ease_out);
        break;
    case UI_REACT_YAWN:
        layout_eyes(EYES_HALF);
        layout_mouth(MOUTH_O);
        place_part(k.mouth_o, k.size / 2 - REL(k.size, OPEN(85)), /* wide open */
                   REL(k.size, MOUTH_Y) - REL(k.size, OPEN(95)), REL(k.size, OPEN(170)),
                   REL(k.size, OPEN(190)));
        anim(k.body, set_ty, 0, 4, 800, 1, true, lv_anim_path_ease_in_out);
        duration = 1700;
        break;
    case UI_REACT_WIGGLE:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_SMILE);
        shake(6, 160, 3);
        break;
    case UI_REACT_GREET:
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_BIG);
        greet();
        duration = WAVE_MS + 100;
        break;
    case UI_REACT_GREET_NEEDY: /* "hello ... I need something" */
        layout_eyes(EYES_OPEN);
        layout_mouth(MOUTH_O);
        k.arm_mode = ARM_SLOW;
        arm_up(0);                       /* the left hand: the bubble on the right stays free */
        if (k.lowest < PET_NEED_COUNT) { /* show what is missing */
            lv_obj_set_hidden(k.bubble, false);
            anim(k.bubble, set_ty, 0, -12, 250, 3, true, lv_anim_path_ease_out);
        }
        duration = WAVE_MS + 100;
        break;
    case UI_REACT_BRUSHED: /* shiny teeth: a beaming grin, the teeth sparkle, hearts rise */
        layout_eyes(EYES_OPEN);
        k.teeth_dirt = 0;
        layout_mouth(MOUTH_TEETH);
        for (int i = 0; i < 3; i++) {
            show(k.sparkle[i], true);
            anim(k.sparkle[i], sparkle_opa, LV_OPA_COVER, LV_OPA_20, 200 + 60 * i, 3, true,
                 lv_anim_path_ease_in_out);
        }
        anim(k.body, set_ty, 0, -14, 200, 2, true, lv_anim_path_ease_out);
        hearts();
        duration = 1500;
        break;
    case UI_REACT_GREET_SAD:
        layout_eyes(EYES_HALF);
        layout_mouth(MOUTH_FROWN);
        k.arm_mode = ARM_TIRED;
        arm_up(1);
        duration = WAVE_MS + 100;
        break;
    case UI_REACT_NO:
    default:
        layout_eyes(k.mood == PET_MOOD_SLEEPING ? EYES_CLOSED : EYES_HALF);
        layout_mouth(MOUTH_FLAT);
        shake(10, 90, 3);
        break;
    }
    lv_timer_set_period(k.react_end, duration);
    lv_timer_reset(k.react_end);
    lv_timer_resume(k.react_end);
}

ui_kuboli_look_t ui_kuboli_look(pet_theme_t t, pet_stage_t stage)
{
    if (t >= PET_THEME_COUNT) {
        t = PET_THEME_CLASSIC;
    }
    if (stage >= PET_STAGE_COUNT) {
        stage = PET_STAGE_ADULT;
    }
    return (ui_kuboli_look_t){.top = k_theme[t].top,
                              .bottom = k_theme[t].bottom,
                              .size = k_body_size[stage],
                              .radius_permille = k_face[stage].radius};
}

void ui_kuboli_set_blink(bool on)
{
    if (!k.initialized) {
        return;
    }
    if (on) {
        lv_timer_resume(k.blink);
    } else {
        lv_timer_pause(k.blink);
    }
}

/* Slides glide to their target every frame; tilt input only moves the target (10 Hz). */
static int16_t glide(int16_t cur, int16_t target)
{
    const int16_t d = (int16_t)(target - cur);
    if (d == 0) {
        return cur;
    }
    const int16_t step = (int16_t)(d / 5);
    return (int16_t)(cur + (step ? step : (d > 0 ? 1 : -1)));
}

static void place(void)
{
    /* the slide towards the top edge only makes sense upright; fallen, the face stays put */
    const int16_t ty = k.upside && k.orient == 0 ? -UPSIDE_SLIDE_PX : k.slide_y;
    k.pos_x = glide(k.pos_x, k.slide_x);
    k.pos_y = glide(k.pos_y, ty);
    lv_obj_set_style_translate_x(k.root, k.pos_x, 0);
    lv_obj_align(k.root, LV_ALIGN_CENTER, 0, k.pos_y - k.top_pad / 2 + k.bottom_pad / 2);
    if (k.pos_x == k.slide_x && k.pos_y == ty) {
        lv_timer_pause(k.glide);
    }
}

static void glide_cb(lv_timer_t *t)
{
    (void)t;
    place();
}

static void start_glide(void)
{
    lv_timer_resume(k.glide);
}

void ui_kuboli_set_gaze(int16_t gaze, int16_t gaze_y, int16_t slide_x, int16_t slide_y)
{
    if (!k.initialized ||
        (gaze == k.gaze && gaze_y == k.gaze_y && slide_x == k.slide_x && slide_y == k.slide_y)) {
        return;
    }
    k.gaze = gaze;
    k.gaze_y = gaze_y;
    k.slide_x = slide_x;
    k.slide_y = slide_y;
    start_glide();
    if (!k.reacting && !k.upside) {
        layout_eyes(k.eyes); /* keeps the current eye shape, moves it */
    }
}

void ui_kuboli_set_upside(bool upside)
{
    if (!k.initialized || upside == k.upside) {
        return;
    }
    k.upside = upside;
    k.reacting = false;
    start_glide();
    apply_face();
}

void ui_kuboli_set_anticipate(ui_anticipate_t a)
{
    if (!k.initialized || a == k.anticipate) {
        return;
    }
    k.anticipate = a;
    if (a != UI_ANTICIPATE_NONE && k.reacting) {
        /* an apple, soap or toothbrush coming close ends whatever Kuboli was doing (e.g. an
         * idle glance), so it reacts to the child at once */
        lv_timer_pause(k.react_end);
        lv_anim_delete(k.root, look_cb);
        k.look = 0;
        k.reacting = false;
    }
    if (!k.reacting) {
        apply_face();
    }
}

/* ---- pre-stage: the gift box (user, 2026-10-19) ---------------------------------------- */

static void box_layout(void)
{
    const int32_t s = k.size;
    const int32_t w = REL(s, 1150), h = REL(s, 800), lid_h = REL(s, 230);
    /* headroom inside the box object: the hopping lid and bow stay within it (a child moved
     * out of its translated parent was clipped despite OVERFLOW_VISIBLE) */
    const int32_t room = REL(s, 900);
    const int32_t lid_y = room, base_y = room + lid_h - REL(s, 30);
    lv_obj_set_size(k.box, w + REL(s, 120), base_y + h);
    lv_obj_set_pos(k.box, BODY_X + s / 2 - lv_obj_get_width(k.box) / 2, BODY_Y + s - base_y - h);
    lv_obj_set_size(k.box_base, w, h);
    lv_obj_set_pos(k.box_base, REL(s, 60), base_y);
    lv_obj_set_size(k.box_band, REL(s, 160), h);
    lv_obj_set_pos(k.box_band, REL(s, 60) + w / 2 - REL(s, 80), base_y);
    lv_obj_set_size(k.box_lid, w + REL(s, 120), lid_h);
    lv_obj_set_pos(k.box_lid, 0, lid_y);
    lv_obj_set_size(k.lid_band, REL(s, 160), lid_h);
    lv_obj_set_pos(k.lid_band, w / 2 + REL(s, 60) - REL(s, 80), 0);
    for (int i = 0; i < 2; i++) { /* the bow: two rings on the lid */
        const int32_t d = REL(s, 300);
        lv_obj_set_size(k.bow[i], d, d);
        lv_obj_set_style_arc_width(k.bow[i], LV_MAX(4, REL(s, 70)), LV_PART_INDICATOR);
        lv_obj_set_pos(k.bow[i], lv_obj_get_width(k.box) / 2 + (i ? REL(s, 10) : -d - REL(s, 10)),
                       lid_y - d + REL(s, 40));
    }
}

static void box_shake(void *obj, int32_t v)
{
    lv_obj_set_style_translate_x(obj, v, 0);
}

static void box_shake_done(lv_anim_t *a)
{
    box_shake(a->var, 0); /* the reverse ends at -7: the box stayed off to the left */
}

static void lid_hop(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, -v, 0);
    for (int i = 0; i < 2; i++) {
        lv_obj_set_style_translate_y(k.bow[i], -v, 0);
    }
}

static void box_wiggle_cb(lv_timer_t *t)
{
    lv_timer_set_period(t, BOX_WIGGLE_MS + lv_rand(0, 1400));
    if (!k.gift || k.unwrapping) {
        return;
    }
    lv_anim_t a; /* "let me out!" */
    lv_anim_init(&a);
    lv_anim_set_var(&a, k.box);
    lv_anim_set_exec_cb(&a, box_shake);
    lv_anim_set_values(&a, -7, 7);
    lv_anim_set_duration(&a, 90);
    lv_anim_set_reverse_duration(&a, 90);
    lv_anim_set_repeat_count(&a, 3);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, box_shake_done);
    lv_anim_start(&a);
    anim(k.box_lid, lid_hop, 0, REL(k.size, 120), 140, 1, true, lv_anim_path_ease_out);
}

/* v: 0..1000 over UNWRAP_SHAKE_MS: the box shakes harder and harder, the lid bounces */
static void unwrap_shake(void *obj, int32_t v)
{
    (void)obj;
    const int32_t amp = 3 + 14 * v / 1000;
    const int32_t phase = (v * 23 / 1000) & 1; /* ~23 swings */
    lv_obj_set_style_translate_x(k.box, phase ? amp : -amp, 0);
    lid_hop(k.box_lid, (v * 31 / 1000) & 1 ? REL(k.size, 60) + REL(k.size, 120) * v / 1000 : 0);
}

static void set_fade(void *obj, int32_t v)
{
    lv_obj_set_style_opa(obj, (lv_opa_t)v, 0);
}

/* the hop out of the box: its own callback, so bob() (set_ty) cannot delete it */
static void hatch_hop(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, v, 0);
}

static void hatched(void)
{
    if (!k.unwrapping) {
        return; /* already done (animation end or the safety timer) */
    }
    k.unwrapping = false;
    lv_obj_set_style_translate_y(k.root, 0, 0);
    apply_face();
    if (k.unwrapped) {
        k.unwrapped();
    }
}

static void baby_out_done(lv_anim_t *a)
{
    (void)a;
    hatched();
}

static void hatch_safety_cb(lv_timer_t *t)
{
    (void)t;
    hatched(); /* in case the hop animation was stopped: the baby must not stay "in the box" */
}

static void lid_off_done(lv_anim_t *a)
{
    (void)a;
    if (!k.gift) {
        return; /* already open (fade end or the safety timer) */
    }
    lv_obj_set_hidden(k.box, true);
    k.gift = false;
    lv_obj_set_hidden(k.body, false); /* the baby hops out */
    lv_obj_set_hidden(k.halo, false);
    apply_size();
    layout_eyes(EYES_OPEN);
    layout_mouth(MOUTH_BIG);
    lv_anim_t b;
    lv_anim_init(&b);
    lv_anim_set_var(&b, k.root);
    lv_anim_set_exec_cb(&b, hatch_hop);
    lv_anim_set_values(&b, REL(k.size, 500), 0);
    lv_anim_set_duration(&b, 600);
    lv_anim_set_path_cb(&b, lv_anim_path_overshoot);
    lv_anim_set_completed_cb(&b, baby_out_done);
    lv_anim_start(&b);
    lv_timer_t *t = lv_timer_create(hatch_safety_cb, 1500, NULL);
    lv_timer_set_repeat_count(t, 1);
    hearts();
}

static void shake_done(lv_anim_t *a)
{
    (void)a;
    lv_obj_set_style_translate_x(k.box, 0, 0);
    /* the lid flies off up and away, the box fades */
    /* not above the headroom: the box and Kuboli's root clip what leaves them */
    anim(k.box_lid, lid_hop, 0, REL(k.size, 520), 420, 0, false, lv_anim_path_ease_out);
    lv_anim_t f;
    lv_anim_init(&f);
    lv_anim_set_var(&f, k.box);
    lv_anim_set_exec_cb(&f, set_fade);
    lv_anim_set_values(&f, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_duration(&f, 420);
    lv_anim_set_completed_cb(&f, lid_off_done);
    lv_anim_start(&f);
}

void ui_kuboli_set_party(bool party)
{
    if (!k.initialized || party == k.party) {
        return;
    }
    k.party = party;
    apply_size();
}

void ui_kuboli_set_gift(bool in_gift)
{
    if (!k.initialized || in_gift == k.gift || k.unwrapping) {
        return;
    }
    k.gift = in_gift;
    if (in_gift) {
        lv_anim_delete(k.root, set_ty);
        lv_obj_set_style_translate_y(k.root, 0, 0);
        lv_obj_set_hidden(k.body, true);
        lv_obj_set_hidden(k.halo, true);
        lv_obj_set_hidden(k.curl, true);
        for (int i = 0; i < 2; i++) {
            lv_obj_set_hidden(k.ear_back[i], true);
            lv_obj_set_hidden(k.ear_front[i], true);
        }
        lv_obj_set_hidden(k.bubble, true);
        lv_obj_set_hidden(k.zzz, true);
        set_fade(k.box, LV_OPA_COVER);
        lid_hop(k.box_lid, 0);
        box_layout();
        lv_obj_set_hidden(k.box, false);
    } else {
        lv_obj_set_hidden(k.box, true);
        lv_obj_set_hidden(k.body, false);
        lv_obj_set_hidden(k.halo, false);
        apply_size();
        apply_face();
    }
}

static void unwrap_safety_cb(lv_timer_t *t)
{
    (void)t;
    if (k.unwrapping && k.gift) {
        lid_off_done(NULL); /* the shake or fade was stopped: open the box anyway */
    }
}

void ui_kuboli_unwrap(void (*done)(void))
{
    if (!k.initialized || !k.gift || k.unwrapping) {
        return;
    }
    k.unwrapping = true;
    k.unwrapped = done;
    lv_anim_delete(k.box, NULL);
    lv_anim_delete(k.box_lid, NULL);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, k.box);
    lv_anim_set_exec_cb(&a, unwrap_shake);
    lv_anim_set_values(&a, 0, 1000);
    lv_anim_set_duration(&a, UNWRAP_SHAKE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, shake_done);
    lv_anim_start(&a);
    lv_timer_t *t = lv_timer_create(unwrap_safety_cb, UNWRAP_SHAKE_MS + 1200, NULL);
    lv_timer_set_repeat_count(t, 1);
}

bool ui_kuboli_gift_wiggling(void)
{
    return k.gift && lv_anim_get(k.box, box_shake) != NULL;
}

bool ui_kuboli_unwrapping(void)
{
    return k.unwrapping;
}

/* Falling over (user: "a better plop"): the body first tips towards the new floor, then the
 * face is laid out turned and the body lands with squash and stretch. Only sizes and positions
 * change, no transform, so no full-size layer is needed. */
#define TIP_MS 520 /* user, 2026-10-30: twice as slow as before, the tip is easy to follow */
#define TIP_PX 16
#define LAND_MS 780
static const int8_t k_floor_dx[4] = {0, -1, 0, 1}, k_floor_dy[4] = {1, 0, -1, 0};
static uint8_t s_fall_to;
static void (*s_landed)(uint8_t quarter_turns, bool settled);

void ui_kuboli_set_landed_cb(void (*cb)(uint8_t quarter_turns, bool settled))
{
    s_landed = cb;
}

/* Speed streaks and impact lines (user, 2026-10-29, after a mockup): while tipping, three
 * streaks trail on the side Kuboli falls away from, along the fall, bright towards the body; on
 * landing they fade and three short lines spring from the new floor. */
#define STREAK_FADE_MS 300
#define IMPACT_MS 390
static const int16_t k_streak_len[STREAKS] = {420, 300, 380}; /* permille of the body */
static const int16_t k_streak_at[STREAKS] = {250, 500, 750};  /* across the body */
static lv_point_precise_t s_impact_pt[STREAKS][2];

/* v: 0..1000, the streaks' length and opacity; 0 hides them */
static void set_streaks(void *obj, int32_t v)
{
    (void)obj;
    const int32_t s = k.size, t = s / 30 + 2, gap = s / 20;
    const int32_t dx = k_floor_dx[s_fall_to], dy = k_floor_dy[s_fall_to];
    /* where the body is now: tipped, or squashed against its new floor on landing */
    const int32_t bx = lv_obj_get_style_x(k.body, 0) + lv_obj_get_style_translate_x(k.body, 0);
    const int32_t by = lv_obj_get_style_y(k.body, 0) + lv_obj_get_style_translate_y(k.body, 0);
    const int32_t bw = lv_obj_get_style_width(k.body, 0), bh = lv_obj_get_style_height(k.body, 0);
    for (int i = 0; i < STREAKS; i++) {
        lv_obj_t *o = k.streak[i];
        const int32_t len = s * k_streak_len[i] / 1000 * v / 1000;
        lv_obj_set_hidden(o, v <= 0 || len < t);
        if (v <= 0 || len < t) {
            continue;
        }
        const int32_t across = s * k_streak_at[i] / 1000;
        if (dx != 0) { /* sideways: horizontal streaks, the bright end towards the body */
            lv_obj_set_size(o, len, t);
            lv_obj_set_pos(o, dx > 0 ? bx - gap - len : bx + bw + gap,
                           by + bh * across / s - t / 2);
            lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_HOR, 0);
        } else { /* onto its head or back on its feet: vertical streaks */
            lv_obj_set_size(o, t, len);
            lv_obj_set_pos(o, bx + bw * across / s - t / 2,
                           dy > 0 ? by - gap - len : by + bh + gap);
            lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_VER, 0);
        }
        const bool bright_last = dx > 0 || dy > 0; /* the body lies right of or below them */
        lv_obj_set_style_bg_main_opa(o, bright_last ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
        lv_obj_set_style_bg_grad_opa(o, bright_last ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_opa(o, (lv_opa_t)(LV_OPA_90 * v / 1000), 0);
    }
}

/* v: 1000..0, the impact lines fading; they spring out from the floor a little */
static void set_impact(void *obj, int32_t v)
{
    (void)obj;
    const int32_t s = k.size, gap = s / 24, len = s / 9 + s / 20 * (1000 - v) / 1000;
    const int32_t nx = k_floor_dx[k.orient], ny = k_floor_dy[k.orient]; /* out of the floor */
    const int32_t tx = ny, ty = nx;                                     /* along the floor */
    const int32_t cx = BODY_X + s / 2 + nx * (s / 2 + gap),
                  cy = BODY_Y + s / 2 + ny * (s / 2 + gap);
    for (int j = -1; j <= 1; j++) {
        lv_obj_t *o = k.impact[j + 1];
        lv_obj_set_hidden(o, v <= 0);
        if (v <= 0) {
            continue;
        }
        const int32_t x0 = cx + tx * j * s * 32 / 100, y0 = cy + ty * j * s * 32 / 100;
        const int32_t x1 = x0 + nx * len + tx * j * len * 7 / 10;
        const int32_t y1 = y0 + ny * len + ty * j * len * 7 / 10;
        const int32_t w = s / 34 + 2, ox = LV_MIN(x0, x1) - w, oy = LV_MIN(y0, y1) - w;
        lv_point_precise_t *pt = s_impact_pt[j + 1];
        pt[0] = (lv_point_precise_t){x0 - ox, y0 - oy};
        pt[1] = (lv_point_precise_t){x1 - ox, y1 - oy};
        lv_line_set_points(o, pt, 2);
        lv_obj_set_style_line_width(o, w, 0);
        lv_obj_set_pos(o, ox, oy);
        lv_obj_set_size(o, LV_ABS(x1 - x0) + 2 * w, LV_ABS(y1 - y0) + 2 * w);
        lv_obj_set_style_opa(o, (lv_opa_t)(LV_OPA_90 * v / 1000), 0);
    }
}

static void streaks_off(void)
{
    lv_anim_delete(k.streak[0], set_streaks);
    lv_anim_delete(k.impact[0], set_impact);
    set_streaks(NULL, 0);
    set_impact(NULL, 0);
}

/* v: squash in permille along the fall (1000 = round); the body keeps touching its floor */
static void set_squash(void *obj, int32_t v)
{
    (void)obj;
    const int32_t s = k.size;
    const int32_t along = s * v / 1000, across = s * (2000 - v) / 1000;
    const bool vertical = (k.orient & 1) == 0;
    const int32_t w = vertical ? across : along, h = vertical ? along : across;
    const int32_t dx = (s - w) / 2 + k_floor_dx[k.orient] * (s - w) / 2;
    const int32_t dy = (s - h) / 2 + k_floor_dy[k.orient] * (s - h) / 2;
    lv_obj_set_size(k.body, w, h);
    lv_obj_set_pos(k.body, BODY_X + dx, BODY_Y + dy);
    lv_obj_set_size(k.halo, w + 24, h + 24);
    lv_obj_set_pos(k.halo, BODY_X + dx - 12, BODY_Y + dy - 12);
}

/* its own exec callback: apply_face() stops set_tx/set_ty animations, not this one */
static void set_tip(void *obj, int32_t v)
{
    (void)obj;
    /* hat, curl and ears tip over with the body (set_tx/set_ty mirror them) */
    set_tx(k.body, k_floor_dx[s_fall_to] * v);
    set_ty(k.body, k_floor_dy[s_fall_to] * v);
}

static void land_done(lv_anim_t *a)
{
    (void)a;
    apply_size(); /* exact size and position again */
    if (s_landed) {
        s_landed(k.orient, true);
    }
}

static void tip_done(lv_anim_t *a)
{
    (void)a;
    k.orient = s_fall_to;
    set_tx(k.body, 0);
    set_ty(k.body, 0);
    apply_size();
    if (!k.reacting) {
        apply_face();
    }
    lv_anim_t l;
    lv_anim_init(&l);
    lv_anim_set_var(&l, k.body);
    lv_anim_set_exec_cb(&l, set_squash);
    lv_anim_set_values(&l, 760, 1000); /* flat on landing, springs back with an overshoot */
    lv_anim_set_duration(&l, LAND_MS);
    lv_anim_set_path_cb(&l, lv_anim_path_overshoot);
    lv_anim_set_completed_cb(&l, land_done);
    lv_anim_start(&l);
    lv_anim_delete(k.streak[0], set_streaks);
    anim(k.streak[0], set_streaks, 1000, 0, STREAK_FADE_MS, 0, false, lv_anim_path_ease_out);
    anim(k.impact[0], set_impact, 1000, 0, IMPACT_MS, 0, false, lv_anim_path_ease_in);
    if (s_landed) {
        s_landed(k.orient, false);
    }
}

void ui_kuboli_set_orient(uint8_t quarter_turns)
{
    quarter_turns &= 3;
    if (!k.initialized || quarter_turns == s_fall_to) {
        return;
    }
    s_fall_to = quarter_turns;
    lv_anim_delete(k.body, set_squash);
    lv_anim_delete(k.body, set_tip);
    streaks_off();
    lv_anim_t a; /* tip towards the floor it falls onto (seen from the screen) */
    lv_anim_init(&a);
    lv_anim_set_var(&a, k.body);
    lv_anim_set_duration(&a, TIP_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_exec_cb(&a, set_tip);
    lv_anim_set_values(&a, 0, TIP_PX);
    lv_anim_set_completed_cb(&a, tip_done);
    lv_anim_start(&a);
    /* the streaks grow while it tips, early enough to be seen in its quarter second */
    anim(k.streak[0], set_streaks, 0, 1000, TIP_MS, 0, false, lv_anim_path_ease_out);
}

void ui_kuboli_set_teeth(bool due)
{
    if (!k.initialized || due == k.teeth) {
        return;
    }
    k.teeth = due;
    if (!k.reacting) {
        apply_face();
    }
}

void ui_kuboli_set_teeth_dirt(uint8_t level)
{
    if (!k.initialized || level == k.teeth_dirt) {
        return;
    }
    k.teeth_dirt = level;
    grin_dirt();
}

void ui_kuboli_set_dirt(uint8_t level)
{
    if (!k.initialized || level == k.dirt) {
        return;
    }
    k.dirt = level;
    for (int i = 0; i < DIRT_SPOTS; i++) {
        lv_obj_set_style_bg_opa(k.dirt_spot[i], level, 0);
        if (level) {
            lv_obj_set_hidden(k.dirt_spot[i], false);
        } else {
            lv_obj_set_hidden(k.dirt_spot[i], true);
        }
    }
}

static void heart_opa(void *obj, int32_t v)
{
    lv_obj_set_style_image_opa(obj, (lv_opa_t)v, 0);
}

static void heart_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

/* Three hearts rise from Kuboli's head and fade out. */
/* Mouth height while chewing; it stays centred on the mouth line. */
static void set_chew(void *obj, int32_t pm)
{
    const int32_t w = REL(k.size, OPEN(130)), h = REL(k.size, OPEN(pm));
    place_part(obj, k.size / 2 - w / 2, REL(k.size, MOUTH_Y) - h / 2, w, h);
}

static void crumb_opa(void *obj, int32_t v)
{
    lv_obj_set_style_bg_opa(obj, (lv_opa_t)v, 0);
}

static void crumb_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

static void chew(void)
{
    anim(k.mouth_o, set_chew, 150, 35, CHEW_MS, CHEWS * 2 - 1, true, lv_anim_path_ease_in_out);
    static const int16_t k_dx[CRUMBS] = {-90, 60, -30, 110}; /* permille of the body */
    for (int i = 0; i < CRUMBS; i++) {
        lv_obj_t *c = k.crumb[i];
        lv_anim_delete(c, NULL);
        const int32_t d = LV_MAX(6, REL(k.size, 60));
        lv_obj_set_size(c, d, d);
        lv_obj_set_pos(c, BODY_X + k.size / 2 + REL(k.size, k_dx[i]) - d / 2,
                       BODY_Y + REL(k.size, MOUTH_Y) + REL(k.size, 60));
        lv_obj_set_style_translate_y(c, 0, 0);
        crumb_opa(c, LV_OPA_COVER);
        lv_obj_set_hidden(c, false);
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, c);
        lv_anim_set_delay(&a, (uint32_t)(CHEW_MS / 2 + i * CHEW_MS * 2 * CHEWS / CRUMBS / 2));
        lv_anim_set_duration(&a, 700);
        lv_anim_set_exec_cb(&a, set_ty);
        lv_anim_set_values(&a, 0, REL(k.size, 420) + 30);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
        lv_anim_start(&a);
        lv_anim_set_exec_cb(&a, crumb_opa);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
        lv_anim_set_completed_cb(&a, crumb_done);
        lv_anim_start(&a);
    }
}

static void hearts(void)
{
    static const int8_t k_dx[HEARTS] = {-40, 10, 55};
    for (int i = 0; i < HEARTS; i++) {
        lv_obj_t *h = k.heart[i];
        lv_anim_delete(h, NULL);
        lv_obj_align_to(h, k.body, LV_ALIGN_OUT_TOP_MID, k_dx[i], 20);
        lv_obj_set_style_translate_y(h, 0, 0);
        heart_opa(h, LV_OPA_COVER);
        lv_obj_set_hidden(h, false);
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, h);
        lv_anim_set_delay(&a, (uint32_t)i * 150);
        lv_anim_set_duration(&a, HEART_MS);
        lv_anim_set_exec_cb(&a, set_ty);
        lv_anim_set_values(&a, 0, -HEART_RISE_PX);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);
        lv_anim_set_exec_cb(&a, heart_opa);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
        lv_anim_set_completed_cb(&a, heart_done);
        lv_anim_start(&a);
    }
}

/* Greeting timeline over WAVE_MS: the arms rise from behind the body, wave three times (or
 * bounce while cheering) and go back down. */
static void arm_cb(void *obj, int32_t t)
{
    const int32_t sz = k.size, rise = REL(sz, 560);
    /* waving: three swings; slow (a need is low): two; tired (sad): one small, half raised */
    const int32_t swing = REL(sz, k.arm_mode == ARM_TIRED ? 35 : 70);
    const int32_t period = k.arm_mode == ARM_SLOW ? 500 : k.arm_mode == ARM_TIRED ? 1000 : 333;
    int32_t y, x = 0;
    const int32_t top = k.arm_mode == ARM_CHEER   ? -REL(sz, 160)
                        : k.arm_mode == ARM_TIRED ? REL(sz, 200)
                                                  : 0;
    if (t < 300) {
        y = rise - (rise - top) * t / 300;
    } else if (t < WAVE_MS - 300) {
        const int32_t p = (t - 300) % period;
        const int32_t half = period / 2;
        const int32_t tri = p < half ? 1000 * p / half : 1000 - 1000 * (p - half) / (period - half);
        if (k.arm_mode == ARM_CHEER) {
            y = REL(sz, 60) * tri / 1000 - REL(sz, 160); /* "yay": high up, bobbing */
        } else {
            y = top;
            x = swing * tri / 1000 - swing / 2;
        }
    } else {
        y = top + (rise - top) * (t - (WAVE_MS - 300)) / 300;
    }
    lv_obj_set_style_translate_y(obj, y, 0);
    lv_obj_set_style_translate_x(obj, x, 0);
}

static void arm_done(lv_anim_t *a)
{
    lv_obj_set_hidden(a->var, true);
}

/* side 0 = screen left, 1 = screen right; the thumb points towards the head (backlog #15) */
static void arm_up(int side)
{
    const int32_t sz = k.size, w = REL(sz, 170), h = REL(sz, 420);
    const int32_t palm = REL(sz, 250), tip = REL(sz, 95), thumb = REL(sz, 115);
    const int32_t cw = palm + thumb, top = tip; /* box: room for thumb and finger tips */
    lv_obj_t *arm = k.arm[side];
    lv_anim_delete(arm, arm_cb);
    lv_obj_set_size(arm, cw, top + palm / 2 + h);
    /* the arm beside the upper corner of the body, raised; arm_cb lowers it behind the body */
    const int32_t x = side ? BODY_X + sz : BODY_X;
    lv_obj_set_pos(arm, x - cw / 2, BODY_Y - h / 5 - top - palm / 2);
    lv_obj_set_size(k.stick[side], w, h);
    lv_obj_set_pos(k.stick[side], cw / 2 - w / 2, top + palm / 2);
    const int32_t px = thumb / 2, py = top; /* palm, finger tips on its upper edge */
    lv_obj_set_size(k.hand[side], palm, palm);
    lv_obj_set_pos(k.hand[side], px, py);
    for (int f = 0; f < 3; f++) {
        lv_obj_set_size(k.finger[side][f], tip, tip);
        lv_obj_set_pos(k.finger[side][f], px + palm / 2 - tip / 2 + (f - 1) * REL(palm, 320),
                       py - tip / 3 - (f == 1 ? REL(tip, 200) : 0));
    }
    lv_obj_t *th = k.finger[side][3]; /* thumb on the side towards the head */
    lv_obj_set_size(th, thumb, thumb);
    lv_obj_set_pos(th, side ? 0 : cw - thumb, py + palm / 2 - thumb / 3);
    arm_cb(arm, 0);
    lv_obj_set_hidden(arm, false);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, arm);
    lv_anim_set_exec_cb(&a, arm_cb);
    lv_anim_set_values(&a, 0, WAVE_MS);
    lv_anim_set_duration(&a, WAVE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_completed_cb(&a, arm_done);
    lv_anim_start(&a);
}

/* Greetings vary (backlog #18): wave right, wave left, cheer with both arms, jump for joy with
 * hearts; never the same one twice in a row. */
/* Face roll for the somersault: v runs 0..2 S; the face slides down out of the body (which
 * clips it) and comes back in from the top. A real rotation would render the whole body
 * through a full-size layer (~185 KB, more than LVGL's 96 KB heap). */
static void set_face_roll(void *obj, int32_t v)
{
    (void)obj;
    const int32_t off = v <= k.size ? v : v - 2 * k.size;
    lv_obj_t *const parts[] = {
        k.eye[0],       k.eye[1],    k.spark[0],     k.spark[1],     k.mouth,        k.mouth_o,
        k.cheek[0],     k.cheek[1],  k.dirt_spot[0], k.dirt_spot[1], k.dirt_spot[2], k.dirt_spot[3],
        k.dirt_spot[4], k.nose,      k.whisker[0],   k.whisker[1],   k.whisker[2],   k.whisker[3],
        k.incisors,     k.teeth_gap, k.tongue};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        lv_obj_set_style_translate_y(parts[i], off, 0);
        ui_mark_free(parts[i], off != 0); /* the body clips it on purpose */
    }
}

static void face_roll_done(lv_anim_t *a)
{
    (void)a;
    set_face_roll(NULL, 0);
}

/* A somersault for joy (user idea, 2026-10-18): Kuboli jumps and rolls over once. */
static void salto(void)
{
    layout_eyes(EYES_OPEN);
    layout_mouth(MOUTH_BIG);
    /* the whole Kuboli jumps: moving only the body would leave its clip area behind */
    lv_anim_delete(k.root, set_ty); /* the idle bob comes back with apply_face() */
    anim(k.root, set_ty, 0, -SALTO_JUMP_PX, SALTO_MS / 2, 0, true, lv_anim_path_ease_out);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, k.body);
    lv_anim_set_exec_cb(&a, set_face_roll);
    lv_anim_set_values(&a, 0, 2 * k.size);
    lv_anim_set_duration(&a, SALTO_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, face_roll_done);
    lv_anim_start(&a);
}

static lv_obj_t *shown(lv_obj_t *o)
{
    return o && !lv_obj_is_hidden(o) ? o : NULL;
}

/* ---- the alarm clock (user, 2026-11-06, mockup A3) ------------------------------------- */

/* the look's darker tone: bells, hammer and feet */
static lv_color_t ring_color(void)
{
    return lv_color_darken(lv_color_hex(k_theme[k.theme].bottom), 40);
}

/* The alarm clock's parts are made when it starts ringing and deleted after: always there,
 * they cost the board's small LVGL heap more than it had to spare (32-bit monkey test). */
static void ring_create(void)
{
    /* bells, hammer and feet behind the body: inserted just below it */
    for (int i = 0; i < 2; i++) {
        k.bell[i] = lv_arc_create(k.root); /* a dome: a thick arc over the corner */
        lv_obj_remove_style_all(k.bell[i]);
        lv_obj_set_clickable(k.bell[i], false);
        lv_obj_set_style_arc_opa(k.bell[i], LV_OPA_COVER, LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(k.bell[i], true, LV_PART_INDICATOR);
        lv_arc_set_bg_angles(k.bell[i], 0, 0);
        k.foot[i] = plain(k.root, UI_COLOR_BODY_BOTTOM);
        lv_obj_set_style_radius(k.foot[i], LV_RADIUS_CIRCLE, 0);
    }
    k.ham_stick = plain(k.root, UI_COLOR_BODY_BOTTOM);
    lv_obj_set_style_radius(k.ham_stick, LV_RADIUS_CIRCLE, 0);
    k.hammer = plain(k.root, UI_COLOR_BODY_BOTTOM);
    lv_obj_set_style_radius(k.hammer, LV_RADIUS_CIRCLE, 0);
    for (int i = 0; i < 2; i++) { /* sound waves beside it, notes above */
        k.wave[i] = lv_arc_create(k.root);
        lv_obj_remove_style_all(k.wave[i]);
        lv_obj_set_clickable(k.wave[i], false);
        lv_obj_set_style_arc_color(k.wave[i], lv_color_hex(UI_COLOR_RING), LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(k.wave[i], true, LV_PART_INDICATOR);
        lv_obj_set_style_arc_opa(k.wave[i], LV_OPA_COVER, LV_PART_INDICATOR);
        lv_arc_set_bg_angles(k.wave[i], 0, 0);
        ui_mark_free(k.wave[i], true); /* decoration: may leave the screen when Kuboli slides */
        k.note[i] = lv_label_create(k.root);
        lv_label_set_text(k.note[i], LV_SYMBOL_AUDIO); /* notes (in the font) */
        lv_obj_set_style_text_color(k.note[i], lv_color_hex(UI_COLOR_RING), 0);
        lv_obj_set_style_text_font(k.note[i], &kuboli_font_24, 0);
        lv_obj_set_clickable(k.note[i], false);
    }
    lv_obj_t *const behind[] = {k.bell[0], k.foot[0], k.bell[1], k.foot[1], k.ham_stick,
                                k.hammer,  k.wave[0], k.note[0], k.wave[1], k.note[1]};
    for (size_t i = 0; i < sizeof(behind) / sizeof(behind[0]); i++) {
        lv_obj_move_to_index(behind[i], lv_obj_get_index(k.body));
    }
    for (int i = 0; i < 2; i++) { /* the extra glint in each eye; the laughing eyes of the rest */
        k.glint[i] = plain(k.body, 0xFFFFFF);
        lv_obj_set_style_radius(k.glint[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_t *a = k.happy_eye[i] = lv_arc_create(k.body);
        lv_obj_remove_style_all(a);
        lv_obj_set_clickable(a, false);
        lv_obj_set_style_arc_color(a, lv_color_hex(UI_COLOR_FACE), LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(a, true, LV_PART_INDICATOR);
        lv_obj_set_style_arc_opa(a, LV_OPA_COVER, LV_PART_INDICATOR);
        lv_arc_set_bg_angles(a, 0, 0);
        lv_obj_set_hidden(a, true);
    }
}

static void ring_delete(void)
{
    lv_obj_t **const parts[] = {&k.bell[0],      &k.bell[1],     &k.foot[0],  &k.foot[1],
                                &k.ham_stick,    &k.hammer,      &k.wave[0],  &k.wave[1],
                                &k.note[0],      &k.note[1],     &k.glint[0], &k.glint[1],
                                &k.happy_eye[0], &k.happy_eye[1]};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        lv_obj_delete(*parts[i]);
        *parts[i] = NULL;
    }
}

/* Bells on the two upper corners, peeking out behind the head; the hammer between them; little
 * feet below; sound waves beside the body and notes above. Turned with the face. */
static void ring_layout(void)
{
    if (!k.hammer) {
        return; /* not ringing: the parts exist only meanwhile (the board's LVGL heap is small) */
    }
    const int32_t s = k.size;
    const lv_color_t c = ring_color();
    const int32_t bd = REL(s, 440), fw = LV_MAX(6, REL(s, 90)), fh = REL(s, 170);
    const int32_t bx = 200, by = 90;
    for (int i = 0; i < 2; i++) {
        /* the bells: domes over the upper corners, tilted outwards (mockup A3) */
        place_part_at(k.bell[i], REL(s, i ? 1000 - bx : bx) - bd / 2, REL(s, by) - bd / 2, bd, bd,
                      BODY_X, BODY_Y);
        lv_obj_set_style_arc_width(k.bell[i], REL(s, 120), LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(k.bell[i], c, LV_PART_INDICATOR);
        if (i) {
            arc_angles(k.bell[i], 235, 355);
        } else {
            arc_angles(k.bell[i], 185, 305);
        }
        place_part_at(k.foot[i], REL(s, i ? 740 : 260) - fw / 2, s - REL(s, 50), fw, fh, BODY_X,
                      BODY_Y);
        lv_obj_set_style_bg_color(k.foot[i], c, 0);
        /* the waves left and right of the body, the notes above them: on the screen's sides
         * also when it has fallen over (turned, they ran off the screen) */
        const int32_t wd = REL(s, 700);
        lv_obj_set_size(k.wave[i], wd, wd);
        lv_obj_set_pos(k.wave[i], BODY_X + (i ? s + REL(s, 160) : -REL(s, 160)) - wd / 2,
                       BODY_Y + s / 2 - wd / 2 + REL(s, 60));
        lv_obj_set_style_arc_width(k.wave[i], LV_MAX(4, REL(s, 40)), LV_PART_INDICATOR);
        if (i) {
            lv_arc_set_angles(k.wave[i], 325, 35);
        } else {
            lv_arc_set_angles(k.wave[i], 145, 215);
        }
        lv_obj_update_layout(k.note[i]);
        const int32_t nw = lv_obj_get_width(k.note[i]);
        lv_obj_set_pos(k.note[i], BODY_X + (i ? s + REL(s, 150) : -REL(s, 150) - nw),
                       BODY_Y - REL(s, 230));
    }
    /* the hammer's head swings at the height where the bells' domes face it and strikes them
     * (user: it must reach them): at 0.85 of the
     * bell's outer radius above its centre, the dome's inner side is 0.53 of it from the centre */
    const int32_t hd = REL(s, 130), sw = LV_MAX(4, REL(s, 45));
    const int32_t hy = REL(s, by) - bd * 85 / 200;         /* the head's centre */
    const int32_t hit = REL(s, 1000 - bx) - bd * 53 / 200; /* the right bell's side there */
    k.ham_amp = (int16_t)LV_MAX(2, hit - s / 2 - hd / 2);
    const int32_t sh = REL(s, 40) - hy;
    place_part_at(k.ham_stick, s / 2 - sw / 2, hy, sw, sh, BODY_X, BODY_Y);
    place_part_at(k.hammer, s / 2 - hd / 2, hy - hd / 2, hd, hd, BODY_X, BODY_Y);
    lv_obj_set_style_bg_color(k.ham_stick, c, 0);
    lv_obj_set_style_bg_color(k.hammer, c, 0);
    lv_obj_t *const parts[] = {k.bell[0], k.bell[1], k.foot[0], k.foot[1], k.ham_stick,
                               k.hammer,  k.wave[0], k.wave[1], k.note[0], k.note[1]};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        show(parts[i], k.ringing && !k.gift);
    }
}

/* the hammer swings sideways (in the face's coordinates) between the bells */
static void hammer_swing(void *obj, int32_t v)
{
    (void)obj;
    static const int8_t k_side[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    k.ham_dx = (int16_t)(v * k_side[k.orient & 3][0]);
    k.ham_dy = (int16_t)(v * k_side[k.orient & 3][1]);
    const int32_t tx = lv_obj_get_style_translate_x(k.body, 0);
    const int32_t ty = lv_obj_get_style_translate_y(k.body, 0);
    lv_obj_set_style_translate_x(k.hammer, tx + k.ham_dx, 0);
    lv_obj_set_style_translate_y(k.hammer, ty + k.ham_dy, 0);
    lv_obj_set_style_translate_x(k.ham_stick, tx + k.ham_dx, 0);
    lv_obj_set_style_translate_y(k.ham_stick, ty + k.ham_dy, 0);
}

/* The waves and notes pulse through the arc's and the text's own opacity: an object opacity
 * below cover makes LVGL draw the object into an extra layer first (user, 2026-11-07: the alarm
 * drew slowly, 24 frames/s on the board) */
static void ring_opa(void *obj, int32_t v)
{
    if (lv_obj_check_type(obj, &lv_arc_class)) {
        lv_obj_set_style_arc_opa(obj, (lv_opa_t)v, LV_PART_INDICATOR);
    } else {
        lv_obj_set_style_text_opa(obj, (lv_opa_t)v, 0);
    }
}

/* hops up from the floor (away from it when fallen over), shakes, the hammer swings, the waves
 * and notes pulse */
static void ring_motion(void)
{
    lv_anim_delete(k.root, set_ty); /* the hop instead of the idle bob */
    set_ty(k.root, 0);
    lv_anim_delete(k.body, set_ty);
    lv_anim_delete(k.body, set_tx);
    lv_anim_delete(k.hammer, hammer_swing);
    static const int8_t k_up[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    const int32_t hop = REL(k.size, 80);
    if (k_up[k.orient & 3][1]) {
        anim(k.body, set_ty, 0, hop * k_up[k.orient & 3][1], 220, LV_ANIM_REPEAT_INFINITE, true,
             lv_anim_path_ease_out);
    } else {
        anim(k.body, set_tx, 0, hop * k_up[k.orient & 3][0], 220, LV_ANIM_REPEAT_INFINITE, true,
             lv_anim_path_ease_out);
    }
    const int32_t amp = k.ham_amp;
    anim(k.hammer, hammer_swing, -amp, amp, 110, LV_ANIM_REPEAT_INFINITE, true,
         lv_anim_path_ease_in_out);
    for (int i = 0; i < 2; i++) {
        lv_anim_delete(k.wave[i], ring_opa);
        lv_anim_delete(k.note[i], ring_opa);
        anim(k.wave[i], ring_opa, LV_OPA_COVER, LV_OPA_20, 330, LV_ANIM_REPEAT_INFINITE, true,
             lv_anim_path_ease_in_out);
        anim(k.note[i], ring_opa, LV_OPA_COVER, LV_OPA_30, 450 + 150 * i, LV_ANIM_REPEAT_INFINITE,
             true, lv_anim_path_ease_in_out);
    }
}

/* ---- a new look: turning like a coin (user, 2026-11-06, mockup V1) ---------------------- */

/* The parts beside the body (ears, curl, hats) follow its narrowing edges: moved towards the
 * middle by the share of the width it lost. Turning the whole figure would need a layer of its
 * size, more than the board's LVGL heap has. */
static void spin_follow(lv_obj_t *o, int32_t w)
{
    if (!o || lv_obj_is_hidden(o)) {
        return;
    }
    const int32_t s = k.size;
    const int32_t dx = lv_obj_get_x(o) + lv_obj_get_width(o) / 2 - (BODY_X + s / 2);
    lv_obj_set_style_translate_x(o, -dx * (s - w) / s, 0);
}

/* the body's content scrolled by x px (LVGL also adjusts it when the width changes) */
static void spin_scroll_to(int32_t x)
{
    lv_obj_scroll_by(k.body, lv_obj_get_scroll_x(k.body) - x, 0, LV_ANIM_OFF);
}

static void spin_width(int32_t w)
{
    const int32_t s = k.size;
    w = LV_CLAMP(4, w & ~1, s);
    lv_obj_set_width(k.body, w);
    lv_obj_set_x(k.body, BODY_X + (s - w) / 2);
    lv_obj_set_width(k.halo, w + 24);
    lv_obj_set_x(k.halo, BODY_X - 12 + (s - w) / 2);
    /* the face stays in the middle of the narrower body (cut at its edges, as seen from the
     * side) */
    spin_scroll_to((s - w) / 2);
    for (int i = 0; i < 2; i++) {
        spin_follow(k.ear_back[i], w);
        spin_follow(k.ear_front[i], w);
    }
    spin_follow(k.curl, w);
    spin_follow(k.hat, w);
    for (int i = 0; i < WITCH_LAYERS; i++) {
        spin_follow(k.witch[i], w);
    }
}

static void spin_star_cb(void *obj, int32_t v)
{
    (void)obj;
    const int32_t s = k.size, cx = BODY_X + s / 2, cy = BODY_Y + s / 2;
    const int32_t r = s * 62 / 100 + s * 6 / 10 * v / 1000; /* from just outside the body */
    for (int i = 0; i < SPIN_STARS; i++) {
        lv_obj_t *o = k.spin_star[i];
        if (!o) {
            continue;
        }
        const int16_t a = (int16_t)(i * 360 / SPIN_STARS + 20);
        const int32_t x = cx + r * lv_trigo_cos(a) / LV_TRIGO_SIN_MAX;
        const int32_t y = cy + r * 85 / 100 * lv_trigo_sin(a) / LV_TRIGO_SIN_MAX;
        lv_obj_set_pos(o, x - lv_obj_get_width(o) / 2, y - lv_obj_get_height(o) / 2);
        lv_obj_set_style_image_opa(o, (lv_opa_t)(255 - 255 * v / 1000), 0);
    }
}

static void spin_parts_delete(void)
{
    lv_anim_delete(k.spin_star, spin_star_cb);
    for (int i = 0; i < SPIN_STARS; i++) {
        if (k.spin_star[i]) {
            lv_obj_delete(k.spin_star[i]);
            k.spin_star[i] = NULL;
        }
    }
}

/* the new look and a burst of stars flying out */
static void spin_swap(void)
{
    k.theme = k.spin_to;
    apply_size();
    apply_face();
    for (int i = 0; i < SPIN_STARS; i++) {
        lv_obj_t *o = k.spin_star[i] = lv_image_create(k.root);
        lv_image_set_src(o, i % 2 ? &icon_star_24 : &icon_star_40);
        lv_obj_set_style_image_recolor(o, lv_color_hex(UI_COLOR_ENERGY), 0);
        lv_obj_set_style_image_recolor_opa(o, LV_OPA_COVER, 0);
        lv_obj_set_clickable(o, false);
        ui_mark_free(o, true); /* they fly out over the edges */
    }
    spin_star_cb(NULL, 0);
    anim(k.spin_star, spin_star_cb, 0, 1000, SPIN_STARS_MS, 0, false, lv_anim_path_ease_out);
}

/* faster and faster up to the new look, then slower: degrees turned after ms */
static int32_t spin_angle(int32_t ms)
{
    if (ms < SPIN_SWAP_MS) {
        const int64_t u = ms; /* (ms / SWAP)^3 of 5 turns */
        return (int32_t)(1800 * u * u * u / ((int64_t)SPIN_SWAP_MS * SPIN_SWAP_MS * SPIN_SWAP_MS));
    }
    const int64_t r = SPIN_MS - ms, d = SPIN_MS - SPIN_SWAP_MS; /* 2 turns, easing out */
    return 1800 + (int32_t)(720 - 720 * r * r / (d * d));
}

static void spin_cb(void *obj, int32_t ms)
{
    (void)obj;
    if (ms >= SPIN_SWAP_MS && k.theme != k.spin_to) {
        spin_swap();
    }
    const int32_t c = LV_ABS(lv_trigo_cos((int16_t)(spin_angle(ms) % 360)));
    spin_width(k.size * LV_MAX(60, c * 1000 / LV_TRIGO_SIN_MAX) / 1000);
}

static void spin_stop(void)
{
    if (!k.transforming) {
        return;
    }
    lv_anim_delete(&k.transforming, spin_cb);
    spin_parts_delete();
    k.transforming = false;
    k.reacting = false;
    k.theme = k.spin_to;
    for (int i = 0; i < WITCH_LAYERS; i++) {
        lv_obj_set_style_translate_x(k.witch[i], 0, 0);
    }
    set_tx(k.body, 0); /* ears, curl and hat back in place */
    apply_size();
    spin_scroll_to(0);
    apply_face();
}

static void spin_done(lv_anim_t *a)
{
    (void)a;
    spin_stop();
    ui_kuboli_react(UI_REACT_GREET); /* shows off its new look */
}

void ui_kuboli_transform(pet_theme_t from)
{
    if (!k.initialized || k.gift || k.ringing || k.transforming || from >= PET_THEME_COUNT ||
        from == k.theme) {
        ui_kuboli_react(UI_REACT_GREET);
        return;
    }
    lv_timer_pause(k.react_end);
    k.spin_to = k.theme;
    k.theme = from; /* the old look first */
    k.transforming = true;
    k.reacting = true; /* no blinking or idle glances meanwhile */
    lv_anim_delete(k.body, set_tx);
    lv_anim_delete(k.body, set_ty);
    set_tx(k.body, 0);
    set_ty(k.body, 0);
    apply_size();
    apply_face();
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, &k.transforming);
    lv_anim_set_exec_cb(&a, spin_cb);
    lv_anim_set_values(&a, 0, SPIN_MS);
    lv_anim_set_duration(&a, SPIN_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_completed_cb(&a, spin_done);
    lv_anim_start(&a);
}

bool ui_kuboli_transforming(void)
{
    return k.transforming;
}

/* the rest between two rings (user, 2026-11-06: not ringing all the time): the clock stands still,
 * the waves and notes fade to a faint echo */
static void ring_still(void)
{
    lv_anim_delete(k.root, set_ty); /* no idle bob either: it really rests */
    set_ty(k.root, 0);
    lv_anim_delete(k.body, set_ty);
    lv_anim_delete(k.body, set_tx);
    if (k.hammer) {
        lv_anim_delete(k.hammer, hammer_swing);
    }
    k.ham_dx = k.ham_dy = 0;
    set_tx(k.body, 0);
    set_ty(k.body, 0);
    for (int i = 0; i < 2 && k.wave[i]; i++) {
        lv_anim_delete(k.wave[i], ring_opa);
        lv_anim_delete(k.note[i], ring_opa);
        ring_opa(k.wave[i], LV_OPA_30);
        ring_opa(k.note[i], LV_OPA_30);
    }
}

static void ring_rest_cb(lv_timer_t *t)
{
    lv_timer_pause(t);
    k.bursting = false;
    if (k.ringing && !k.gift) {
        apply_face(); /* the rest: still, the mouth closed */
    }
}

void ui_kuboli_ring_burst(void)
{
    if (!k.initialized || !k.ringing) {
        return;
    }
    k.bursting = true;
    lv_timer_reset(k.ring_rest);
    lv_timer_resume(k.ring_rest);
    apply_face();
}

void ui_kuboli_set_ringing(bool on)
{
    if (!k.initialized || on == k.ringing) {
        return;
    }
    spin_stop(); /* the alarm comes first */
    k.ringing = on;
    k.bursting = false;
    lv_timer_pause(k.ring_rest);
    lv_timer_pause(k.react_end);
    k.reacting = false;
    if (on) {
        ring_create();
    } else {
        lv_anim_delete(k.body, set_ty);
        lv_anim_delete(k.body, set_tx);
        lv_anim_delete(k.hammer, hammer_swing);
        k.ham_dx = k.ham_dy = 0;
        set_tx(k.body, 0);
        set_ty(k.body, 0);
        for (int i = 0; i < 2; i++) {
            lv_anim_delete(k.wave[i], ring_opa);
            lv_anim_delete(k.note[i], ring_opa);
        }
        ring_delete();
    }
    apply_size();
    apply_face();
}

bool ui_kuboli_ringing(void)
{
    return k.ringing;
}

void ui_kuboli_debug_parts(ui_kuboli_parts_t *p)
{
    const bool gift = k.gift || k.unwrapping;
    *p = (ui_kuboli_parts_t){
        .body = gift ? NULL : shown(k.body),
        .hat = shown(k.hat),
        .curl = shown(k.curl),
        .eye = {shown(k.eye[0]) ? k.eye[0] : shown(k.happy_eye[0]),
                shown(k.eye[1]) ? k.eye[1] : shown(k.happy_eye[1])},
        .mouth = shown(k.mouth)     ? k.mouth
                 : shown(k.mouth_o) ? k.mouth_o
                                    : shown(k.grin),
        .box = gift ? shown(k.box) : NULL,
        .cake = shown(k.cake),
        .costume_hat = shown(k.witch[1]) ? k.witch[1] : shown(k.witch[0]),
        .nose = shown(k.nose),
        .teeth = shown(k.grin),
        .grin_tongue = shown(k.grin_tongue),
        .sparkle = {shown(k.sparkle[0]), shown(k.sparkle[1]), shown(k.sparkle[2])},
        .grin_tooth = shown(k.grin_teeth[0]),
        .bell = {shown(k.bell[0]), shown(k.bell[1])},
        .hammer = shown(k.hammer),
        .foot = {shown(k.foot[0]), shown(k.foot[1])},
        .wave = {shown(k.wave[0]), shown(k.wave[1])},
        .note = {shown(k.note[0]), shown(k.note[1])},
        .glint = {shown(k.glint[0]), shown(k.glint[1])},
        .cheek = {shown(k.cheek[0]), shown(k.cheek[1])},
        .ringing = k.ringing,
        .transforming = k.transforming,
        .eyes_happy = k.eyes == EYES_HAPPY,
        .teeth_dirt = k.teeth_dirt,
        .buddy = {shown(k.bat[0]), shown(k.bat[1])},
        .costume = shown(k.witch[0]) ? k.costume : UI_COSTUME_NONE,
        .streak = {shown(k.streak[0]), shown(k.streak[1]), shown(k.streak[2])},
        .impact = {shown(k.impact[0]), shown(k.impact[1]), shown(k.impact[2])},
        .stage = k.stage,
        .theme = k.theme,
        .orient = k.orient,
        .reacting = k.reacting,
    };
    for (int i = 0; i < 2; i++) { /* round and pointy ears sit behind, floppy ones in front */
        p->ear[i] = shown(k.ear_back[i]) ? k.ear_back[i] : shown(k.ear_front[i]);
    }
    for (int i = 0; i < SPIN_STARS; i++) {
        p->spin_stars += shown(k.spin_star[i]) != NULL;
    }
    p->costume_area = (lv_area_t){INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN};
    for (int i = 0; i < WITCH_LAYERS; i++) {
        lv_area_t a;
        if (shown(k.witch[i])) {
            lv_obj_get_coords(k.witch[i], &a);
            p->costume_area.x1 = LV_MIN(p->costume_area.x1, a.x1);
            p->costume_area.y1 = LV_MIN(p->costume_area.y1, a.y1);
            p->costume_area.x2 = LV_MAX(p->costume_area.x2, a.x2);
            p->costume_area.y2 = LV_MAX(p->costume_area.y2, a.y2);
        }
    }
}

void ui_kuboli_set_theme(pet_theme_t t)
{
    if (k.initialized && k.transforming && t < PET_THEME_COUNT) {
        k.spin_to = t; /* worn from the fastest moment of the turn on */
        return;
    }
    if (!k.initialized || t >= PET_THEME_COUNT || t == k.theme) {
        return;
    }
    k.theme = t;
    apply_size();
    if (!k.reacting) {
        apply_face();
    } else {
        layout_mouth(MOUTH_BIG);
    }
}

lv_obj_t *ui_kuboli_preview(lv_obj_t *parent, pet_theme_t t, pet_stage_t stage, int32_t s)
{
    static const uint8_t k_upright = 0;
    if (t >= PET_THEME_COUNT || stage >= PET_STAGE_COUNT) {
        t = PET_THEME_CLASSIC;
        stage = PET_STAGE_ADULT;
    }
    const ears_t ears = (ears_t)k_theme[t].ears;
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_clickable(c, false);
    lv_obj_set_scrollable(c, false);
    lv_obj_set_size(c, s * 3 / 2, s * 3 / 2);
    const int32_t bx = s / 4, by = s * 3 / 10;
    lv_obj_t *ear[2] = {NULL, NULL};
    for (int pass = 0; pass < 2; pass++) { /* ears behind the body first, floppy ones after */
        if (pass == 1) {
            lv_obj_t *body = plain(c, k_theme[t].top);
            lv_obj_set_style_bg_grad_color(body, lv_color_hex(k_theme[t].bottom), 0);
            lv_obj_set_style_bg_grad_dir(body, LV_GRAD_DIR_VER, 0);
            lv_obj_set_style_radius(body, REL(s, k_face[stage].radius), 0);
            lv_obj_set_size(body, s, s);
            lv_obj_set_pos(body, bx, by);
            /* light from above, as on the big Kuboli (user, 2026-10-23: it looked dead) */
            lv_obj_t *shine = plain(c, 0xFFFFFF);
            lv_obj_set_style_bg_opa(shine, 56, 0);
            lv_obj_set_style_radius(shine, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_size(shine, REL(s, 860), REL(s, 310));
            lv_obj_set_pos(shine, bx + REL(s, 70), by + REL(s, 50));
        }
        if (ears == EARS_NONE || (pass == 0) == (ears == EARS_FLOPPY)) {
            continue;
        }
        for (int i = 0; i < 2; i++) {
            const int16_t *b = k_ear_box[ears];
            lv_obj_t *o = ear[i] =
                plain(c, ears == EARS_FLOPPY ? UI_COLOR_PUPPY_EAR : k_theme[t].bottom);
            lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_size(o, REL(s, b[2]), REL(s, b[3]));
            lv_obj_set_pos(o, bx + REL(s, i ? 1000 - b[0] - b[2] : b[0]), by + REL(s, b[1]));
            if (ears == EARS_POINTY) {
                lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
                lv_obj_set_user_data(o, (void *)(uintptr_t)i);
                lv_obj_add_event_cb(o, pointy_ear_draw_cb, LV_EVENT_DRAW_MAIN, (void *)&k_upright);
            } else if (ears == EARS_ROUND) {
                lv_obj_t *in = plain(o, UI_COLOR_EAR_IN);
                lv_obj_set_style_radius(in, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_size(in, REL(s, 170), REL(s, 170));
                lv_obj_center(in);
            }
        }
    }
    /* the face on the body: the cube's parts are children of the container, at body offsets */
    for (int i = 0; i < 2; i++) {
        if (k_face[stage].cheeks || k_theme[t].pouches) {
            lv_obj_t *ch = plain(c, UI_COLOR_CHEEK);
            lv_obj_set_style_radius(ch, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_bg_opa(ch, k_theme[t].pouches ? 140 : 110, 0);
            if (k_theme[t].pouches) {
                lv_obj_set_size(ch, REL(s, 240), REL(s, 160));
                lv_obj_set_pos(ch, bx + REL(s, i ? 740 : 20), by + REL(s, 580));
            } else {
                lv_obj_set_size(ch, REL(s, 170), REL(s, 95));
                lv_obj_set_pos(ch, bx + REL(s, i ? 790 : 40), by + REL(s, 650));
            }
        }
        const int32_t w = REL(s, k_face[stage].eye_w), h = REL(s, k_face[stage].eye_h);
        lv_obj_t *eye = plain(c, UI_COLOR_FACE);
        lv_obj_set_style_radius(eye, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_size(eye, w, h);
        lv_obj_set_pos(eye, bx + REL(s, i ? EYE_X_R : EYE_X_L) - w / 2,
                       by + REL(s, k_face[stage].eye_y) - h / 2);
        /* the sparkle, as on the big Kuboli; at least 3 px: a round 2 px dot is grey after the
         * smoothing, small figures (the maze) had no shine in their eyes */
        const int32_t sp = LV_MAX(3, REL(s, 50));
        lv_obj_t *spark = plain(c, 0xFFFFFF);
        lv_obj_set_style_radius(spark, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_size(spark, sp, sp);
        lv_obj_set_pos(spark, bx + REL(s, (i ? EYE_X_R : EYE_X_L) + 25) - sp / 2,
                       by + REL(s, k_face[stage].eye_y - 35) - sp / 2);
    }
    const int32_t ny =
        (k_face[stage].eye_y + k_face[stage].eye_h / 2 + k_face[stage].mouth_y - 60) / 2;
    if (k_theme[t].nose) {
        const bool big = t == PET_THEME_PUPPY;
        const int32_t nw = REL(s, big ? 150 : 90), nh = REL(s, big ? 95 : 60);
        lv_obj_t *n = plain(c, k_theme[t].nose);
        lv_obj_set_style_radius(n, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_size(n, nw, nh);
        lv_obj_set_pos(n, bx + s / 2 - nw / 2, by + REL(s, ny) - nh / 2);
    }
    for (int i = 0; k_theme[t].whiskers && i < 4; i++) {
        lv_obj_t *wh = plain(c, UI_COLOR_FACE);
        lv_obj_set_style_bg_opa(wh, 200, 0);
        lv_obj_set_size(wh, REL(s, 220), LV_MAX(2, REL(s, 18)));
        lv_obj_set_pos(wh, bx + REL(s, i & 1 ? 780 : 0), by + REL(s, ny + (i < 2 ? 0 : 75)));
    }
    const int32_t w = REL(s, k_face[stage].mouth_w);
    const int32_t mouth_bottom = REL(s, k_face[stage].mouth_y) + w / 2 - REL(s, 60);
    if (k_theme[t].teeth || k_theme[t].tongue) {
        const int32_t tw = REL(s, 120), th = REL(s, k_theme[t].teeth ? 85 : 130);
        lv_obj_t *o = plain(c, k_theme[t].teeth ? 0xFFFFFF : UI_COLOR_TONGUE);
        lv_obj_set_style_radius(o, k_theme[t].teeth ? 2 : LV_RADIUS_CIRCLE, 0);
        lv_obj_set_size(o, tw, th);
        lv_obj_set_pos(o, bx + s / 2 - tw / 2, by + mouth_bottom - REL(s, 35));
    }
    lv_obj_t *m = lv_arc_create(c);
    lv_obj_remove_style_all(m);
    lv_obj_set_clickable(m, false);
    lv_obj_set_style_arc_color(m, lv_color_hex(UI_COLOR_FACE), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(m, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(m, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(m, LV_MAX(2, REL(s, 45)), LV_PART_INDICATOR);
    lv_arc_set_bg_angles(m, 0, 0);
    lv_arc_set_angles(m, 30, 150);
    lv_obj_set_size(m, w, w);
    lv_obj_set_pos(m, bx + s / 2 - w / 2, by + mouth_bottom - w);
    return c;
}

void ui_kuboli_body_area(lv_area_t *out)
{
    lv_obj_get_coords(k.body, out);
}

lv_point_t ui_kuboli_mouth(void)
{
    lv_area_t a;
    lv_obj_get_coords(k.body, &a);
    /* turned with the face when fallen over (2026-11-03: the apple and the toothbrush counted
     * at the mouth of the standing Kuboli) */
    int32_t dx = 0, dy = REL(k.size, MOUTH_Y) - k.size / 2;
    for (uint8_t i = 0; i < k.orient; i++) { /* one quarter turn clockwise (y points down) */
        const int32_t t = dx;
        dx = -dy;
        dy = t;
    }
    return (lv_point_t){(a.x1 + a.x2) / 2 + dx, a.y1 + k.size / 2 + dy};
}

void ui_kuboli_debug_next_greeting(int g)
{
    k.forced_greeting = (int8_t)(g >= 0 && g < GREETINGS ? g : -1);
}

static void greet(void)
{
    uint8_t g = (uint8_t)lv_rand(0, GREETINGS - 2);
    if (g >= k.greeting) {
        g++; /* skips the previous variant */
    }
    if (k.forced_greeting >= 0) {
        g = (uint8_t)k.forced_greeting;
        k.forced_greeting = -1;
    }
    if (k.orient != 0) {
        g = 3; /* lying on a side: no arms or somersault, a hop with hearts */
    }
    k.greeting = g;
    switch (g) {
    case 0:
    case 1:
        k.arm_mode = ARM_WAVE;
        arm_up(1 - g); /* 0: right hand (as before), 1: left hand */
        break;
    case 2:
        k.arm_mode = ARM_CHEER;
        arm_up(0);
        arm_up(1);
        anim(k.body, set_ty, 0, -16, 166, 4, true, lv_anim_path_ease_out);
        break;
    case 3:
        anim(k.body, set_ty, 0, -40, 260, 2, true, lv_anim_path_ease_out);
        hearts();
        break;
    case 4:
    default:
        salto();
        hearts();
        break;
    }
}

bool ui_kuboli_animating(void)
{
    return k.reacting || k.transforming || k.unwrapping || lv_anim_get(k.body, set_tip) != NULL ||
           lv_anim_get(k.body, set_squash) != NULL;
}

/* ---- growing up: the birthday cake (user, 2026-10-21) ---------------------------------- */

static void cake_layout(void)
{
    const int32_t s = k.size;
    const int32_t w = REL(s, 600), h = w * 100 / 82;
    /* beside the body on the right, standing on the same floor */
    const int32_t cx = BODY_X + s + REL(s, 40), cy = BODY_Y + s - h;
    lv_obj_set_size(k.cake, w, h);
    lv_obj_set_pos(k.cake, cx, cy);
    static const int16_t k_tier[3][3] = {{1000, 260, 0}, {760, 220, 250}, {520, 190, 460}};
    for (int i = 0; i < 3; i++) { /* width, height, bottom in permille of the cake */
        const int32_t tw = w * k_tier[i][0] / 1000, th = h * k_tier[i][1] / 1000;
        const int32_t ty = h - h * k_tier[i][2] / 1000 - th;
        lv_obj_set_size(k.cake_part[i], tw, th);
        lv_obj_set_pos(k.cake_part[i], (w - tw) / 2, ty);
        lv_obj_set_size(k.cake_part[3 + i], tw, th * 32 / 100); /* cream on top */
        lv_obj_set_pos(k.cake_part[3 + i], (w - tw) / 2, ty);
    }
    lv_obj_set_size(k.cake_part[6], w * 84 / 100, LV_MAX(2, h * 3 / 100)); /* ribbon */
    lv_obj_set_pos(k.cake_part[6], w * 8 / 100, h - h * 9 / 100);
    const int32_t cw = LV_MAX(3, w * 6 / 100), ch = h * 17 / 100; /* candle */
    lv_obj_set_size(k.cake_part[7], cw, ch);
    lv_obj_set_pos(k.cake_part[7], (w - cw) / 2, h - h * 65 / 100 - ch);
    const int32_t fw = LV_MAX(4, w * 10 / 100), fh = fw * 3 / 2; /* flame */
    lv_obj_set_size(k.flame, fw, fh);
    lv_obj_set_pos(k.flame, (w - fw) / 2, h - h * 65 / 100 - ch - fh + 2);
    lv_obj_set_size(k.smoke, fw, fw); /* beside the cake: it rises above the cake's area */
    lv_obj_set_pos(k.smoke, cx + (w - fw) / 2, cy + h - h * 65 / 100 - ch - fw);
}

static void cake_opa(void *obj, int32_t v)
{
    (void)obj;
    for (int i = 0; i < CAKE_PARTS; i++) { /* part by part: a faded container needs a layer */
        lv_obj_set_style_bg_opa(k.cake_part[i], (lv_opa_t)v, 0);
    }
}

static void flame_flicker(void *obj, int32_t v)
{
    lv_obj_set_style_bg_opa(obj, (lv_opa_t)v, 0);
}

static void halo_glow(void *obj, int32_t v)
{
    lv_obj_set_style_bg_opa(obj, (lv_opa_t)v, 0);
}

static void grow_wiggle_cb(lv_timer_t *t)
{
    (void)t;
    if (k.growing && !k.grow_playing && !k.reacting) {
        shake(6, 90, 3);
    }
}

static void cake_tapped_cb(lv_event_t *e)
{
    (void)e;
    if (k.growing && !k.grow_playing && k.grow_tapped) {
        k.grow_tapped();
    }
}

static void cake_create(void)
{
    k.cake = lv_obj_create(k.root);
    lv_obj_remove_style_all(k.cake);
    lv_obj_set_scrollable(k.cake, false);
    lv_obj_set_ext_click_area(k.cake, 16);
    lv_obj_add_event_cb(k.cake, cake_tapped_cb, LV_EVENT_PRESSED, NULL);
    static const uint32_t k_color[CAKE_PARTS] = {0xFF8AA0,
                                                 0xA46BFF,
                                                 0x5AB8FF, /* tiers */
                                                 UI_COLOR_CAKE_CREAM,
                                                 UI_COLOR_CAKE_CREAM,
                                                 UI_COLOR_CAKE_CREAM, /* cream tops */
                                                 UI_COLOR_ENERGY,     /* ribbon */
                                                 UI_COLOR_SATIETY,    /* candle */
                                                 UI_COLOR_ENERGY};    /* flame */
    for (int i = 0; i < CAKE_PARTS; i++) {
        k.cake_part[i] = plain(k.cake, k_color[i]);
        lv_obj_set_style_radius(k.cake_part[i], i == 8 ? LV_RADIUS_CIRCLE : 6, 0);
    }
    k.flame = k.cake_part[8];
    k.smoke = plain(k.root, UI_COLOR_MUTED); /* the cake would clip it */
    lv_obj_set_style_radius(k.smoke, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_hidden(k.smoke, true);
    lv_obj_set_hidden(k.cake, true);
    for (int i = 0; i < SPARKS; i++) { /* the swirl of sparks while it grows */
        k.glitter[i] = plain(k.root, UI_COLOR_ENERGY);
        lv_obj_set_style_radius(k.glitter[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_hidden(k.glitter[i], true);
    }
    k.grow_wiggle = lv_timer_create(grow_wiggle_cb, GROW_WIGGLE_MS, NULL);
}

void ui_kuboli_set_growing(bool on, void (*tapped)(void))
{
    if (!k.initialized || on == k.growing || k.grow_playing) {
        return;
    }
    k.growing = on;
    k.grow_tapped = tapped;
    lv_anim_delete(k.halo, halo_glow);
    lv_anim_delete(k.flame, flame_flicker);
    lv_obj_set_style_bg_opa(k.halo, HALO_OPA, 0);
    if (!on) {
        lv_obj_set_hidden(k.cake, true);
        lv_obj_set_hidden(k.smoke, true);
        return;
    }
    cake_layout();
    cake_opa(NULL, LV_OPA_COVER);
    lv_obj_set_hidden(k.smoke, true);
    lv_obj_set_hidden(k.cake, false);
    anim(k.halo, halo_glow, 38, 150, 800, LV_ANIM_REPEAT_INFINITE, true, lv_anim_path_ease_in_out);
    anim(k.flame, flame_flicker, LV_OPA_COVER, LV_OPA_60, 260, LV_ANIM_REPEAT_INFINITE, true,
         lv_anim_path_ease_in_out);
}

bool ui_kuboli_growing(void)
{
    return k.growing;
}

/* v 0..1000: the sparks circle outwards around the body, 1.4 turns, and fade at the end */
static void spark_swirl(void *obj, int32_t v)
{
    (void)obj;
    const int32_t s = k.size, cx = BODY_X + s / 2, cy = BODY_Y + s / 2;
    const int32_t r = s * 50 / 100 + s * 30 / 100 * v / 1000, d = LV_MAX(6, REL(s, 70));
    for (int i = 0; i < SPARKS; i++) {
        const int32_t a = (int32_t)(i * 3600 / SPARKS) + v * 504 / 100; /* 0.1 degrees */
        const int32_t x = cx + r * lv_trigo_cos((int16_t)((a / 10) % 360)) / LV_TRIGO_SIN_MAX;
        const int32_t y = cy + r * lv_trigo_sin((int16_t)((a / 10) % 360)) / LV_TRIGO_SIN_MAX;
        lv_obj_set_size(k.glitter[i], d, d);
        lv_obj_set_pos(k.glitter[i], x - d / 2, y - d / 2);
        lv_obj_set_style_bg_opa(k.glitter[i],
                                v < 700 ? LV_OPA_COVER : (lv_opa_t)(255 * (1000 - v) / 300), 0);
        lv_obj_set_hidden(k.glitter[i], v >= 1000);
    }
}

static void smoke_rise(void *obj, int32_t v)
{
    lv_obj_set_style_translate_y(obj, -v * REL(k.size, 300) / 1000, 0);
    lv_obj_set_style_bg_opa(obj, (lv_opa_t)(180 * (1000 - v) / 1000), 0);
}

static void grow_done(lv_anim_t *a)
{
    (void)a;
    k.grow_playing = false;
    k.reacting = false;
    apply_face();
}

static void grow_bigger_cb(lv_timer_t *t)
{
    (void)t;
    lv_obj_set_hidden(k.cake, true);
    lv_obj_set_hidden(k.smoke, true);
    k.growing = false;
    if (k.grow_step) {
        k.grow_step(); /* the pet grows: ui_kuboli_update() takes the new size */
    }
    /* a hop with squash and stretch: no rotation (it would need a full-size layer) */
    lv_anim_delete(k.root, set_ty);
    anim(k.root, set_ty, 0, -REL(k.size, 300), 260, 0, true, lv_anim_path_ease_out);
    lv_anim_t q;
    lv_anim_init(&q);
    lv_anim_set_var(&q, k.body);
    lv_anim_set_exec_cb(&q, set_squash);
    lv_anim_set_values(&q, 760, 1000);
    lv_anim_set_delay(&q, 520);
    lv_anim_set_duration(&q, LAND_MS);
    lv_anim_set_path_cb(&q, lv_anim_path_overshoot);
    lv_anim_set_completed_cb(&q, grow_done);
    lv_anim_start(&q);
    layout_eyes(EYES_OPEN);
    layout_mouth(MOUTH_BIG);
    hearts();
}

void ui_kuboli_grow(void (*step)(void))
{
    if (!k.initialized || !k.growing || k.grow_playing) {
        return;
    }
    k.grow_playing = true;
    k.reacting = true; /* idle actions and blinking wait */
    k.grow_step = step;
    lv_anim_delete(k.halo, halo_glow);
    /* back to the faint glow: deleting the pulse left it as bright as it was (user, 2026-10-21) */
    lv_obj_set_style_bg_opa(k.halo, HALO_OPA, 0);
    lv_anim_delete(k.flame, flame_flicker);
    lv_anim_delete(k.body, set_tx);
    set_tx(k.body, 0);
    layout_eyes(EYES_OPEN);
    layout_mouth(MOUTH_O);
    lv_obj_set_style_bg_opa(k.flame, LV_OPA_TRANSP, 0); /* blown out */
    lv_obj_set_hidden(k.smoke, false);
    anim(k.smoke, smoke_rise, 0, 1000, 900, 0, false, lv_anim_path_ease_out);
    lv_anim_t f;
    lv_anim_init(&f);
    lv_anim_set_var(&f, k.cake);
    lv_anim_set_exec_cb(&f, cake_opa);
    lv_anim_set_values(&f, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_delay(&f, 250);
    lv_anim_set_duration(&f, 400);
    lv_anim_start(&f);
    lv_anim_t sp;
    lv_anim_init(&sp);
    lv_anim_set_var(&sp, k.root);
    lv_anim_set_exec_cb(&sp, spark_swirl);
    lv_anim_set_values(&sp, 0, 1000);
    lv_anim_set_delay(&sp, 500);
    lv_anim_set_duration(&sp, GROW_SPARK_MS);
    lv_anim_set_path_cb(&sp, lv_anim_path_ease_out);
    lv_anim_start(&sp);
    /* the moment it grows: in the middle of the swirl */
    lv_timer_t *t = lv_timer_create(grow_bigger_cb, 800, NULL);
    lv_timer_set_repeat_count(t, 1);
}

uint8_t ui_kuboli_debug_halo_opa(void)
{
    return lv_obj_get_style_bg_opa(k.halo, 0);
}
