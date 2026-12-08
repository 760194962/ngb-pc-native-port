// The launcher's text in Simplified Chinese and English.
#pragma once

enum class Lang { Zh, En };
extern Lang g_lang;

enum class Str {
#define X(name, zh, en) name,
#include "strings.inc"
#undef X
    Count
};

const wchar_t *S(Str s);
