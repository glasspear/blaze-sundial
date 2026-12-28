#pragma once

#include <array>
#include <cstdint>

#include <lvgl.h>

#include "FaceConfig.hpp"

namespace PeakIcons
{

inline constexpr uint16_t kSize = 16;

constexpr std::array<uint8_t, kSize * kSize> fromAscii(const std::array<const char*, kSize>& rows)
{
    std::array<uint8_t, kSize * kSize> out {};
    for (uint16_t y = 0; y < kSize; ++y) {
        for (uint16_t x = 0; x < kSize; ++x) {
            const char ch = rows[y][x];
            if (ch == '#') {
                out[y * kSize + x] = 255u;
            } else if (ch == 'o') {
                out[y * kSize + x] = 160u;
            } else {
                out[y * kSize + x] = 0u;
            }
        }
    }
    return out;
}

inline constexpr auto kStepsMap = fromAscii({
    "....##..........",
    "...####.........",
    "...####.........",
    "...####...##....",
    "...####..####...",
    "....##...####...",
    "...####..####...",
    "...####..####...",
    "....##....##....",
    ".........####...",
    ".........####...",
    "..........##....",
    "................",
    "................",
    "................",
    "................",
});

inline constexpr auto kActiveMinMap = fromAscii({
    "................",
    "................",
    ".......##.......",
    ".......##.......",
    "......####......",
    "......#..#......",
    "......#..#..#...",
    "####..#..####...",
    "...####...###...",
    "....##.....#....",
    "....##..........",
    "................",
    "................",
    "................",
    "................",
    "................",
});

inline constexpr auto kHrMap = fromAscii({
    "................",
    "..####....####..",
    ".######..######.",
    "################",
    "################",
    "################",
    "################",
    ".##############.",
    "..############..",
    "...##########...",
    "....########....",
    ".....######.....",
    "......####......",
    ".......##.......",
    "................",
    "................",
});

inline constexpr auto kDateMap = fromAscii({
    "................",
    "...##......##...",
    ".##############.",
    ".##############.",
    ".##############.",
    ".#............#.",
    ".#..##.##.##..#.",
    ".#..##.##.##..#.",
    ".#............#.",
    ".#..##.##.##..#.",
    ".#..##.##.##..#.",
    ".#............#.",
    ".##############.",
    ".##############.",
    "................",
    "................",
});

inline constexpr auto kBatteryMap = fromAscii({
    "................",
    "................",
    "................",
    ".#############..",
    ".#...........#..",
    ".#.###.###...###",
    ".#.###.###...###",
    ".#.###.###...###",
    ".#.###.###...###",
    ".#...........#..",
    ".#############..",
    "................",
    "................",
    "................",
    "................",
    "................",
});

inline constexpr auto kDayProgressMap = fromAscii({
    ".......##.......",
    ".......##.......",
    "..#..........#..",
    "...#..####..#...",
    ".....######.....",
    "....########....",
    "##..########..##",
    "##..########..##",
    "....########....",
    ".....######.....",
    "...#..####..#...",
    "..#..........#..",
    ".......##.......",
    ".......##.......",
    "................",
    "................",
});

constexpr lv_image_dsc_t makeDesc(const uint8_t* data)
{
    lv_image_dsc_t d {};
    d.header.magic = LV_IMAGE_HEADER_MAGIC;
    d.header.cf    = LV_COLOR_FORMAT_A8;
    d.header.flags = 0;
    d.header.w     = kSize;
    d.header.h     = kSize;
    d.header.stride = kSize;
    d.header.reserved_2 = 0;
    d.data_size    = kSize * kSize;
    d.data         = data;
    d.reserved     = nullptr;
    d.reserved_2   = nullptr;
    return d;
}

inline constexpr lv_image_dsc_t kStepsIcon       = makeDesc(kStepsMap.data());
inline constexpr lv_image_dsc_t kActiveMinIcon   = makeDesc(kActiveMinMap.data());
inline constexpr lv_image_dsc_t kHrIcon          = makeDesc(kHrMap.data());
inline constexpr lv_image_dsc_t kDateIcon        = makeDesc(kDateMap.data());
inline constexpr lv_image_dsc_t kBatteryIcon     = makeDesc(kBatteryMap.data());
inline constexpr lv_image_dsc_t kDayProgressIcon = makeDesc(kDayProgressMap.data());

inline const lv_image_dsc_t* iconForMetric(FaceConfig::SlotMetric metric)
{
    switch (metric) {
        case FaceConfig::SlotMetric::Steps:
            return &kStepsIcon;
        case FaceConfig::SlotMetric::ActiveMin:
            return &kActiveMinIcon;
        case FaceConfig::SlotMetric::Hr:
            return &kHrIcon;
        case FaceConfig::SlotMetric::Date:
            return &kDateIcon;
        case FaceConfig::SlotMetric::Battery:
            return &kBatteryIcon;
        case FaceConfig::SlotMetric::DayProgress:
            return &kDayProgressIcon;
        case FaceConfig::SlotMetric::None:
            return nullptr;
    }
    return nullptr;
}

} // namespace PeakIcons
