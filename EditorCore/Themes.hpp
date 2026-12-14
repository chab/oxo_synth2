#pragma once

// Panel themes for C++ editors (the Windows one): the C++ mirror of
// Shared/SynthTheme.swift, so a theme means the same on mac, iPad and
// Windows. Kept in lockstep by EngineCoreTests/ThemesTests.cpp, which parses
// the Swift file: same 13 keys in the same order, same factory themes.
//  - A palette = the 13 ThemeColor keys; everything else on the panel is
//    derived from them or fixed.
//  - Theme data = a flat JSON object {"panel": "#B7B79B", ...}
//    (ThemePalette.hexMap), read leniently: unknown keys ignored, a missing
//    or invalid key = the Synth2 default.
//  - The session text (SynthHost.themeText) = that map, compact, keys
//    sorted (ThemePalette.stateText).
//  - Store = ThemeStore: <data folder>/themes.json, {"current": map,
//    "saved": [{"name": ..., "colors": map}]}; current = the palette a NEW
//    instance starts with (the last one picked / edited in any instance).
//  - Theme FILES (Windows): one flat map per *.json in a folder, name = file
//    stem; extra themes read next to the store, never written by it.

#include "Json.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace oxo::themes {

// ThemeColor's cases, in order.
enum Slot { kPanel, kHeader, kHeaderText, kLabel, kKnobBody, kKnobGradient, kKnobDial, kButton, kLed, kRadio,
            kDisplayText, kDisplayTop, kDisplayBottom, kSlotCount };
inline constexpr std::array<const char *, kSlotCount> kKeys = {
    "panel", "header", "headerText", "label", "knobBody", "knobGradient", "knobDial",
    "button", "led", "radio", "displayText", "displayTop", "displayBottom"};
// ThemeColor.title (the theme editor's row names).
inline constexpr std::array<const char *, kSlotCount> kTitles = {
    "Panel", "Section header", "Header text", "Labels", "Knob body", "Knob gradient", "Knob dial",
    "Buttons", "Button LED", "Radio LED", "Display text", "Display top", "Display bottom"};

using Palette = std::array<uint32_t, kSlotCount>; // 0xRRGGBB per slot

struct Named {
    std::string name;
    Palette palette;
};

// ThemePalette.factory, in order ("Synth2" = the default).
inline const std::vector<Named> &Factory() {
    static const std::vector<Named> factory = {
        {"Synth2", {0xB7B79B, 0x3B3B38, 0xE6E0B8, 0x1A1A0F, 0x171717, 0x212121, 0xFFFFFF, 0x363630, 0x5CF266, 0xFF331A, 0x73F2FF, 0x123D40, 0x05171A}},
        {"Synth1", {0xC7C786, 0x3B3B38, 0xE6E0B8, 0x1A1A0F, 0x171717, 0x212121, 0xFF2D2D, 0x363630, 0x5CF266, 0xFF331A, 0x73F2FF, 0x123D40, 0x05171A}},
        {"Blue", {0x8AA7B8, 0x1A1D26, 0x9DA198, 0x181A19, 0x171717, 0x212121, 0xFFFFFF, 0x363630, 0x5CF266, 0xA4DE87, 0x73F2FF, 0x24272F, 0x1C1F26}},
        {"Gray Dark", {0x3F434D, 0x5F5F60, 0xD1D5D7, 0xE4E7EC, 0x100F0F, 0x151516, 0xB5B6B9, 0x363630, 0x8ED9B5, 0xF3F9F1, 0xC2D3E1, 0x161A1A, 0x0D100C}},
        {"Gray Light", {0xCECEC0, 0x3B3B38, 0xE6E0B8, 0x1A1A0F, 0x171717, 0x212121, 0xFFFFFF, 0x363630, 0x5CF266, 0xFF331A, 0x73F2FF, 0x123D40, 0x05171A}},
        {"Red", {0xA71818, 0x474747, 0xFFFFFF, 0xFFFFFF, 0x171717, 0x212121, 0xFFFFFF, 0x363630, 0x5CF266, 0xA4DE87, 0x73F2FF, 0x24272F, 0x1C1F26}},
        {"Warm", {0x313336, 0xB78F0F, 0x000000, 0xE4E7EC, 0x1B1B1B, 0x181818, 0xB5B6B9, 0x363630, 0x8ED9B5, 0xF3F9F1, 0xC2D3E1, 0x161A1A, 0x0D100C}},
        {"JP-8000", {0x304354, 0x24262C, 0xC6772D, 0xE4E7EC, 0x1B1B1B, 0x181818, 0xB5B6B9, 0x363630, 0xFAFFF2, 0xF5FBF3, 0xC2D3E1, 0x161A1A, 0x0D100C}},
        {"JP-8000 Dark", {0x191D25, 0x24262C, 0xC6772D, 0xB6B6B6, 0x050505, 0x050505, 0x919191, 0x363630, 0xFAFFF2, 0xF5FBF3, 0xD1D6D0, 0x161A1A, 0x0D100C}},
        {"Artvera - Blues", {0x0D415F, 0xA0A0A0, 0x112E40, 0xB7D8EC, 0x112E40, 0x112E40, 0xFEA307, 0x0B3046, 0x5CF266, 0xFEA307, 0xFEA307, 0x092637, 0x114564}},
        {"Artvera - FL1", {0x3A4145, 0x242D32, 0x727D83, 0x939EA4, 0x1B1F21, 0x1B1F21, 0xFEA307, 0x232B30, 0x5CF266, 0xFEA307, 0xFEA307, 0x2E393F, 0x1E2528}},
        {"Artvera - Pastel", {0x6C8D93, 0x354548, 0x85A0A5, 0xDCE6E7, 0x242F31, 0x242F31, 0xFF9E3E, 0x293638, 0xFF9E3E, 0xF23741, 0xFF9E3E, 0x354548, 0x242F31}},
    };
    return factory;
}
inline const Palette &Synth2() { return Factory().front().palette; }

