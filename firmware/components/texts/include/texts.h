#ifndef TEXTS_H
#define TEXTS_H

/* Every text the child or the parents see (ADR 0005, 2026-11-05): one table, texts.def, with a
 * column per language. tools/check-texts.py finds texts outside it. A text with placeholders
 * keeps them in every language, in the same order (tests/test_texts.c); singular and plural are
 * two texts. The admin page and the diagnosis screen stay German (developer only). */

typedef enum {
#define TXT(id, de, en) id,
#include "texts.def"
#undef TXT
    TXT_COUNT
} txt_t;

typedef enum { TXT_LANG_DE = 0, TXT_LANG_EN, TXT_LANG_COUNT } txt_lang_t;

/* The text in the current language (German until txt_set_lang()). */
const char *txt(txt_t id);
/* The text in a given language (tests). */
const char *txt_in(txt_lang_t lang, txt_t id);
void txt_set_lang(txt_lang_t lang);
txt_lang_t txt_lang(void);

#endif
