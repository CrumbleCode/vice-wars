// A line to type in, over the menu: the name of your gang, its tag, the name of a crew member. While it is open no key reaches
// the game. Part of turfwar.cpp, before onKey.
#pragma once

struct Typing {
    bool on = false, capitals = false;
    size_t most = 24;
    std::string title, hint, text;
    std::function<void(const std::string&)> done;
    std::function<std::string()> idea;  // Tab: something to start from
};
Typing g_typing;

// What the overlay's font draws, and what our own files and the ini can hold.
bool canType(wchar_t c) { return c >= 32 && c < 127 && !wcschr(L"|\"%=;#[]", c); }
std::string tidy(const std::string& s, size_t most) {
    std::string out;
    for (char c : s)
        if (canType(wchar_t(static_cast<unsigned char>(c))) && !(c == ' ' && (out.empty() || out.back() == ' '))) out += c;
    if (out.size() > most) out.resize(most);
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

void startTyping(std::string title, std::string hint, std::string text, size_t most, bool capitals, std::function<void(const std::string&)> done,
                 std::function<std::string()> idea) {
    g_typing = Typing{};
    g_typing.title = std::move(title), g_typing.hint = std::move(hint), g_typing.text = std::move(text);
    g_typing.most = most, g_typing.capitals = capitals, g_typing.done = std::move(done), g_typing.idea = std::move(idea);
    g_typing.on = true;
}

// The character on the key in your own keyboard layout, 0 for none.
wchar_t typedChar(DWORD key, BYTE scan) {
    BYTE state[256] = {};
    for (int k : {VK_SHIFT, VK_CONTROL, VK_MENU, VK_LSHIFT, VK_RSHIFT, VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU})
        if (GetAsyncKeyState(k) & 0x8000) state[k] = 0x80;
    state[VK_CAPITAL] = BYTE(GetKeyState(VK_CAPITAL) & 1);
    wchar_t out[4] = {};
    const DWORD window = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
    return ToUnicodeEx(key, scan, state, out, 4, 4, GetKeyboardLayout(window)) == 1 ? out[0] : 0;  // 4: leaves dead keys alone
}
void typeKey(DWORD key, BYTE scan, bool repeat) {
    Typing& t = g_typing;
    if (key == VK_ESCAPE || int(key) == g_cfg.menuKey) return void(t.on = false);
    if (key == VK_BACK) {
        if (!t.text.empty()) t.text.pop_back();
    } else if (key == VK_TAB) {
        if (!repeat && t.idea) t.text = t.idea();
    } else if (key == VK_RETURN) {
        if (repeat) return;
        const std::string text = tidy(t.text, t.most);
        if (text.empty()) return;
        const auto done = t.done;
        t.on = false;
        done(text);
    } else if (wchar_t c = typedChar(key, scan); c && canType(c) && t.text.size() < t.most) {
        t.text += t.capitals ? char(std::toupper(int(c))) : char(c);
    }
}
