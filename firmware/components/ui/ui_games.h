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
/* Ends whatever is open (screen off, alarm, critical battery); calls done(). */
void ui_games_close(void);

/* simulator checks: where things are */
typedef struct {
    bool open, chooser, hide, waiting, ball, ball_ready;
    uint8_t round, hits, kuboli_place, throws;
    lv_point_t tile_hide, tile_ball, bush[3], close; /* centres, by place for the bushes */
    lv_point_t ball_pos, kub_pos;
} ui_games_debug_t;
void ui_games_debug(ui_games_debug_t *d);
/* shows or hides the game's Kuboli (the test of the hiding place compares the two pictures) */
void ui_games_debug_kuboli_shown(bool on);

#endif
