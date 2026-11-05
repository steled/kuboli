#include "texts.h"

static const char *const k_text[TXT_LANG_COUNT][TXT_COUNT] = {
    [TXT_LANG_DE] =
        {
#define TXT(id, de, en) [id] = de,
#include "texts.def"
#undef TXT
        },
    [TXT_LANG_EN] =
        {
#define TXT(id, de, en) [id] = en,
#include "texts.def"
#undef TXT
        },
};

static txt_lang_t s_lang = TXT_LANG_DE;

const char *txt_in(txt_lang_t lang, txt_t id)
{
    if ((unsigned)lang >= TXT_LANG_COUNT || (unsigned)id >= TXT_COUNT) {
        return "?";
    }
    return k_text[lang][id];
}

const char *txt(txt_t id)
{
    return txt_in(s_lang, id);
}

void txt_set_lang(txt_lang_t lang)
{
    if ((unsigned)lang < TXT_LANG_COUNT) {
        s_lang = lang;
    }
}

txt_lang_t txt_lang(void)
{
    return s_lang;
}
