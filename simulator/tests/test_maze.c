/* The marble maze behind the ball button (user, 2026-11-08, mockup L2 with three rounds): tilting
 * rolls Kuboli through three mazes; hearts lie on the way, the door (rounds 1 and 2) or the
 * treasure chest (round 3) opens once all are collected. */
#include <stdio.h>
#include <string.h>

#include "minigame.h"
#include "sim.h"
#include "ui_games.h"

#define BALL_BTN_X (240 + (2 * 1 - 3) * 102 / 2)
#define BALL_BTN_Y (480 - 26 - 44)

static ui_games_debug_t game(void)
{
    ui_games_debug_t d;
    ui_games_debug(&d);
    return d;
}

static void start_maze(void)
{
    ui_input_activity();
    run_for(300);
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    EXPECT(c.chooser && c.tile_maze.x > 0, "no maze tile in the chooser");
    tap(c.tile_maze.x, c.tile_maze.y);
    tilt_for(0, 0, 1000, 200); /* lying flat: the tilt is measured from here */
}

static int field_of(const mg_maze_t *m, int32_t v, int32_t origin)
{
    return (int)((v / 16 - origin) / mg_maze_cell(m));
}

/* one tilt sample (100 ms, the IMU's rate here) towards the next field on the shortest way to
 * the next heart, or the goal */
static void steer(const mg_maze_t *m)
{
    const int fx = field_of(m, m->x, MG_MAZE_X1), fy = field_of(m, m->y, MG_MAZE_Y1);
    int tx = m->n - 1, ty = m->n - 1;
    for (int i = 0; i < m->hearts; i++) {
        if (m->heart_on & (1u << i)) {
            tx = m->heart_x[i], ty = m->heart_y[i];
            break;
        }
    }
    int dist[MG_MAZE_MAX][MG_MAZE_MAX];
    memset(dist, -1, sizeof(dist));
    int qx[36], qy[36], h = 0, e = 0;
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    dist[ty][tx] = 0;
    qx[e] = tx, qy[e++] = ty;
    while (h < e) {
        const int x = qx[h], y = qy[h++];
        for (int i = 0; i < 4; i++) {
            const int a = x + d[i][0], b = y + d[i][1];
            if (a >= 0 && b >= 0 && a < m->n && b < m->n && dist[b][a] < 0 &&
                mg_maze_open(m, x, y, d[i][0], d[i][1])) {
                dist[b][a] = dist[y][x] + 1;
                qx[e] = a, qy[e++] = b;
            }
        }
    }
    int nx = fx, ny = fy;
    for (int i = 0; i < 4; i++) {
        const int a = fx + d[i][0], b = fy + d[i][1];
        if (a >= 0 && b >= 0 && a < m->n && b < m->n && mg_maze_open(m, fx, fy, d[i][0], d[i][1]) &&
            dist[b][a] == dist[fy][fx] - 1) {
            nx = a, ny = b;
        }
    }
    const int32_t c = mg_maze_cell(m);
    const int32_t cx = (MG_MAZE_X1 + nx * c + c / 2) * 16, cy = (MG_MAZE_Y1 + ny * c + c / 2) * 16;
    int32_t ax = (cx - m->x) / 3, ay = (cy - m->y) / 3; /* gentler: one sample per 100 ms */
    ax = LV_CLAMP(-600, ax, 600);
    ay = LV_CLAMP(-600, ay, 600);
    /* the lateral tilt is -x (TILT_SIGN_X), the vertical one y from the flat start */
    tilt_for((int16_t)-ax, (int16_t)ay, 800, 100);
}

/* a whole game by tilting alone: three rounds, hearts, the door opening, the chest at the end;
 * it counts as one play */
