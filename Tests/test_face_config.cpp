#include <gtest/gtest.h>

#include <cstring>

#include "FaceConfig.hpp"

TEST(FaceConfigTest, DefaultsAreSensibleAndGuardedHrWorks)
{
    FaceConfig::Config cfg;
    EXPECT_EQ(cfg.style, FaceConfig::Style::Sundial);
    EXPECT_FALSE(cfg.lightTheme);
    EXPECT_FALSE(cfg.cuckooChime);
    EXPECT_TRUE(cfg.usesHeartRate());

    cfg.slotBottom = FaceConfig::SlotMetric::Steps;
    EXPECT_FALSE(cfg.usesHeartRate());

    cfg.slotBottom = FaceConfig::SlotMetric::Hr;
    cfg.hrEnabled  = false;
    EXPECT_FALSE(cfg.usesHeartRate());
}

TEST(FaceConfigTest, ParsesFaceJsonAndHandlesUnknownValues)
{
    const char* json = R"({
        "schema_version": 1,
        "style": "trail",
        "light_theme": true,
        "accent": "cyan",
        "show_step_arc": false,
        "cuckoo_chime": true,
        "cuckoo_start_hour": 9,
        "cuckoo_end_hour": 20,
        "unknown_extra": {"nested": [1, 2, 3]},
        "slots": {
            "top": "date",
            "left": "steps",
            "right": "battery",
            "bottom": "day_progress",
            "sub": "none"
        }
    })";

    FaceConfig::Config cfg;
    ASSERT_TRUE(FaceConfig::parseJson(json, std::strlen(json), cfg));
    EXPECT_EQ(cfg.style, FaceConfig::Style::Trail);
    EXPECT_TRUE(cfg.lightTheme);
    EXPECT_EQ(cfg.accent, FaceConfig::Accent::Cyan);
    EXPECT_FALSE(cfg.showStepArc);
    EXPECT_TRUE(cfg.cuckooChime);
    EXPECT_EQ(cfg.cuckooStartHour, 9);
    EXPECT_EQ(cfg.cuckooEndHour, 20);
    EXPECT_EQ(cfg.slotBottom, FaceConfig::SlotMetric::DayProgress);
    EXPECT_EQ(cfg.slotSub, FaceConfig::SlotMetric::None);
    EXPECT_FALSE(cfg.usesHeartRate());
}

TEST(FaceConfigTest, CuckooChimeRespectsWindowAndDeduplicates)
{
    FaceConfig::Config cfg;
    cfg.cuckooChime     = true;
    cfg.cuckooStartHour = 8;
    cfg.cuckooEndHour   = 21;

    EXPECT_FALSE(FaceConfig::shouldTriggerCuckoo(7, 0, -1, cfg));
    EXPECT_TRUE(FaceConfig::shouldTriggerCuckoo(8, 0, -1, cfg));
    EXPECT_FALSE(FaceConfig::shouldTriggerCuckoo(8, 0, 8, cfg));
    EXPECT_FALSE(FaceConfig::shouldTriggerCuckoo(8, 15, -1, cfg));
    EXPECT_TRUE(FaceConfig::shouldTriggerCuckoo(21, 0, 20, cfg));
    EXPECT_FALSE(FaceConfig::shouldTriggerCuckoo(22, 0, 21, cfg));

    cfg.cuckooChime = false;
    EXPECT_FALSE(FaceConfig::shouldTriggerCuckoo(12, 0, -1, cfg));
}

TEST(FaceConfigTest, ParsesPeakStyleAndSolarOptions)
{
    const char* json = R"({
        "style": "peak",
        "solar_palette": true,
        "auto_theme": true,
        "light_theme": false,
        "slots": {
            "top": "date",
            "left": "steps",
            "bottom": "active_min",
            "right": "hr",
            "sub": "battery"
        }
    })";

    FaceConfig::Config cfg;
    ASSERT_TRUE(FaceConfig::parseJson(json, std::strlen(json), cfg));
    EXPECT_EQ(cfg.style, FaceConfig::Style::Peak);
    EXPECT_TRUE(cfg.solarPalette);
    EXPECT_TRUE(cfg.autoTheme);
    EXPECT_FALSE(cfg.lightTheme);
    EXPECT_EQ(cfg.slotSub, FaceConfig::SlotMetric::Battery);

    EXPECT_EQ(FaceConfig::solarPhaseForHour(4), FaceConfig::SolarPhase::Night);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(5), FaceConfig::SolarPhase::Dawn);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(7), FaceConfig::SolarPhase::Dawn);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(8), FaceConfig::SolarPhase::Morning);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(11), FaceConfig::SolarPhase::Morning);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(12), FaceConfig::SolarPhase::Midday);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(16), FaceConfig::SolarPhase::Midday);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(17), FaceConfig::SolarPhase::Sunset);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(19), FaceConfig::SolarPhase::Sunset);
    EXPECT_EQ(FaceConfig::solarPhaseForHour(20), FaceConfig::SolarPhase::Night);

    EXPECT_FALSE(FaceConfig::effectiveLightTheme(cfg, 6));
    EXPECT_TRUE(FaceConfig::effectiveLightTheme(cfg, 7));
    EXPECT_TRUE(FaceConfig::effectiveLightTheme(cfg, 18));
    EXPECT_FALSE(FaceConfig::effectiveLightTheme(cfg, 19));

    cfg.autoTheme  = false;
    cfg.lightTheme = true;
    EXPECT_TRUE(FaceConfig::effectiveLightTheme(cfg, 2));
    EXPECT_TRUE(cfg.peakIcons);

    const char* noIconsJson = R"({ "style": "peak", "peak_icons": false })";
    ASSERT_TRUE(FaceConfig::parseJson(noIconsJson, std::strlen(noIconsJson), cfg));
    EXPECT_FALSE(cfg.peakIcons);
}
