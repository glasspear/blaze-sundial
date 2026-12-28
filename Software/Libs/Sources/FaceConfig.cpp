#include "FaceConfig.hpp"

#include <cstdlib>
#include <cstring>

#include "SDK/Interfaces/IFileSystem.hpp"

namespace FaceConfig
{
namespace
{

bool eqIgnoreCase(const char* a, const char* b)
{
    if (!a || !b) {
        return false;
    }
    while (*a && *b) {
        char ca = *a++;
        char cb = *b++;
        if (ca >= 'A' && ca <= 'Z') {
            ca = static_cast<char>(ca - 'A' + 'a');
        }
        if (cb >= 'A' && cb <= 'Z') {
            cb = static_cast<char>(cb - 'A' + 'a');
        }
        if (ca != cb) {
            return false;
        }
    }
    return *a == '\0' && *b == '\0';
}

struct JsonCursor
{
    const char* p;
    const char* end;

    void skipWs()
    {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
            ++p;
        }
    }

    bool consume(char ch)
    {
        skipWs();
        if (p < end && *p == ch) {
            ++p;
            return true;
        }
        return false;
    }

    bool readString(char* buf, size_t cap)
    {
        skipWs();
        if (p >= end || *p != '"') {
            return false;
        }
        ++p;
        size_t len = 0;
        while (p < end && *p != '"') {
            char c = *p++;
            if (c == '\\' && p < end) {
                c = *p++;
            }
            if (static_cast<unsigned char>(c) >= 0x20 && static_cast<unsigned char>(c) <= 0x7E) {
                if (len + 1 < cap) {
                    buf[len++] = c;
                }
            }
        }
        if (p < end && *p == '"') {
            ++p;
        }
        if (cap > 0) {
            buf[len] = '\0';
        }
        return true;
    }

    bool readBool(bool& out)
    {
        skipWs();
        if (static_cast<size_t>(end - p) >= 4 && std::memcmp(p, "true", 4) == 0) {
            p += 4;
            out = true;
            return true;
        }
        if (static_cast<size_t>(end - p) >= 5 && std::memcmp(p, "false", 5) == 0) {
            p += 5;
            out = false;
            return true;
        }
        return false;
    }

    bool readInt(int32_t& out)
    {
        skipWs();
        const char* start = p;
        char        tmp[24];
        size_t      n = 0;
        while (p < end && n + 1 < sizeof(tmp)) {
            const char c = *p;
            if ((c >= '0' && c <= '9') || (n == 0 && (c == '-' || c == '+'))) {
                tmp[n++] = c;
                ++p;
            } else {
                break;
            }
        }
        if (n == 0) {
            p = start;
            return false;
        }
        tmp[n]      = '\0';
        char* endp  = nullptr;
        long  value = std::strtol(tmp, &endp, 10);
        if (endp == tmp) {
            p = start;
            return false;
        }
        out = static_cast<int32_t>(value);
        return true;
    }

