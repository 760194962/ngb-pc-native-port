// Tests of the code the loader and the launcher share (shared/), run after every build (loader/CMakeLists.txt): a
// failure fails the build. docs/34 §3.
//   key names: every key the settings file can hold spelled and read back as itself, every spelling read case-blind,
//   "none" and nothing as no key; the layout: every input named once, no default key on two inputs, every default key
//   spelled by name (not 0xNN).
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <set>
#include <string>

#include "keynames.h"
#include "padlayout.h"

static int g_failed;

static void fail(const char *what, const std::string &detail)
{
    printf("shared_tests: FAILED %s: %s\n", what, detail.c_str());
    g_failed++;
}

static std::string lower(std::string s)
{
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

int main()
{
    // every key: name -> key -> the same name (the 256 virtual keys and the wheel)
    int keys = 0;
    for (unsigned k = 1; k <= keynames::KEY_WHEEL_DOWN; k++) {
        if (k > 0xFF && k < keynames::KEY_WHEEL_UP) continue;
        std::string n = keynames::ini_name((uint16_t)k);
        if (n.empty() || n == "none") fail("a key without a name", std::to_string(k));
        if (keynames::from_ini(n) != k) fail("a key read back as another", n + " " + std::to_string(k) + " -> " + std::to_string(keynames::from_ini(n)));
        if (keynames::from_ini(lower(n)) != k) fail("a name not read case-blind", lower(n));
        keys++;
    }
    // no key: written "none", read from "none", "NONE" and nothing; an unknown name is no key
    if (keynames::ini_name(0) != "none") fail("no key", keynames::ini_name(0));
    for (const char *s : {"none", "NONE", "", "NotAKey", "F25", "Num10"})
        if (keynames::from_ini(s)) fail("read as a key", s);

    // the layout
    std::set<std::string> names;
    std::set<uint16_t> defaults;
    for (int i = 0; i < padlayout::kInputs; i++) {
        if (!names.insert(padlayout::kIni[i]).second) fail("an input named twice", padlayout::kIni[i]);
        for (uint16_t k : padlayout::kDefaults[i]) {
            if (!k) continue;
            if (!defaults.insert(k).second) fail("a default key on two inputs", keynames::ini_name(k));
            if (keynames::ini_name(k).rfind("0x", 0) == 0) fail("a default key without a name", keynames::ini_name(k));
        }
        if (!padlayout::kDefaults[i][0]) fail("an input without a default key", padlayout::kIni[i]);
    }

    if (g_failed) {
        printf("shared_tests: %d failed\n", g_failed);
        return 1;
    }
    printf("shared_tests: %d keys round-trip, %d inputs, all passed\n", keys, padlayout::kInputs);
    return 0;
}