// Hardware palette derivation (ThemePalette.hardware in
// Shared/SynthTheme.swift): the 13 slots as the 3D rack hardware skin wears
// them. Kept in lockstep with the Swift function by ThemesTests.cpp.
inline uint32_t MixRgb(uint32_t a, uint32_t b, double t) {
    const double k = std::clamp(t, 0.0, 1.0);
    uint32_t out = 0;
    for (int shift : {16, 8, 0}) {
        const double back = double(a >> shift & 255);
        const double front = double(b >> shift & 255);
        out |= uint32_t(std::lround(back * (1 - k) + front * k)) << shift;
    }
    return out;
}
inline double Luma(uint32_t c) {
    return (0.299 * double(c >> 16 & 255) + 0.587 * double(c >> 8 & 255) + 0.114 * double(c & 255)) / 255.0;
}
// RGB(h: s: v:) from HSV (h 0..1, s 0..1, v 0..1), rounded as RGB.hex does.
inline uint32_t FromHsv(double h, double s, double v) {
    h = h - std::floor(h);
    const int i = int(h * 6) % 6;
    const double f = h * 6 - std::floor(h * 6);
    const double p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
    double r = v, g = p, b = p;
    switch (i) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    auto c = [](double x) { return uint32_t(std::lround(std::clamp(x, 0.0, 1.0) * 255.0)); };
    return c(r) << 16 | c(g) << 8 | c(b);
}
inline void Hsv(uint32_t c, double &h, double &s, double &v) {
    const double r = double(c >> 16 & 255) / 255.0, g = double(c >> 8 & 255) / 255.0, b = double(c & 255) / 255.0;
    const double mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
    h = 0;
    if (d > 0) {
        if (mx == r) h = (g - b) / d;
        else if (mx == g) h = (b - r) / d + 2;
        else h = (r - g) / d + 4;
        h /= 6;
        if (h < 0) h += 1;
    }
    s = mx > 0 ? d / mx : 0;
    v = mx;
}
inline Palette HwPalette(const Palette &p) {
    double h = 0, s = 0, v = 0;
    Hsv(p[kPanel], h, s, v);
    const uint32_t metal = FromHsv(h, std::min(s * 0.45, 0.32), 0.24);
    const uint32_t label = p[kLabel], headerText = p[kHeaderText];
    const uint32_t silk = Luma(label) >= 0.45 ? label : Luma(headerText) >= 0.45 ? headerText : 0xE4E0D3;
    // The 3D header strip is darkened, so dark 2D header text falls back to silk.
    const uint32_t headerInk = Luma(headerText) >= 0.4 ? headerText : silk;
    return {metal, p[kHeader], headerInk, silk,
            MixRgb(p[kKnobBody], 0x101114, 0.35), MixRgb(p[kKnobGradient], 0x666A72, 0.35),
            p[kKnobDial], MixRgb(p[kButton], 0x181A1F, 0.45), p[kLed], p[kRadio],
            p[kDisplayText], p[kDisplayTop], p[kDisplayBottom]};
}

