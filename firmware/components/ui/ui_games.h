#ifndef UI_GAMES_H
#define UI_GAMES_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "pet_core.h"

/* The mini games behind the ball button (ADR 0020): a chooser of picture tiles, then the game,
 * on the top layer like the children's menu. The rules live in components/minigame. */

typedef struct {
    pet_stage_t stage; /* Kubolis look in the game */
    pet_theme_t theme;
    uint32_t seed;
    void (*done)(bool played); /* closed; played: at least one round was played */
    void (*sound)(int which);  /* UI_GAME_SOUND_* */
    void (*trace)(const char *event);
} ui_games_ctx_t;

enum { UI_GAME_SOUND_HIT = 0, UI_GAME_SOUND_MISS, UI_GAME_SOUND_DONE, UI_GAME_SOUND_TAP };

void ui_games_open(const ui_games_ctx_t *ctx);
bool ui_games_is_open(void);
/* A game runs (not just the chooser): the screen stays on (user, 2026-10-22). */
bool ui_games_playing(void);
/* The accelerometer sideways while a game runs (mg, > 0: right side down). True when it steers
 * (catching hearts by tilting is playing: the screen stays on). */
bool ui_games_tilt(int32_t lateral_mg);
/* Ends whatever is open (screen off, alarm, critical battery); calls done(). */
void ui_games_close(void);

/* simulator checks: where things are */
typedef struct {
    bool open, chooser, hide, waiting, ball, ball_ready, catching;
    uint8_t round, hits, kuboli_place, throws, caught, spawned;
    lv_point_t tile_hide, tile_ball, tile_catch, bush[3], close; /* centres; bushes by place */
    lv_point_t ball_pos, kub_pos; /* ball: drawn centre; Kuboli: where the rules have it */
    lv_point_t kub_drawn;         /* Kuboli as drawn, with its hops */
    pet_stage_t kub_stage;        /* the look the game's Kuboli was drawn in */
    int32_t kub_size;             /* its body, px */
    pet_theme_t kub_theme;
    int32_t heart_x; /* the lowest falling heart, -1: none */
} ui_games_debug_t;
void ui_games_debug(ui_games_debug_t *d);
/* shows or hides the game's Kuboli (the test of the hiding place compares the two pictures) */
void ui_games_debug_kuboli_shown(bool on);

#endif
