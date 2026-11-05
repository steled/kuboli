#include "texts.h"

static const char *const k_de[TXT_COUNT] = {
#define TXT(id, de) [id] = de,
#include "texts.def"
#undef TXT
};

const char *txt(txt_t id)
{
    return (unsigned)id < TXT_COUNT ? k_de[id] : "?";
}