// The derived 3D surface colours (Shared/SynthControls.swift Theme's hw*
// properties): palette colour mixed toward (r8,g8,b8) by t, as an RGB int.
inline uint32_t Mix8(uint32_t base, uint32_t target, double t) { return MixRgb(base, target, t); }
inline uint32_t ScaleRgb(uint32_t c, double k) {
    auto s = [k](uint32_t v, int shift) {
        return uint32_t(std::lround(std::clamp(double(v >> shift & 255) * k, 0.0, 255.0))) << shift;
    };
    return s(c, 16) | s(c, 8) | s(c, 0);
}
// The 3D palette's derived colours, keyed by the same 13 slots: extra
// surface slots the editor paints (backdrop, plate, rails, screws, knobs,
// bezel, section boxes, wave keys, badges). Mirrors Theme's hw* properties.
struct HwColors {
    uint32_t backdropTop, backdropMid, backdropBottom, plateTop, plateMid, plateBottom;
    uint32_t railTop, railBottom, railLow, railLowHi, screwHi, screw, screwLo;
    uint32_t collarHi, collar, collarLo, collarMid, knobBodyHi, knobBody, knobBodyLo;
    uint32_t bezelTop, bezelMid, bezelBottom, sectionTop, sectionBottom;
    uint32_t headerTop, headerBottom, keyOnTop, keyOnBottom, keyOffTop, keyOffBottom;
    uint32_t keyOnInk, keyOnStroke, keyOffInk, keyFace;
    uint32_t badgeOn, badgeOff, badgeOnInk, badgeOffInk;
    uint32_t waveFace, waveInk, waveOnFace, waveOnInk;
    uint32_t woodLo, woodMid;
};
inline HwColors HwSurface(const Palette &p) {
    const Palette h = HwPalette(p);
    auto m = [&](int slot, uint32_t target, double t) { return Mix8(h[slot], target, t); };
    auto ms = [&](int slot, double scale, uint32_t target, double t) {
        return Mix8(ScaleRgb(h[slot], scale), target, t);
    };
    HwColors c{};
    c.backdropTop = m(kPanel, 0x484C52, 0.35);
    c.backdropMid = m(kPanel, 0x282B2F, 0.45);
    c.backdropBottom = ms(kPanel, 0.62, 0x121417, 0.5);
    c.plateTop = m(kPanel, 0x3A3E44, 0.6);
    c.plateMid = m(kPanel, 0x26292E, 0.6);
    c.plateBottom = ms(kPanel, 0.55, 0x121316, 0.5);
    c.railTop = m(kPanel, 0x686C72, 0.6);
    c.railBottom = m(kPanel, 0x26292E, 0.6);
    c.railLow = m(kPanel, 0x1A1C1F, 0.6);
    c.railLowHi = m(kPanel, 0x484B51, 0.6);
    c.screwHi = m(kPanel, 0xCDD1D5, 0.82);
    c.screw = m(kPanel, 0x686C72, 0.7);
    c.screwLo = ms(kPanel, 0.75, 0x24272C, 0.6);
    c.collarHi = m(kKnobGradient, 0xA6AAB0, 0.55);
    c.collar = m(kKnobGradient, 0x585C62, 0.55);
    c.collarLo = m(kKnobBody, 0x181A1E, 0.5);
    c.collarMid = m(kKnobGradient, 0x70747A, 0.5);
    c.knobBodyHi = m(kKnobGradient, 0x62666E, 0.45);
    c.knobBody = m(kKnobBody, 0x282A2E, 0.35);
    c.knobBodyLo = m(kKnobBody, 0x0C0D0F, 0.5);
    c.bezelTop = m(kKnobGradient, 0x54585E, 0.55);
    c.bezelMid = ms(kPanel, 0.72, 0x1A1C20, 0.5);
    c.bezelBottom = m(kKnobGradient, 0x383C41, 0.55);
    c.sectionTop = m(kPanel, 0x2C3035, 0.55);
    c.sectionBottom = ms(kPanel, 0.78, 0x16181C, 0.5);
    c.headerTop = ms(kHeader, 0.75, 0x181A1E, 0.5);
    c.headerBottom = ms(kHeader, 0.5, 0x0B0C0F, 0.55);
    c.keyOnTop = ms(kDisplayText, 0.48, 0x301E0C, 0.35);
    c.keyOnBottom = ms(kDisplayText, 0.25, 0x160E06, 0.35);
    c.keyOffTop = m(kPanel, 0x42464C, 0.55);
    c.keyOffBottom = ms(kPanel, 0.72, 0x14161A, 0.5);
    c.keyOnInk = m(kDisplayText, 0xFFE4AA, 0.45);
    c.keyOnStroke = m(kDisplayText, 0xFFBE60, 0.45);
    c.keyOffInk = m(kLabel, 0xAAAAAA, 0.35);
    c.keyFace = m(kPanel, 0x2E3136, 0.55);
    c.badgeOn = m(kKnobBody, 0x1A1D20, 0.5);
    c.badgeOff = m(kPanel, 0x42464C, 0.55);
    c.badgeOnInk = h[kDisplayText];
    c.badgeOffInk = h[kLabel];
    c.waveFace = c.keyFace;
    c.waveInk = m(kLabel, 0xCDC8B9, 0.4);
    c.waveOnFace = ms(kDisplayText, 0.42, 0x2C2113, 0.3);
    c.waveOnInk = m(kDisplayText, 0xFFB347, 0.4);
    c.woodLo = Mix8(0x482814, h[kPanel], 0.16);
    c.woodMid = Mix8(0x985D2D, h[kPanel], 0.16);
    return c;
}
inline bool ParseHex(std::string_view text, uint32_t &rgb) {
    while (!text.empty() && (text.front() == '#' || text.front() == ' ')) text.remove_prefix(1);
    while (!text.empty() && (text.back() == '#' || text.back() == ' ')) text.remove_suffix(1);
    if (text.size() != 6) return false;
    uint32_t v = 0;
    for (const char c : text) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
        v = v << 4 | uint32_t(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
    }
    rgb = v;
    return true;
}
inline std::string Hex(uint32_t rgb) {
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string s = "#";
    for (int shift = 20; shift >= 0; shift -= 4) s += digits[rgb >> shift & 15];
    return s;
}