    void skipValue()
    {
        skipWs();
        if (p >= end) {
            return;
        }
        if (*p == '"') {
            char scratch[8];
            readString(scratch, sizeof(scratch));
            return;
        }
        if (*p == '{' || *p == '[') {
            const char openCh  = *p++;
            const char closeCh = (openCh == '{') ? '}' : ']';
            int        depth   = 1;
            while (p < end && depth > 0) {
                const char c = *p++;
                if (c == '"') {
                    while (p < end && *p != '"') {
                        if (*p == '\\' && (p + 1) < end) {
                            ++p;
                        }
                        ++p;
                    }
                    if (p < end) {
                        ++p;
                    }
                } else if (c == openCh) {
                    ++depth;
                } else if (c == closeCh) {
                    --depth;
                }
            }
            return;
        }
        while (p < end && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\n' &&
               *p != '\r' && *p != '\t') {
            ++p;
        }
    }
};

uint8_t clampHour(int32_t v)
{
    if (v < 0) {
        return 0;
    }
    if (v > 23) {
        return 23;
    }
    return static_cast<uint8_t>(v);
}

void parseSlotsObject(JsonCursor& cur, Config& cfg)
{
    if (!cur.consume('{')) {
        cur.skipValue();
        return;
    }
    char key[24];
    char val[32];
    while (cur.p < cur.end) {
        cur.skipWs();
        if (cur.consume('}')) {
            break;
        }
        if (!cur.readString(key, sizeof(key))) {
            break;
        }
        if (!cur.consume(':')) {
            break;
        }
        if (cur.readString(val, sizeof(val))) {
            if (eqIgnoreCase(key, "top")) {
                cfg.slotTop = slotFromString(val, cfg.slotTop);
            } else if (eqIgnoreCase(key, "left")) {
                cfg.slotLeft = slotFromString(val, cfg.slotLeft);
            } else if (eqIgnoreCase(key, "right")) {
                cfg.slotRight = slotFromString(val, cfg.slotRight);
            } else if (eqIgnoreCase(key, "bottom")) {
                cfg.slotBottom = slotFromString(val, cfg.slotBottom);
            } else if (eqIgnoreCase(key, "sub")) {
                cfg.slotSub = slotFromString(val, cfg.slotSub);
            }
        } else {
            cur.skipValue();
        }
        cur.consume(',');
    }
}

} // namespace

Style styleFromString(const char* s, Style fallback)
{
    if (eqIgnoreCase(s, "sundial")) {
        return Style::Sundial;
    }
    if (eqIgnoreCase(s, "peak")) {
        return Style::Peak;
    }
    if (eqIgnoreCase(s, "minimal")) {
        return Style::Minimal;
    }
    if (eqIgnoreCase(s, "trail")) {
        return Style::Trail;
    }
    if (eqIgnoreCase(s, "analog")) {
        return Style::Analog;
    }
    return fallback;
}

Accent accentFromString(const char* s, Accent fallback)
{
    if (eqIgnoreCase(s, "amber")) {
        return Accent::Amber;
    }
    if (eqIgnoreCase(s, "teal")) {
        return Accent::Teal;
    }
    if (eqIgnoreCase(s, "cyan")) {
        return Accent::Cyan;
    }
    if (eqIgnoreCase(s, "green")) {
        return Accent::Green;
    }
    if (eqIgnoreCase(s, "red")) {
        return Accent::Red;
    }
    if (eqIgnoreCase(s, "white")) {
        return Accent::White;
    }
    return fallback;
}

SlotMetric slotFromString(const char* s, SlotMetric fallback)
{
    if (eqIgnoreCase(s, "none")) {
        return SlotMetric::None;
    }
    if (eqIgnoreCase(s, "date")) {
        return SlotMetric::Date;
    }
    if (eqIgnoreCase(s, "steps")) {
        return SlotMetric::Steps;
    }
    if (eqIgnoreCase(s, "active_min") || eqIgnoreCase(s, "activeMin") ||
        eqIgnoreCase(s, "active")) {
        return SlotMetric::ActiveMin;
    }
    if (eqIgnoreCase(s, "hr") || eqIgnoreCase(s, "heart_rate")) {
        return SlotMetric::Hr;
    }
    if (eqIgnoreCase(s, "battery") || eqIgnoreCase(s, "batt")) {
        return SlotMetric::Battery;
    }
    if (eqIgnoreCase(s, "day_progress") || eqIgnoreCase(s, "dayProgress") ||
        eqIgnoreCase(s, "sun")) {
        return SlotMetric::DayProgress;
    }
    return fallback;
}

