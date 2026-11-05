/* The text table (ADR 0005): every language has every text, with the same placeholders in the
 * same order (a missing or swapped %d would print garbage or crash snprintf). */
#include <string.h>

#include "test_common.h"
#include "texts.h"

/* the placeholders of a printf format, e.g. "%d %s %%" -> "d,s,%," (flags and width count) */
static void placeholders(const char *fmt, char *out, size_t len)
{
    size_t o = 0;
    out[0] = 0;
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') {
            continue;
        }
        const char *start = ++p;
        while (*p && strchr("-+ #0123456789.lhzjt", *p)) {
            p++;
        }
        if (!*p) {
            break;
        }
        const size_t n = (size_t)(p - start) + 1;
        if (o + n + 2 < len) {
            memcpy(out + o, start, n);
            o += n;
            out[o++] = ',';
            out[o] = 0;
        }
    }
}

static void test_same_placeholders(void)
{
    for (int id = 0; id < TXT_COUNT; id++) {
        char de[64], other[64];
        placeholders(txt_in(TXT_LANG_DE, (txt_t)id), de, sizeof(de));
        for (int l = 0; l < TXT_LANG_COUNT; l++) {
            const char *t = txt_in((txt_lang_t)l, (txt_t)id);
            CHECK(t[0] != 0); /* every column is filled (texts.def) */
            placeholders(t, other, sizeof(other));
            if (strcmp(de, other) != 0) {
                printf("FAIL text %d, language %d: placeholders \"%s\", German \"%s\" (%s)\n", id,
                       l, other, de, t);
                failures++;
            }
        }
    }
}

static void test_placeholder_parser(void)
{
    char b[64];
    placeholders("Noch %u %% und %02u:%02u, %s%s", b, sizeof(b));
    CHECK(strcmp(b, "u,%,02u,02u,s,s,") == 0);
    placeholders("Bedürfn. 25 %", b, sizeof(b)); /* a lone percent sign: no placeholder */
    CHECK(strcmp(b, "") == 0);
}

static void test_language_switch(void)
{
    CHECK(txt_lang() == TXT_LANG_DE);
    CHECK(strcmp(txt(TXT_NO), "Nein") == 0);
    txt_set_lang(TXT_LANG_EN);
    CHECK(txt_lang() == TXT_LANG_EN);
    CHECK(strcmp(txt(TXT_NO), "No") == 0);
    txt_set_lang(TXT_LANG_COUNT); /* invalid: unchanged */
    CHECK(txt_lang() == TXT_LANG_EN);
    txt_set_lang(TXT_LANG_DE);
    CHECK(strcmp(txt(TXT_NO), "Nein") == 0);
    CHECK(strcmp(txt_in(TXT_LANG_EN, TXT_COUNT), "?") == 0);
    CHECK(strcmp(txt_in(TXT_LANG_COUNT, TXT_NO), "?") == 0);
}

void test_texts(void)
{
    test_placeholder_parser();
    test_same_placeholders();
    test_language_switch();
}