// ThemePalette(hexMap:): Synth2 defaults, then every known key with a valid
// colour; anything else is ignored.
inline Palette FromHexMap(const json::Value &map) {
    Palette p = Synth2();
    for (const auto &[name, value] : map.object) {
        const std::string &key = name; // a lambda cannot capture a structured binding before clang 16
        const auto slot = std::find_if(kKeys.begin(), kKeys.end(), [&](const char *k) { return key == k; });
        uint32_t rgb = 0;
        if (slot != kKeys.end() && value.IsString() && ParseHex(value.string, rgb)) p[size_t(slot - kKeys.begin())] = rgb;
    }
    return p;
}

// ThemePalette.hexMap as JSON: compact, keys sorted (= stateText).
inline std::string HexMapJson(const Palette &p) {
    std::map<std::string, std::string> sorted;
    for (size_t i = 0; i < kSlotCount; ++i) sorted[kKeys[i]] = Hex(p[i]);
    std::string j = "{";
    for (const auto &[key, hex] : sorted) j += (j.size() > 1 ? "," : "") + json::Quote(key) + ":" + json::Quote(hex);
    return j + "}";
}
inline std::string StateText(const Palette &p) { return HexMapJson(p); }

// ThemePalette(stateText:): nullopt = empty / not a JSON object (the
// session then keeps the editor's palette).
inline std::optional<Palette> FromStateText(std::string_view text) {
    json::Value v;
    if (!json::Parse(text, v) || !v.IsObject()) return std::nullopt;
    return FromHexMap(v);
}

// Without the themes identical to the factory theme of the same name
// (ThemeStore.userThemes: a saved copy of a factory theme is not a user's).
inline std::vector<Named> WithoutFactoryCopies(std::vector<Named> themes) {
    themes.erase(std::remove_if(themes.begin(), themes.end(),
                                [](const Named &t) {
                                    return std::any_of(Factory().begin(), Factory().end(), [&](const Named &f) {
                                        return f.name == t.name && f.palette == t.palette;
                                    });
                                }),
                 themes.end());
    return themes;
}

