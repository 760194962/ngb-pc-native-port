#include "strings.h"

Lang g_lang = Lang::Zh;

namespace {

struct Pair {
    const wchar_t *zh, *en;
};

const Pair kText[(int)Str::Count] = {
#define X(name, zh, en) {zh, en},
#include "strings.inc"
#undef X
};

} // namespace

const wchar_t *S(Str s) { return g_lang == Lang::Zh ? kText[(int)s].zh : kText[(int)s].en; }
