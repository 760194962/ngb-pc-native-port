#include "keys.h"

namespace keys {

std::wstring display(uint16_t k)
{
    if (!k) return L"";
    bool oem = (k >= 0xBA && k <= 0xC0) || (k >= 0xDB && k <= 0xDF) || k == 0xE2;
    if (oem) { // the character printed on the key in the current layout
        wchar_t buf[32];
        UINT sc = MapVirtualKeyW(k, MAPVK_VK_TO_VSC);
        if (sc && GetKeyNameTextW((LONG)(sc << 16), buf, 32) > 0) return buf;
    }
    std::string n = keynames::ini_name(k);
    return std::wstring(n.begin(), n.end());
}

uint16_t from_message(WPARAM vk, LPARAM lp)
{
    UINT sc = (lp >> 16) & 0xFF;
    bool ext = (lp >> 24) & 1;
    if (vk == VK_SHIFT) return (uint16_t)MapVirtualKeyW(sc, MAPVK_VSC_TO_VK_EX);
    if (vk == VK_CONTROL) return ext ? VK_RCONTROL : VK_LCONTROL;
    if (vk == VK_MENU) return ext ? VK_RMENU : VK_LMENU;
    return (uint16_t)vk;
}

} // namespace keys