// Every *.json theme file of `dir` (one flat hex map each, read leniently;
// name = the file stem), sorted by name, case-insensitive. Not JSON objects,
// oversized or unreadable files are skipped; no folder = none.
inline std::vector<Named> LoadFolder(const std::filesystem::path &dir) {
    constexpr std::uintmax_t kMaxFileSize = 64 * 1024;
    constexpr size_t kMaxFiles = 1000;
    std::vector<Named> out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, std::filesystem::directory_options::skip_permission_denied, ec), end;
         !ec && it != end && out.size() < kMaxFiles; it.increment(ec)) {
        std::error_code item;
        const auto &path = it->path();
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        const auto stem = path.stem().u8string(); // UTF-8 on Windows too (string() = the code page)
        const std::string name(stem.begin(), stem.end());
        if (ext != ".json" || name.empty() || name.front() == '.' || !it->is_regular_file(item) ||
            it->file_size(item) > kMaxFileSize || item)
            continue;
        std::ifstream f(path, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        json::Value v;
        if (f && json::Parse(ss.str(), v) && v.IsObject()) out.push_back({name, FromHexMap(v)});
    }
    std::sort(out.begin(), out.end(), [](const Named &a, const Named &b) {
        return std::lexicographical_compare(a.name.begin(), a.name.end(), b.name.begin(), b.name.end(),
                                            [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); });
    });
    return out;
}

// ThemeStore. Not thread-safe: one per process, used from the UI thread.
class Store {
public:
    explicit Store(std::filesystem::path file) : file_(std::move(file)) {}

    const Palette &Current() const { return current_; }
    const std::vector<Named> &Saved() const { return saved_; }
    const std::filesystem::path &File() const { return file_; }

    // Saved themes not identical to a factory theme of the same name.
    std::vector<Named> UserThemes() const { return WithoutFactoryCopies(saved_); }

    // Re-reads the file (another process may have written it). A missing or
    // unreadable file keeps what is in memory, like ThemeStore.load().
    bool Load() {
        std::ifstream f(file_, std::ios::binary);
        if (!f) return false;
        std::stringstream ss;
        ss << f.rdbuf();
        json::Value v;
        if (!json::Parse(ss.str(), v) || !v.IsObject()) return false;
        const json::Value *current = v.Find("current"), *saved = v.Find("saved");
        if (!current || !current->IsObject() || !saved || saved->type != json::Value::Type::Array) return false;
        std::vector<Named> list;
        for (const auto &item : saved->array) {
            const json::Value *name = item.Find("name"), *colors = item.Find("colors");
            if (!item.IsObject() || !name || !name->IsString() || !colors || !colors->IsObject()) return false;
            list.push_back({name->string, FromHexMap(*colors)});
        }
        current_ = FromHexMap(*current);
        saved_ = std::move(list);
        return true;
    }

    // ThemeStore.remember: the default for the next instances. true = it
    // changed (the caller then writes, once the edit settles).
    bool Remember(const Palette &p) {
        if (current_ == p) return false;
        current_ = p;
        return true;
    }

    // ThemeStore.save: trimmed name, same name = replaced, sorted by name
    // (case-insensitive). Writes the file.
    bool Save(const Palette &p, std::string name) {
        const auto first = name.find_first_not_of(" \t"), last = name.find_last_not_of(" \t");
        if (first == std::string::npos) return false;
        name = name.substr(first, last - first + 1);
        Delete(name, false);
        saved_.push_back({name, p});
        std::stable_sort(saved_.begin(), saved_.end(), [](const Named &a, const Named &b) {
            return std::lexicographical_compare(a.name.begin(), a.name.end(), b.name.begin(), b.name.end(),
                                                [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); });
        });
        return Write();
    }
    bool Delete(const std::string &name, bool write = true) {
        saved_.erase(std::remove_if(saved_.begin(), saved_.end(), [&](const Named &s) { return s.name == name; }),
                     saved_.end());
        return !write || Write();
    }

    // The whole file, atomically (temp file + rename).
    bool Write() const {
        std::string j = "{\"current\":" + HexMapJson(current_) + ",\"saved\":[";
        for (size_t i = 0; i < saved_.size(); ++i)
            j += (i ? "," : "") + std::string("{\"name\":") + json::Quote(saved_[i].name) +
                 ",\"colors\":" + HexMapJson(saved_[i].palette) + "}";
        j += "]}";
        std::error_code ec;
        std::filesystem::create_directories(file_.parent_path(), ec);
        const std::filesystem::path tmp = file_.string() + ".tmp";
        {
            std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
            if (!(f << j) || !f.flush()) return false;
        }
        std::filesystem::rename(tmp, file_, ec);
        if (!ec) return true;
        std::filesystem::remove(tmp, ec);
        return false;
    }

private:
    std::filesystem::path file_;
    Palette current_ = Synth2();
    std::vector<Named> saved_;
};

} // namespace oxo::themes
