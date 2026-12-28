#pragma once

#include <cstdint>

#include "FaceConfig.hpp"
#include "SDK/Messages/MessageBase.hpp"
#include "SDK/Messages/MessageTypes.hpp"

#pragma pack(push, 4)

namespace CustomMessage
{

// Service --> GUI
constexpr SDK::MessageType::Type BATTERY      = 0x00000001;
constexpr SDK::MessageType::Type TIME         = 0x00000002;
constexpr SDK::MessageType::Type HEALTH       = 0x00000003;
constexpr SDK::MessageType::Type CLOCK_FORMAT = 0x00000004;
constexpr SDK::MessageType::Type GOALS        = 0x00000005;
constexpr SDK::MessageType::Type FACE_CONFIG  = 0x00000006;

// GUI --> Service
constexpr SDK::MessageType::Type REFRESH      = 0x00000010;

struct Time : public SDK::MessageBase
{
    uint8_t hour;
    uint8_t minute;
    uint8_t mday;
    uint8_t wday;
    uint8_t mon;

    Time()
        : SDK::MessageBase(TIME)
        , hour(0)
        , minute(0)
        , mday(0)
        , wday(0)
        , mon(0)
    {}

    Time(uint8_t h, uint8_t m, uint8_t d, uint8_t wd, uint8_t mo)
        : SDK::MessageBase(TIME)
        , hour(h)
        , minute(m)
        , mday(d)
        , wday(wd)
        , mon(mo)
    {}
};

struct Battery : public SDK::MessageBase
{
    uint8_t level;

    Battery()
        : SDK::MessageBase(BATTERY)
        , level(0)
    {}

    explicit Battery(uint8_t lvl)
        : SDK::MessageBase(BATTERY)
        , level(lvl)
    {}
};

struct Health : public SDK::MessageBase
{
    uint32_t steps;
    uint32_t activityMinutes;
    uint16_t bpm;

    Health()
        : SDK::MessageBase(HEALTH)
        , steps(0)
        , activityMinutes(0)
        , bpm(0)
    {}

    Health(uint32_t s, uint32_t a, uint16_t b)
        : SDK::MessageBase(HEALTH)
        , steps(s)
        , activityMinutes(a)
        , bpm(b)
    {}
};

struct Goals : public SDK::MessageBase
{
    uint32_t steps;
    uint32_t activityMinutes;

    Goals()
        : SDK::MessageBase(GOALS)
        , steps(0)
        , activityMinutes(0)
    {}

    Goals(uint32_t s, uint32_t a)
        : SDK::MessageBase(GOALS)
        , steps(s)
        , activityMinutes(a)
    {}
};

struct ClockFormat : public SDK::MessageBase
{
    bool is12h;
    bool monthFirst;

    ClockFormat()
        : SDK::MessageBase(CLOCK_FORMAT)
        , is12h(false)
        , monthFirst(false)
    {}

    ClockFormat(bool f12, bool mf)
        : SDK::MessageBase(CLOCK_FORMAT)
        , is12h(f12)
        , monthFirst(mf)
    {}
};

struct FaceConfigMsg : public SDK::MessageBase
{
    FaceConfig::Config config;

    FaceConfigMsg()
        : SDK::MessageBase(FACE_CONFIG)
        , config()
    {}

    explicit FaceConfigMsg(const FaceConfig::Config& cfg)
        : SDK::MessageBase(FACE_CONFIG)
        , config(cfg)
    {}
};

struct Refresh : public SDK::MessageBase
{
    Refresh()
        : SDK::MessageBase(REFRESH)
    {}
};

static_assert(sizeof(Time) <= 256, "Time must fit kernel pool");
static_assert(sizeof(Battery) <= 256, "Battery must fit kernel pool");
static_assert(sizeof(Health) <= 256, "Health must fit kernel pool");
static_assert(sizeof(Goals) <= 256, "Goals must fit kernel pool");
static_assert(sizeof(ClockFormat) <= 256, "ClockFormat must fit kernel pool");
static_assert(sizeof(FaceConfigMsg) <= 256, "FaceConfigMsg must fit kernel pool");
static_assert(sizeof(Refresh) <= 256, "Refresh must fit kernel pool");

} // namespace CustomMessage

#pragma pack(pop)
