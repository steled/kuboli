#ifndef TEXTS_H
#define TEXTS_H

/* Every text the child or the parents see (ADR 0005, 2026-11-05): one table, texts.def, so a
 * second language is one more column there. tools/check-texts.py finds texts outside it. A text
 * with placeholders keeps them in every language, in the same order; singular and plural are
 * two texts. The admin page and the diagnosis screen stay German (developer only). */

typedef enum {
#define TXT(id, de) id,
#include "texts.def"
#undef TXT
    TXT_COUNT
} txt_t;

/* The text in the current language (German for now). */
const char *txt(txt_t id);

#endif