bool parseJson(const char* data, size_t len, Config& out)
{
    if (!data || len == 0) {
        return false;
    }

    JsonCursor cur { data, data + len };
    if (!cur.consume('{')) {
        return false;
    }

    Config cfg = out;
    char   key[32];
    char   strVal[32];

    while (cur.p < cur.end) {
        cur.skipWs();
        if (cur.consume('}')) {
            out = cfg;
            return true;
        }
        if (!cur.readString(key, sizeof(key))) {
            return false;
        }
        if (!cur.consume(':')) {
            return false;
        }

        if (eqIgnoreCase(key, "style")) {
            if (cur.readString(strVal, sizeof(strVal))) {
                cfg.style = styleFromString(strVal, cfg.style);
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "accent")) {
            if (cur.readString(strVal, sizeof(strVal))) {
                cfg.accent = accentFromString(strVal, cfg.accent);
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "light_theme") || eqIgnoreCase(key, "lightTheme")) {
            bool b = cfg.lightTheme;
            if (cur.readBool(b)) {
                cfg.lightTheme = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "solar_palette") || eqIgnoreCase(key, "solarPalette")) {
            bool b = cfg.solarPalette;
            if (cur.readBool(b)) {
                cfg.solarPalette = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "auto_theme") || eqIgnoreCase(key, "autoTheme")) {
            bool b = cfg.autoTheme;
            if (cur.readBool(b)) {
                cfg.autoTheme = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "peak_icons") || eqIgnoreCase(key, "peakIcons")) {
            bool b = cfg.peakIcons;
            if (cur.readBool(b)) {
                cfg.peakIcons = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "show_step_arc") || eqIgnoreCase(key, "showStepArc")) {
            bool b = cfg.showStepArc;
            if (cur.readBool(b)) {
                cfg.showStepArc = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "show_activity_arc") ||
                   eqIgnoreCase(key, "showActivityArc")) {
            bool b = cfg.showActivityArc;
            if (cur.readBool(b)) {
                cfg.showActivityArc = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "hr_enabled") || eqIgnoreCase(key, "hrEnabled")) {
            bool b = cfg.hrEnabled;
            if (cur.readBool(b)) {
                cfg.hrEnabled = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "cuckoo_chime") || eqIgnoreCase(key, "cuckooChime")) {
            bool b = cfg.cuckooChime;
            if (cur.readBool(b)) {
                cfg.cuckooChime = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "cuckoo_vibrate") || eqIgnoreCase(key, "cuckooVibrate")) {
            bool b = cfg.cuckooVibrate;
            if (cur.readBool(b)) {
                cfg.cuckooVibrate = b;
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "cuckoo_start_hour") ||
                   eqIgnoreCase(key, "cuckooStartHour")) {
            int32_t v = cfg.cuckooStartHour;
            if (cur.readInt(v)) {
                cfg.cuckooStartHour = clampHour(v);
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "cuckoo_end_hour") || eqIgnoreCase(key, "cuckooEndHour")) {
            int32_t v = cfg.cuckooEndHour;
            if (cur.readInt(v)) {
                cfg.cuckooEndHour = clampHour(v);
            } else {
                cur.skipValue();
            }
        } else if (eqIgnoreCase(key, "slots")) {
            parseSlotsObject(cur, cfg);
        } else {
            cur.skipValue();
        }

        cur.consume(',');
    }

    out = cfg;
    return true;
}

bool loadFromFileSystem(SDK::Interface::IFileSystem& fs, Config& out)
{
    auto file = fs.file(kFaceJsonPath);
    if (!file || !file->open("r")) {
        return false;
    }

    char   buf[kMaxJsonBytes];
    size_t readBytes = 0;
    const size_t n   = file->read(buf, sizeof(buf) - 1, readBytes);
    file->close();
    (void)n;

    if (readBytes == 0) {
        return false;
    }
    buf[readBytes] = '\0';
    return parseJson(buf, readBytes, out);
}

bool shouldTriggerCuckoo(uint8_t hour, uint8_t minute, int8_t lastChimedHour, const Config& cfg)
{
    if (!cfg.cuckooChime || minute != 0 || hour > 23) {
        return false;
    }
    if (static_cast<int8_t>(hour) == lastChimedHour) {
        return false;
    }
    const uint8_t start = (cfg.cuckooStartHour > 23) ? 23 : cfg.cuckooStartHour;
    const uint8_t end   = (cfg.cuckooEndHour > 23) ? 23 : cfg.cuckooEndHour;
    if (start <= end) {
        return hour >= start && hour <= end;
    }
    return hour >= start || hour <= end;
}

} // namespace FaceConfig