SIM_TEST(maze_full_game)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    start_maze();
    ui_games_debug_t g = game();
    EXPECT(g.maze && g.round == 0, "the maze did not start");
    shot("53a-labyrinth-runde-1");
    bool door_open_seen = false, chest_seen = false;
    int shots = 0, round = 0;
    for (int t = 0; t < 240000 && game().maze; t += 100) {
        const mg_maze_t *m = ui_games_debug_maze();
        if (!m) {
            break;
        }
        if (m->round != round && m->round < MG_MAZE_ROUNDS) { /* a long game fills the trace */
            round = m->round;
            trace_clear();
        }
        if (m->round_won) {
            g = game();
            if (g.maze_goal_open && m->round < MG_MAZE_ROUNDS - 1 && !door_open_seen) {
                door_open_seen = true;
                run_for(600); /* the door has swung open */
                shot("53b-labyrinth-tuer-offen");
            } else if (g.maze_goal_open && m->round == MG_MAZE_ROUNDS - 1 && !chest_seen) {
                chest_seen = true;
                run_for(600);
                shot("53d-labyrinth-schatzkiste");
            }
            tilt_for(0, 0, 1000, 100);
            continue;
        }
        if (m->round == 1 && shots == 0) {
            shots++;
            shot("53c-labyrinth-runde-2");
        }
        steer(m);
    }
    EXPECT(door_open_seen && chest_seen, "the door (%d) or the chest (%d) was not seen open",
           door_open_seen, chest_seen);
    EXPECT(traced("game maze round 3 won") && traced("game maze done 3"),
           "the game was not finished:\n%s", trace_text());
    for (int i = 0; i < 30 && game().open; i++) {
        run_for(100);
    }
    EXPECT(!game().open, "the game did not close at the end");
    EXPECT(traced("game closed, played 3") && traced("action play ok"),
           "it did not count as a play:\n%s", trace_text());
}

/* closed with the X before a round was won: not played; the device lying still does not roll */
SIM_TEST(maze_closed_early)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    start_maze();
    const mg_maze_t *m = ui_games_debug_maze();
    EXPECT(m != NULL, "the maze did not start");
    const int32_t x = m ? m->x : 0, y = m ? m->y : 0;
    tilt_for(0, 0, 1000, 2000); /* flat and still */
    m = ui_games_debug_maze();
    EXPECT(m && m->x == x && m->y == y, "Kuboli rolled without a tilt");
    const ui_games_debug_t g = game();
    tap(g.close.x, g.close.y);
    run_for(300);
    EXPECT(!game().open && traced("game closed, not played"), "the X did not close it unplayed");
}

/* every stage and look in all three mazes: the screen checks pass, the game's Kuboli is drawn in
 * the child's look and its eyes shine */
SIM_TEST(maze_every_look)
{
    static const int k_age[3] = {1, 4, 15};
    for (int st = 0; st < 3; st++) {
        for (int th = 0; th < PET_THEME_COUNT; th++) {
            pet_state_t s = pet_with(k_age[st], 80, 80, 40, 80, false);
            s.themes = 0x7E;
            s.theme = (uint8_t)th;
            set_pet(&s);
            start_maze();
            expect_game_look(st, th);
            expect_game_eyes_shine(st, th);
            for (int t = 0; t < 120000 && game().maze; t += 100) {
                const mg_maze_t *m = ui_games_debug_maze();
                if (!m) {
                    break;
                }
                if (m->round_won) {
                    tilt_for(0, 0, 1000, 100);
                    continue;
                }
                steer(m);
                if (t % 3000 == 0) {
                    char name[48];
                    snprintf(name, sizeof(name), "maze %d/%d %d", st, th, t / 3000);
                    check_screen(name);
                }
            }
            ui_games_close();
            run_for(2000);
        }
    }
}

/* held tilted towards the child at the start (user, 2026-11-08: rolling down needed the device
 * held too far down, then the screen could not be seen and Kuboli stopped): 20 degrees further
 * down rolls as strongly as 20 degrees up, and beyond upright it still rolls down */
SIM_TEST(maze_tilt_down)
{
    pet_state_t s = pet_with(15, 80, 80, 50, 80, false);
    set_pet(&s);
    ui_input_activity();
    run_for(300);
    tap(BALL_BTN_X, BALL_BTN_Y);
    run_for(400);
    const ui_games_debug_t c = game();
    tap(c.tile_maze.x, c.tile_maze.y);
    tilt_for(0, 643, 766, 300); /* 40 degrees towards the child: the start */
    tilt_for(0, 866, 500, 200); /* 60 degrees: 20 further down */
    const mg_maze_t *m = ui_games_debug_maze();
    const int32_t down = m ? m->tilt_y : 0;
    tilt_for(0, 342, 940, 200); /* 20 degrees: 20 further up */
    m = ui_games_debug_maze();
    const int32_t up = m ? m->tilt_y : 0;
    EXPECT(down >= 400, "20 degrees down rolls only weakly (%d)", (int)down);
    EXPECT(up <= -400, "20 degrees up rolls only weakly (%d)", (int)up);
    EXPECT(down + up < 120 && down + up > -120, "down %d and up %d not alike", (int)down, (int)up);
    tilt_for(0, 940, -342, 200); /* 110 degrees: past upright, screen facing up and away */
    m = ui_games_debug_maze();
    EXPECT(m && m->tilt_y >= 900, "past upright it no longer rolls down (%d)",
           m ? (int)m->tilt_y : 0);
}
