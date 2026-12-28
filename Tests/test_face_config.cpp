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
