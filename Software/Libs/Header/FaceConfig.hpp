#pragma once

#include <cstddef>
#include <cstdint>

namespace SDK::Interface
{
class IFileSystem;
}

namespace FaceConfig
{

inline constexpr const char* kFaceJsonPath = "../SharedData/face.json";
inline constexpr size_t      kMaxJsonBytes = 2048;

enum class Style : uint8_t
{
    Sundial = 0,
    Peak,
    Minimal,
    Trail,
    Analog
};

enum class SolarPhase : uint8_t
{
    Dawn = 0,
    Morning,
    Midday,
    Sunset,
    Night
};

enum class Accent : uint8_t
{
    Amber = 0,
    Teal,
    Cyan,
    Green,
    Red,
    White
};

enum class SlotMetric : uint8_t
{
    None = 0,
    Date,
    Steps,
    ActiveMin,
    Hr,
    Battery,
    DayProgress
};

struct Config
{
    Style      style           = Style::Sundial;
    bool       lightTheme      = false;
    bool       solarPalette    = false;
    bool       autoTheme       = false;
    bool       peakIcons       = true;
    Accent     accent          = Accent::Amber;
    bool       showStepArc     = true;
    bool       showActivityArc = true;
    bool       hrEnabled       = true;
    bool       cuckooChime     = false;
    bool       cuckooVibrate   = false;
    uint8_t    cuckooStartHour = 8;
    uint8_t    cuckooEndHour   = 21;
    SlotMetric slotTop         = SlotMetric::Date;
    SlotMetric slotLeft        = SlotMetric::Steps;
    SlotMetric slotRight       = SlotMetric::Battery;
    SlotMetric slotBottom      = SlotMetric::Hr;
    SlotMetric slotSub         = SlotMetric::ActiveMin;

    bool usesHeartRate() const
    {
        if (!hrEnabled) {
            return false;
        }
        return slotTop == SlotMetric::Hr || slotLeft == SlotMetric::Hr ||
               slotRight == SlotMetric::Hr || slotBottom == SlotMetric::Hr ||
               slotSub == SlotMetric::Hr;
    }

    bool operator==(const Config& o) const
    {
        return style == o.style && lightTheme == o.lightTheme &&
               solarPalette == o.solarPalette && autoTheme == o.autoTheme &&
               peakIcons == o.peakIcons && accent == o.accent &&
               showStepArc == o.showStepArc && showActivityArc == o.showActivityArc &&
               hrEnabled == o.hrEnabled && cuckooChime == o.cuckooChime &&
               cuckooVibrate == o.cuckooVibrate && cuckooStartHour == o.cuckooStartHour &&
               cuckooEndHour == o.cuckooEndHour && slotTop == o.slotTop &&
               slotLeft == o.slotLeft && slotRight == o.slotRight &&
               slotBottom == o.slotBottom && slotSub == o.slotSub;
    }

    bool operator!=(const Config& o) const
    {
        return !(*this == o);
    }
};

Style      styleFromString(const char* s, Style fallback = Style::Sundial);
Accent     accentFromString(const char* s, Accent fallback = Accent::Amber);
SlotMetric slotFromString(const char* s, SlotMetric fallback = SlotMetric::None);

bool parseJson(const char* data, size_t len, Config& out);
bool loadFromFileSystem(SDK::Interface::IFileSystem& fs, Config& out);

/// Returns the solar color phase for a local hour (0-23).
inline SolarPhase solarPhaseForHour(uint8_t hour)
{
    if (hour >= 5 && hour <= 7) {
        return SolarPhase::Dawn;
    }
    if (hour >= 8 && hour <= 11) {
        return SolarPhase::Morning;
    }
    if (hour >= 12 && hour <= 16) {
        return SolarPhase::Midday;
    }
    if (hour >= 17 && hour <= 19) {
        return SolarPhase::Sunset;
    }
    return SolarPhase::Night;
}

/// Returns true when light theme should render (respects autoTheme 07:00-19:00).
inline bool effectiveLightTheme(const Config& cfg, uint8_t hour)
{
    if (cfg.autoTheme) {
        return hour >= 7 && hour < 19;
    }
    return cfg.lightTheme;
}

/// Returns true if the classic hourly cuckoo chime should fire at (hour, minute).
/// Supports normal daytime windows (start <= end) and wrap-around windows (start > end).
bool shouldTriggerCuckoo(uint8_t hour, uint8_t minute, int8_t lastChimedHour, const Config& cfg);

} // namespace FaceConfig
