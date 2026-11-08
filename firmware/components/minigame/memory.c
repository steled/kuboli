/* Memory (user, 2026-11-08, mockup M1): pairs of cards showing Kuboli in costumes that are easy
 * to tell apart. Three rounds, 3, 4 and 6 pairs (3 x 2, 4 x 2, 4 x 3). A card turns on a tap;
 * two of a kind stay open, two different ones are shown, then turn back (the UI calls
 * mg_memory_cover() after a moment). No time limit, no counting of misses. No LVGL (ADR 0020). */
#include "minigame.h"

#include <string.h>

static const uint8_t k_pairs[MG_MEMORY_ROUNDS] = {3, 4, 6};
static const uint8_t k_cols[MG_MEMORY_ROUNDS] = {3, 4, 4};

static uint32_t rnd(mg_memory_t *m)
{
    m->rng = m->rng * 1103515245u + 12345u;
    return m->rng >> 16;
}

/* round m->round: which motifs, shuffled into the grid, all face down */
static void deal(mg_memory_t *m)
{
    m->pairs = k_pairs[m->round];
    m->cols = k_cols[m->round];
    m->rows = (uint8_t)(m->pairs * 2 / m->cols);
    uint8_t motifs[MG_MEMORY_MOTIFS];
    for (uint8_t i = 0; i < MG_MEMORY_MOTIFS; i++) {
        motifs[i] = i;
    }
    for (int i = MG_MEMORY_MOTIFS - 1; i > 0; i--) { /* the round's motifs: the first ones */
        const int j = (int)(rnd(m) % (uint32_t)(i + 1));
        const uint8_t t = motifs[i];
        motifs[i] = motifs[j], motifs[j] = t;
    }
    const int n = m->pairs * 2;
    for (int i = 0; i < n; i++) {
        m->motif[i] = motifs[i / 2];
    }
    for (int i = n - 1; i > 0; i--) { /* the cards on the table */
        const int j = (int)(rnd(m) % (uint32_t)(i + 1));
        const uint8_t t = m->motif[i];
        m->motif[i] = m->motif[j], m->motif[j] = t;
    }
    memset(m->card, MG_CARD_DOWN, sizeof(m->card));
    m->first = m->second = -1;
    m->found = 0;
    m->round_won = false;
}

void mg_memory_init(mg_memory_t *m, uint32_t seed)
{
    memset(m, 0, sizeof(*m));
    m->rng = seed ? seed : 1;
    deal(m);
}

mg_memory_result_t mg_memory_tap(mg_memory_t *m, int card)
{
    if (mg_memory_done(m) || m->round_won || m->second >= 0 || card < 0 || card >= m->pairs * 2 ||
        m->card[card] != MG_CARD_DOWN) {
        return MG_MEMORY_INVALID;
    }
    m->card[card] = MG_CARD_OPEN;
    if (m->first < 0) {
        m->first = (int8_t)card;
        return MG_MEMORY_FIRST;
    }
    if (m->motif[m->first] != m->motif[card]) {
        m->second = (int8_t)card;
        return MG_MEMORY_MISMATCH;
    }
    m->card[m->first] = m->card[card] = MG_CARD_MATCHED;
    m->first = -1;
    m->found++;
    m->round_won = m->found == m->pairs;
    return MG_MEMORY_MATCH;
}

void mg_memory_cover(mg_memory_t *m)
{
    if (m->second < 0) {
        return;
    }
    m->card[m->first] = m->card[m->second] = MG_CARD_DOWN;
    m->first = m->second = -1;
}

bool mg_memory_next(mg_memory_t *m)
{
    if (!m->round_won || mg_memory_done(m)) {
        return false;
    }
    m->round++;
    if (mg_memory_done(m)) {
        m->round_won = false;
        return false;
    }
    deal(m);
    return true;
}

bool mg_memory_done(const mg_memory_t *m)
{
    return m->round >= MG_MEMORY_ROUNDS;
}
