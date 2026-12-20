// The game's map in Vice Wars' own colours, through VISE's game UI table (MIT, letilav0; vise_core_get_gameui_api, map
// styles, sprites and filter rows, text keys), when VISE runs. Every gang gets a colour of its own and a round badge with its
// tag, drawn here, in the middle of each of its turfs; a turf worth four or five stars has a bigger one, a turf under attack a
// red one. The game colours a circle by its own style only (a colour of ours on a style of ours was seen ignored, 2026-12-18),
// so every gang gets a circle style of the game's that no other owner has, and a badge in that same colour. Where VISE can
// (text keys, map rows), hovering a turf says its name, whose it is and what it is worth, and the pause map's filter list
// gets a row "Vice Wars" with a group for every gang and how many turfs it has. Without VISE the map stays as it was.
namespace overlay {

vise_gameui_api_v1 g_ui{};
enum class State { Waiting, On, Off } g_state = State::Waiting;
int (*g_getApi)(void*, uint32_t) = nullptr;  // vise_core_get_gameui_api; the tests have their own
#define VW_HAS(f) (g_ui.size >= offsetof(vise_gameui_api_v1, f) + sizeof(g_ui.f) && g_ui.f)

struct Look {  // one owner's
    uint32_t colour = 0;  // 0xRRGGBB
    std::string tag;
    uint32_t group = 0, style = 0, prime = 0, area = 0;  // area: the game's circle style
    std::string circle;
    int turfs = -1;  // as the legend says it
};
std::map<std::string, Look> g_looks;  // by owner id (kPlayerId: yours)
uint32_t g_row = 0, g_attackStyle = 0;
struct Named {
    std::string text;
    uint32_t key = 0;
};
std::map<size_t, Named> g_names;  // by turf

void off(const char* why) {
    g_state = State::Off;
    logf("map in our colours: off (%s)", why);
}
bool ok(vise_status_t s, const char* what) {
    if (s == VISE_OK) return true;
    logf("map in our colours: %s answered %d", what, int(s));
    return false;
}

// The game's circle styles and the colour of their circles, for the badge to match, as seen on the pause map in larp
// 0.7.0-hotfix1 (2026-12-18): only four colours, teal, blue, light blue and grey; all the others are pink (mission with a
// big black dot in the middle, so it comes last). In the order gangs get them; a second pink gang has a darker badge.
const std::pair<const char*, uint32_t> kCircles[] = {
    {"blip_style_store", 0xA9B0BA},     {"blip_style_activity", 0x6F86FF},  {"blip_style_friendly", 0x6EC6FF},
    {"blip_style_objective", 0xFF5C9A}, {"blip_style_objective_minor", 0xB8326E}, {"blip_style_mission", 0x34343E},
    {"blip_style_companion", 0x22E5D4}, {"blip_style_area", 0xFF5C9A},      {"blip_style_loot_objective", 0xFF5C9A},
    {"blip_style_safehouse", 0xA9B0BA}};
constexpr size_t kGiven = 7;  // the first seven are given to gangs; the others only as gangs.txt or you pick them
const uint32_t kMore[] = {0xFFC83D, 0xFF7A2E, 0x52E06B, 0xE0A46A};  // more gangs than circles: badges apart at least
uint32_t circleColour(const std::string& style) {
    for (const auto& c : kCircles)
        if (style == c.first) return c.second;
    return 0;
}
uint32_t yourColour() {
    const uint32_t c = circleColour(g_cfg.playerStyle);
    return c ? c : 0x22E5D4;
}
std::string initials(const std::string& name) {
    std::string out;
    bool start = true;
    for (char c : name) {
        if (start && std::isalnum(static_cast<unsigned char>(c)) && out.size() < 3) out += char(std::toupper(static_cast<unsigned char>(c)));
        start = c == ' ' || c == '-';
    }
    if (out.size() > 1 && name.rfind("The ", 0) == 0) out.erase(0, 1);  // The Bellacqua Family: BF
    return out.empty() ? "?" : out;
}

// ---- A badge: the colour, and the tag in the middle in the heaviest letters there are -----------------------------------
constexpr int kSide = 128;
std::vector<uint8_t> badge(uint32_t rgb, const std::string& text) {
    std::vector<uint8_t> out;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = kSide, bi.bmiHeader.biHeight = -kSide;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(nullptr);
    void* bits = nullptr;
    HBITMAP bmp = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (!bmp || !bits) {
        if (dc) DeleteDC(dc);
        return out;
    }
    const HGDIOBJ was = SelectObject(dc, bmp);
    const int r = int(rgb >> 16 & 0xFF), g = int(rgb >> 8 & 0xFF), b = int(rgb & 0xFF);
    HBRUSH brush = CreateSolidBrush(RGB(r, g, b));
    RECT all{0, 0, kSide, kSide};
    FillRect(dc, &all, brush);
    DeleteObject(brush);
    const bool light = 0.299 * r + 0.587 * g + 0.114 * b > 150.0;  // dark letters on a light colour, light on a dark one
    const std::wstring w = widen(text);
    HFONT font = nullptr;
    SIZE size{};
    const bool narrow = w.size() > 3;  // four letters (your tag may have them): condensed ones, still large on the map
    for (int h = 80; h >= 24; h -= 4) {  // as big as fits inside the ring
        if (font) DeleteObject(font);
        font = CreateFontW(-h, 0, 0, 0, narrow ? FW_BOLD : FW_HEAVY, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                           CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, narrow ? L"Bahnschrift Condensed" : L"Arial Black");
        SelectObject(dc, font);
        GetTextExtentPoint32W(dc, w.c_str(), int(w.size()), &size);
        if (size.cx <= (narrow ? 96 : 88)) break;
    }
    SetBkMode(dc, TRANSPARENT);
    const int x = (kSide - size.cx) / 2, y = (kSide - size.cy) / 2 + 2;
    if (!light) {  // a dark edge keeps light letters readable on any map
        SetTextColor(dc, RGB(10, 10, 14));
        for (int dx = -3; dx <= 3; dx += 3)
            for (int dy = -3; dy <= 3; dy += 3)
                if (dx || dy) TextOutW(dc, x + dx, y + dy, w.c_str(), int(w.size()));
    }
    SetTextColor(dc, light ? RGB(16, 16, 22) : RGB(255, 255, 255));
    TextOutW(dc, x, y, w.c_str(), int(w.size()));
    GdiFlush();
    out.resize(size_t(kSide) * kSide * 4);
    const uint8_t* p = static_cast<const uint8_t*>(bits);
    for (size_t i = 0; i < size_t(kSide) * kSide; ++i)  // BGRA, alpha untouched by GDI: RGBA, opaque
        out[i * 4] = p[i * 4 + 2], out[i * 4 + 1] = p[i * 4 + 1], out[i * 4 + 2] = p[i * 4], out[i * 4 + 3] = 255;
    SelectObject(dc, was);
    if (font) DeleteObject(font);
    DeleteObject(bmp);
    DeleteDC(dc);
    return out;
}
uint32_t sprite(const std::string& name, uint32_t rgb, const std::string& text) {
    if (!VW_HAS(map_sprite_add)) return 0;
    const std::vector<uint8_t> px = badge(rgb, text);
    if (px.empty()) return 0;
    vise_gameui_map_sprite_v1 s{};
    s.size = sizeof(s), s.flags = VISE_GAMEUI_MAP_SPRITE_RIM | VISE_GAMEUI_MAP_SPRITE_RIM_COLOR;
    s.name = name.c_str(), s.rgba = px.data(), s.width = s.height = kSide;
    s.shape = VISE_GAMEUI_MAP_SPRITE_SHAPE_CIRCLE, s.fit = VISE_GAMEUI_MAP_SPRITE_FIT_COVER;
    s.rim_width = 8, s.rim_color = 0xFFFFFF;
    uint32_t out = 0;
    return ok(g_ui.map_sprite_add(g_ui.ctx, &s, &out), "a badge") ? out : 0;
}
constexpr uint32_t kSafehouse = 0xFA79D23F;  // BLIP_STYLE_SAFEHOUSE, VISE's own default
uint32_t style(const std::string& name, uint32_t parent, uint32_t spriteHash, uint32_t colour, float scale, uint32_t category) {
    vise_gameui_map_style_v1 s{};
    s.size = sizeof(s), s.name = name.c_str(), s.parent_style = parent, s.sprite = spriteHash;
    if (colour) s.flags |= VISE_GAMEUI_MAP_STYLE_SPRITE_COLOR | VISE_GAMEUI_MAP_STYLE_FRAME_COLOR, s.sprite_color = s.frame_color = colour;
    if (scale != 1.f) s.flags |= VISE_GAMEUI_MAP_STYLE_SCALE, s.scale = scale;
    if (category) s.flags |= VISE_GAMEUI_MAP_STYLE_CATEGORY, s.category = category;
    uint32_t out = 0;
    vise_status_t st = g_ui.map_style_add(g_ui.ctx, &s, &out);
    if (st != VISE_OK && scale != 1.f) {  // sizes need a hook of VISE's that may not be there
        s.flags &= ~VISE_GAMEUI_MAP_STYLE_SCALE, s.scale = 0.f;
        st = g_ui.map_style_add(g_ui.ctx, &s, &out);
    }
    return ok(st, name.c_str()) ? out : 0;
}
uint32_t row(const std::string& name, const std::string& label, uint32_t parent, const std::vector<uint8_t>* picture = nullptr) {
    if (!VW_HAS(map_row_add)) return 0;
    vise_gameui_map_row_v1 r{};
    r.size = sizeof(r), r.name = name.c_str(), r.label = label.c_str(), r.parent = parent;
    if (picture && !picture->empty()) r.rgba = picture->data(), r.width = r.height = kSide;
    uint32_t out = 0;
    return ok(g_ui.map_row_add(g_ui.ctx, &r, &out), "a row of the map's list") ? out : 0;
}

// ---- Setting it up, once VISE is there ------------------------------------------------------------------------------------
int turfsOf(const std::string& owner) {
    int n = 0;
    for (const Turf& t : g_turfs) n += t.owner == owner;
    return n;
}
std::string legend(const std::string& owner) {
    const int n = turfsOf(owner);
    return ownerName(owner) + " (" + std::to_string(n) + ")";  // short: the list cuts off after some 25 letters
}
bool setup() {
    const std::vector<uint8_t> logo = badge(yourColour(), "VW");
    g_row = row("vicewars", "Vice Wars", 0, &logo);
    // Circles: yours as you picked it, a gang's as gangs.txt says when it isn't the default, the rest one each of the others.
    std::set<std::string> taken = {g_cfg.playerStyle};
    for (const Gang& g : g_gangs)
        if (g.style != "blip_style_objective") taken.insert(g.style);
    std::map<std::string, std::string> circle = {{kPlayerId, g_cfg.playerStyle}};
    size_t next = 0, more = 0;
    for (const Gang& g : g_gangs) {
        std::string s = g.style;
        if (s == "blip_style_objective")
            for (; next < kGiven; ++next)
                if (!taken.count(kCircles[next].first)) {
                    s = kCircles[next++].first;
                    taken.insert(s);
                    break;
                }
        circle[g.id] = s;
    }
    std::vector<std::string> owners = {kPlayerId};
    for (const Gang& g : g_gangs) owners.push_back(g.id);
    std::set<uint32_t> used;
    std::string said;
    for (const std::string& o : owners) {
        Look l;
        l.circle = circle[o];
        l.colour = o == kPlayerId ? yourColour() : circleColour(l.circle);
        if (!l.colour || used.count(l.colour)) l.colour = kMore[more++ % (sizeof(kMore) / sizeof(kMore[0]))];  // two of one circle
        used.insert(l.colour);
        l.tag = o == kPlayerId ? gangTag() : initials(ownerName(o));
        if (g_row) l.group = row("vicewars_" + o, legend(o), g_row), l.turfs = turfsOf(o);
        const uint32_t s = sprite("vicewars_" + o, l.colour, l.tag);
        if (!s) return off("no badges could be made"), false;
        // In its gang's row of the map's list, so the list names its turfs. With the safehouse's style named as the parent:
        // without one VISE draws a badge under its own row only, and nowhere else on the map or radar.
        l.style = style("vicewars_" + o, kSafehouse, s, 0, 1.5f, l.group);  // the size of the game's own icons at the usual zoom
        l.prime = style("vicewars_" + o + "_prime", kSafehouse, s, 0, 1.9f, l.group);
        if (!l.style) return off("no map styles could be made"), false;
        if (!l.prime) l.prime = l.style;
        l.area = joaat(l.circle.c_str());
        said += (said.empty() ? "" : ", ") + l.tag + " " + l.circle.substr(l.circle.rfind("style_") + 6);
        g_looks[o] = l;
    }
    if (const uint32_t s = sprite("vicewars_attack", 0xFF2E3A, "!")) g_attackStyle = style("vicewars_attack", kSafehouse, s, 0, 2.f, g_row);
    logf("map in our colours: %zu gangs, legend %s, hover names %s; circles: %s", g_looks.size(), g_row ? "on the map's list" : "not there",
         VW_HAS(text_key) ? "tried" : "not there", said.c_str());
    return true;
}
void look() {  // is VISE there? asked every 2 s for the first minute
    static uint64_t next = 0;
    static int tries = 0;
    if (g_state != State::Waiting || now() < next) return;
    next = now() + 2000;
    if (!g_getApi)
        if (const HMODULE m = GetModuleHandleW(L"vise_core.dll"))
            g_getApi = reinterpret_cast<int (*)(void*, uint32_t)>(reinterpret_cast<void*>(GetProcAddress(m, "vise_core_get_gameui_api")));
    vise_gameui_api_v1 ui{};
    if (!g_getApi || !g_getApi(&ui, sizeof(ui)) || !ui.available) {
        if (++tries >= 30) off(g_getApi ? "VISE has no game UI for this game" : "VISE is not running");
        return;
    }
    g_ui = ui;
    if (!VW_HAS(map_style_add) || !VW_HAS(map_sprite_add)) return off("this VISE has no map styles");
    if (!setup()) return;
    g_state = State::On;
    for (Turf& t : g_turfs)
        if (t.areaBlip) showTurf(t);  // in the new colours
}

// ---- Each turf ------------------------------------------------------------------------------------------------------------
std::string nameOf(const Turf& t) {
    std::string s = t.name + " - ";
    if (marked(t)) return s + "under attack";
    if (t.safe) return s + "your home, safe";
    s += mine(t) ? std::string("yours") : ownerName(t.owner);  // nothing that changes all the time: every text takes a key for good
    if (t.stars) s += " - " + std::to_string(t.stars) + (t.stars == 1 ? " star" : " stars");
    return s;
}
bool g_noText = false;  // VISE said no to a text key: it has none in this game build
// Where VISE has no text keys (larp 0.7.0-hotfix1): one of the game's labels for each owner, that says whose turf it is.
// The labels are those the talk list lends (labels.h): they say our words only from the moment you open the map (M, Esc or
// P) until a moment after it closes. While the map is open nothing of the game's shows them anywhere else, and the
// game's scripts (ours too) don't run, so they are given back 40 frames after it runs again.
std::map<std::string, int> g_labelOf;  // owner: which of labels::kWordLabels
int labelOf(const std::string& owner) {  // -1: none left
    const auto f = g_labelOf.find(owner);
    if (f != g_labelOf.end()) return f->second;
    const int i = int(g_labelOf.size());
    if (i >= labels::kWords) return -1;
    return g_labelOf[owner] = i;
}
std::string ownerText(const std::string& owner) {
    const int n = turfsOf(owner);
    if (owner == kPlayerId) return g_cfg.playerGang + " - yours, " + std::to_string(n) + (n == 1 ? " turf" : " turfs");
    return ownerName(owner) + " - " + std::to_string(n) + (n == 1 ? " turf" : " turfs");
}
int g_lentFrames = 0;
bool lentNames() { return g_state == State::On && (!VW_HAS(text_key) || g_noText) && labels::g_state == labels::State::Ready; }
void name(size_t i, int blip, int area);
void frameTick() {  // every frame
    if (!lentNames()) return;
    static bool named = false;  // the badges made before the labels were found get theirs now
    if (!named) {
        named = true;
        for (size_t i = 0; i < g_turfs.size(); ++i)
            if (g_turfs[i].dotBlip) name(i, g_turfs[i].dotBlip, g_turfs[i].areaBlip);
    }
    static bool was = false;
    const bool key = (GetAsyncKeyState('M') | GetAsyncKeyState(VK_ESCAPE) | GetAsyncKeyState('P')) & 0x8000;
    if (key && !was && !shop::g_list.open) {
        for (const auto& [owner, i] : g_labelOf) labels::word(i, ownerText(owner));
        g_lentFrames = 40;
        static bool told = false;
        if (!told) told = true, logf("map in our colours: names on the badges, lent while the map is open (%zu owners)", g_labelOf.size());
    } else if (g_lentFrames > 0 && !key && --g_lentFrames == 0 && !shop::g_list.open) {
        labels::wordsBack();
    }
    was = key;
}
void name(size_t i, int blip, int area) {  // the words for hovering it, in a text key of VISE's
    if (lentNames()) {
        const int l = labelOf(g_turfs[i].owner);
        if (l < 0) return;
        for (int b : {blip, area})
            if (b) vh::invoke<void>(id::BLIP_SET_TEXT, b, joaat(labels::kWordLabels[l]));
        return;
    }
    if (!VW_HAS(text_key) || g_noText) return;
    const Turf& t = g_turfs[i];
    Named& n = g_names[i];
    const std::string text = nameOf(t);
    if (text != n.text || !n.key) {
        uint32_t key = 0;
        if (const vise_status_t st = g_ui.text_key(g_ui.ctx, text.c_str(), &key); st != VISE_OK || !key) {
            if (st != VISE_OK) g_noText = true, logf("map in our colours: no hover names (VISE answered %d)", int(st));
            return;
        }
        if (n.key && VW_HAS(text_key_release)) g_ui.text_key_release(g_ui.ctx, n.key);
        n.text = text, n.key = key;
    }
    for (int b : {blip, area})
        if (b) vh::invoke<void>(id::BLIP_SET_TEXT, b, n.key);
}
uint32_t colourOf(const std::string& owner) {  // 0xRRGGBB as on the map, 0: the map isn't ours
    const auto f = g_looks.find(owner);
    return g_state == State::On && f != g_looks.end() ? f->second.colour : 0;
}
// The circle's style: the one picked for the owner (a style of the game's), 0: as before.
uint32_t areaStyle(const Turf& t) {
    if (g_state != State::On || marked(t)) return 0;
    const auto f = g_looks.find(t.owner);
    return f == g_looks.end() ? 0 : f->second.area;
}
// The badge in the middle of a turf, whose circle is on the map now.
void badgeFor(Turf& t) {
    removeBlip(t.dotBlip);
    if (g_state != State::On) return;
    const auto f = g_looks.find(t.owner);
    if (f == g_looks.end()) return;
    const uint32_t s = marked(t) && g_attackStyle ? g_attackStyle : t.stars >= 4 ? f->second.prime : f->second.style;
    const int b = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, s, t.center);
    if (!blipOk(b)) return;
    t.dotBlip = track(b);
    name(size_t(&t - g_turfs.data()), t.dotBlip, t.areaBlip);
}
void legendTick() {  // the counts in the map's list, when they change
    static uint64_t next = 0;
    if (g_state != State::On || !g_row || now() < next) return;
    next = now() + 5000;
    for (auto& [owner, l] : g_looks) {
        if (!l.group || l.turfs == turfsOf(owner)) continue;
        if (row("vicewars_" + owner, legend(owner), g_row) && VW_HAS(map_row_remove)) g_ui.map_row_remove(g_ui.ctx, l.group);  // one hold
        l.turfs = turfsOf(owner);
    }
}
void tick() {
    look();
    legendTick();
}

}  // namespace overlay
