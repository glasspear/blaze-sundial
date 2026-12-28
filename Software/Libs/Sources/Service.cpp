#include "Service.hpp"

#include <ctime>

#include "AppConfigFields.hpp"
#include "Commands.hpp"
#include "SDK/Messages/CommandMessages.hpp"
#include "SDK/Messages/MessageBase.hpp"
#include "SDK/Messages/MessageGuard.hpp"
#include "SDK/Messages/MessageTypes.hpp"
#include "SDK/Messages/SensorLayerMessages.hpp"
#include "SDK/SensorLayer/DataParsers/SensorDataParserActivity.hpp"
#include "SDK/SensorLayer/DataParsers/SensorDataParserBatteryLevel.hpp"
#include "SDK/SensorLayer/DataParsers/SensorDataParserHeartRate.hpp"
#include "SDK/SensorLayer/DataParsers/SensorDataParserStepCounter.hpp"

#define LOG_MODULE_PRX   "Service"
#define LOG_MODULE_LEVEL LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

namespace
{
constexpr uint32_t kSecondsPerMinute = 60;
constexpr uint32_t kMsPerSecond      = 1000;
constexpr uint32_t kStartupGraceMs   = 5u * kMsPerSecond;
constexpr uint32_t kSettingsTimeoutMs = 100;
constexpr uint32_t kSettingsPollMs   = 60u * kMsPerSecond;
constexpr float    kMinPlausibleBpm  = 20.0f;
constexpr float    kMinTrustLevel    = 1.0f;
constexpr float    kMaxTrustLevel    = 3.0f;
constexpr uint32_t kHeartRateHoldMs  = 10u * kMsPerSecond;

// Classic descending minor-third cuckoo frequencies (G5 -> E5).
constexpr uint16_t kCuckooHighHz = 784;
constexpr uint16_t kCuckooLowHz  = 659;
constexpr uint8_t  kCuckooVolume = 66;

void readLocalTime(std::tm& out)
{
    const std::time_t utc = std::time(nullptr);
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&out, &utc);
#else
    localtime_r(&utc, &out);
#endif
}

uint32_t msToHeartRateExpiry(uint16_t bpm, uint32_t heldAt, uint32_t now)
{
    if (bpm == 0u) {
        return 0;
    }
    const uint32_t elapsed = now - heldAt;
    if (elapsed >= kHeartRateHoldMs) {
        return 0;
    }
    return kHeartRateHoldMs - elapsed;
}

uint32_t msToNextMinute(const std::tm& local)
{
    const uint32_t sec = static_cast<uint32_t>(local.tm_sec) % kSecondsPerMinute;
    return (kSecondsPerMinute - sec) * kMsPerSecond;
}
} // namespace

Service::Service(SDK::Kernel& kernel)
    : mKernel(kernel)
    , mBatterySensor(SDK::Sensor::Type::BATTERY_LEVEL)
    , mStepSensor(SDK::Sensor::Type::STEP_COUNTER_DAILY)
    , mActivitySensor(SDK::Sensor::Type::ACTIVITY_TIME_DAILY)
    , mHeartRateSensor(SDK::Sensor::Type::HEART_RATE)
{
}

Service::~Service()
{
    disconnect();
}

void Service::run()
{
    LOG_INFO("Blaze Sundial service started\n");

    reloadConfig();
    connect();

    // Prevent an immediate chime if the watch happens to boot at :00.
    std::tm bootLocal {};
    readLocalTime(bootLocal);
    if (bootLocal.tm_min == 0) {
        mLastChimedHour = static_cast<int8_t>(bootLocal.tm_hour);
    }

    bool           guiStarted = false;
    const uint32_t startTime  = mKernel.sys.getTimeMs();

    while (true) {
        std::tm local {};
        readLocalTime(local);
        publishTime(local);
        maybePlayCuckooChime(static_cast<uint8_t>(local.tm_hour),
                             static_cast<uint8_t>(local.tm_min));

        expireHeartRate();

        uint32_t       wait = msToNextMinute(local);
        const uint32_t hold = msToHeartRateExpiry(mBpm, mBpmAt, mKernel.sys.getTimeMs());
        if (hold != 0u && hold < wait) {
            wait = hold;
        }

        if ((mKernel.sys.getTimeMs() - mSettingsAt) >= kSettingsPollMs) {
            refreshSystemSettings();
            reloadConfig();
        }

        if (!guiStarted) {
            const uint32_t elapsed = mKernel.sys.getTimeMs() - startTime;
            if (elapsed >= kStartupGraceMs) {
                LOG_INFO("GUI never started, exiting service\n");
                disconnect();
                return;
            }
            if ((kStartupGraceMs - elapsed) < wait) {
                wait = kStartupGraceMs - elapsed;
            }
        }

        SDK::MessageBase* msg = nullptr;
        if (!mKernel.comm.getMessage(msg, wait)) {
            continue;
        }

        bool done = false;
        switch (msg->getType()) {
            case SDK::MessageType::EVENT_SENSOR_LAYER_DATA: {
                auto* event = static_cast<SDK::Message::Sensor::EventData*>(msg);
                SDK::Sensor::DataBatch batch(event->data, event->count, event->stride);
                handleSensorData(event->handle, batch);
            } break;

            case SDK::MessageType::COMMAND_APP_NOTIF_GUI_RUN:
                LOG_INFO("GUI running\n");
                guiStarted = true;
                reloadConfig();
                refreshSystemSettings();
                publishFaceConfig();
                break;

            case CustomMessage::REFRESH:
                reloadConfig();
                republishAll();
                break;

            case SDK::MessageType::COMMAND_APP_STOP:
            case SDK::MessageType::COMMAND_APP_NOTIF_GUI_STOP:
                done = true;
                break;

            default:
                break;
        }

        mKernel.comm.releaseMessage(msg);

        if (done) {
            LOG_INFO("Exiting\n");
            disconnect();
            return;
        }
    }
}

void Service::connect()
{
    if (!mBatterySensor.isConnected()) {
        mBatterySensor.connect();
    }
    if (!mStepSensor.isConnected()) {
        mStepSensor.connect();
    }
    if (!mActivitySensor.isConnected()) {
        mActivitySensor.connect();
    }
    syncHeartRateSubscription();
}

void Service::disconnect()
{
    if (mBatterySensor.isConnected()) {
        mBatterySensor.disconnect();
    }
    if (mStepSensor.isConnected()) {
        mStepSensor.disconnect();
    }
    if (mActivitySensor.isConnected()) {
        mActivitySensor.disconnect();
    }
    if (mHeartRateSensor.isConnected()) {
        mHeartRateSensor.disconnect();
    }
}

void Service::syncHeartRateSubscription()
{
    if (mConfig.usesHeartRate()) {
        if (!mHeartRateSensor.isConnected()) {
            mHeartRateSensor.connect();
        }
    } else {
        if (mHeartRateSensor.isConnected()) {
            mHeartRateSensor.disconnect();
        }
        if (mBpm != 0u) {
            mBpm = 0;
            publishHealth();
        }
    }
}

void applyAppConfig(const SDK::AppConfig& appCfg, FaceConfig::Config& cfg)
{
    if (appCfg.has("faceStyle")) {
        char styleStr[16] = {};
        appCfg.getString("faceStyle", styleStr, sizeof(styleStr));
        cfg.style = FaceConfig::styleFromString(styleStr, cfg.style);
    }
    if (appCfg.has("lightTheme")) {
        cfg.lightTheme = appCfg.getBool("lightTheme");
    }
    if (appCfg.has("solarPalette")) {
        cfg.solarPalette = appCfg.getBool("solarPalette");
    }
    if (appCfg.has("autoTheme")) {
        cfg.autoTheme = appCfg.getBool("autoTheme");
    }
    if (appCfg.has("peakIcons")) {
        cfg.peakIcons = appCfg.getBool("peakIcons");
    }
    if (appCfg.has("cuckooChime")) {
        cfg.cuckooChime = appCfg.getBool("cuckooChime");
    }
    if (appCfg.has("cuckooStartHour")) {
        const int32_t sHour = appCfg.getInt("cuckooStartHour");
        cfg.cuckooStartHour = (sHour < 0) ? 0 : (sHour > 23 ? 23 : static_cast<uint8_t>(sHour));
    }
    if (appCfg.has("cuckooEndHour")) {
        const int32_t eHour = appCfg.getInt("cuckooEndHour");
        cfg.cuckooEndHour   = (eHour < 0) ? 0 : (eHour > 23 ? 23 : static_cast<uint8_t>(eHour));
    }
}

void Service::reloadConfig()
{
    FaceConfig::Config next;

    // Construct a fresh AppConfig so phone edits arriving over BLE are re-read from disk.
    SDK::AppConfig appCfg(mKernel, SundialConfig::kFileName, SundialConfig::kFields,
                          SundialConfig::kFieldCount);

    SDK::Interface::IFileSystem::ObjectInfo appInfo {};
    SDK::Interface::IFileSystem::ObjectInfo faceInfo {};
    const bool hasAppInfo  = appCfg.isLoaded() && mKernel.fs.objectInfo(SundialConfig::kFileName, appInfo);
    const bool hasFaceInfo = mKernel.fs.exist(FaceConfig::kFaceJsonPath) &&
                             mKernel.fs.objectInfo(FaceConfig::kFaceJsonPath, faceInfo);

    // Let whichever file was modified more recently win for shared keys while preserving
    // desktop-only fields (slots, accent, arcs) from face.json.
    const bool desktopWins =
        hasFaceInfo && (!appCfg.isLoaded() || (hasAppInfo && faceInfo.utc > appInfo.utc));

    if (desktopWins) {
        applyAppConfig(appCfg, next);
        FaceConfig::loadFromFileSystem(mKernel.fs, next);
    } else {
        FaceConfig::loadFromFileSystem(mKernel.fs, next);
        applyAppConfig(appCfg, next);
    }

    mConfig = next;
    syncHeartRateSubscription();
    publishFaceConfig();
}

bool Service::isHeartRateTrusted(float bpm, float trustLevel)
{
    return (bpm > kMinPlausibleBpm) && (trustLevel >= kMinTrustLevel) &&
           (trustLevel <= kMaxTrustLevel);
}

void Service::expireHeartRate()
{
    if (mBpm != 0u && (mKernel.sys.getTimeMs() - mBpmAt) >= kHeartRateHoldMs) {
        mBpm = 0;
        publishHealth();
    }
}

void Service::maybePlayCuckooChime(uint8_t hour, uint8_t minute)
{
    if (!FaceConfig::shouldTriggerCuckoo(hour, minute, mLastChimedHour, mConfig)) {
        return;
    }

    mLastChimedHour = static_cast<int8_t>(hour);

    if (auto msg = SDK::make_msg<SDK::Message::RequestBuzzerPlay>(mKernel)) {
        uint32_t idx = 0;
        msg->notes[idx++] = { 140, kCuckooVolume, 0, kCuckooHighHz };
        msg->notes[idx++] = { 70, 0, 0, 0 };
        msg->notes[idx++] = { 240, kCuckooVolume, 0, kCuckooLowHz };
        // Play a playful second call at noon (12:00).
        if (hour == 12) {
            msg->notes[idx++] = { 140, 0, 0, 0 };
            msg->notes[idx++] = { 140, kCuckooVolume, 0, kCuckooHighHz };
            msg->notes[idx++] = { 70, 0, 0, 0 };
            msg->notes[idx++] = { 260, kCuckooVolume, 0, kCuckooLowHz };
        }
        msg->notesCount = idx;
        msg.send();
    }

    if (mConfig.cuckooVibrate) {
        if (auto msg = SDK::make_msg<SDK::Message::RequestVibroPlay>(mKernel)) {
            msg->notes[0] = {
                static_cast<uint8_t>(SDK::Message::RequestVibroPlay::Effect::DOUBLE_CLICK_100),
                0
            };
            msg->notesCount = 1;
            msg.send();
        }
    }
}

void Service::handleSensorData(uint16_t handle, SDK::Sensor::DataBatch& data)
{
    if (data.size() == 0) {
        return;
    }
    const SDK::Sensor::DataView newest = data[data.size() - 1];

    if (mBatterySensor.matchesDriver(handle)) {
        SDK::SensorDataParser::BatteryLevel parser(newest);
        if (parser.isDataValid()) {
            publishBatteryLevel(static_cast<uint8_t>(parser.getCharge()));
        }
        return;
    }

    if (mStepSensor.matchesDriver(handle)) {
        SDK::SensorDataParser::StepCounter parser(newest);
        if (parser.isDataValid()) {
            mSteps = parser.getStepCount();
            publishHealth();
        }
        return;
    }

    if (mActivitySensor.matchesDriver(handle)) {
        SDK::SensorDataParser::Activity parser(newest);
        if (parser.isDataValid()) {
            mActivityMinutes = parser.getDuration();
            publishHealth();
        }
        return;
    }

    if (mHeartRateSensor.matchesDriver(handle)) {
        SDK::SensorDataParser::HeartRate parser(newest);
        if (!parser.isDataValid()) {
            return;
        }
        if (isHeartRateTrusted(parser.getBpm(), parser.getTrustLevel())) {
            mBpm   = static_cast<uint16_t>(parser.getBpm());
            mBpmAt = mKernel.sys.getTimeMs();
        }
        expireHeartRate();
        publishHealth();
    }
}

void Service::republishAll()
{
    mTimeSent   = false;
    mLevelSent  = false;
    mHealthSent = false;
    mFormatSent = false;
    mGoalsSent  = false;
    mConfigSent = false;

    publishBatteryLevel(mLevel);
    publishHealth();
    refreshSystemSettings();
    publishFaceConfig();
}

void Service::refreshSystemSettings()
{
    mSettingsAt = mKernel.sys.getTimeMs();
    if (auto msg = SDK::make_msg<SDK::Message::RequestSystemSettings>(mKernel)) {
        if (msg.send(kSettingsTimeoutMs) && msg.ok()) {
            mIs12h        = msg->timeFormat;
            mMonthFirst   = msg->dateMonthFirst;
            mStepsGoal    = (msg->steps > 0) ? msg->steps : 10000;
            mActivityGoal = (msg->activityMin > 0) ? msg->activityMin : 30;
        }
    }
    publishClockFormat();
    publishGoals();
}

void Service::publishTime(const std::tm& local)
{
    const uint8_t hour   = static_cast<uint8_t>(local.tm_hour);
    const uint8_t minute = static_cast<uint8_t>(local.tm_min);
    const uint8_t mday   = static_cast<uint8_t>(local.tm_mday);
    const uint8_t wday   = static_cast<uint8_t>(local.tm_wday);
    const uint8_t mon    = static_cast<uint8_t>(local.tm_mon);

    if (mTimeSent && hour == mHour && minute == mMinute && mday == mMday &&
        wday == mWday && mon == mMon) {
        return;
    }
    mHour     = hour;
    mMinute   = minute;
    mMday     = mday;
    mWday     = wday;
    mMon      = mon;
    mTimeSent = SDK::send_msg<CustomMessage::Time>(mKernel, hour, minute, mday, wday, mon);
}

void Service::publishBatteryLevel(uint8_t level)
{
    if (mLevelSent && level == mLevel) {
        return;
    }
    mLevel     = level;
    mLevelSent = SDK::send_msg<CustomMessage::Battery>(mKernel, mLevel);
}

void Service::publishHealth()
{
    if (mHealthSent && mSteps == mSentSteps && mActivityMinutes == mSentActivityMinutes &&
        mBpm == mSentBpm) {
        return;
    }
    mSentSteps           = mSteps;
    mSentActivityMinutes = mActivityMinutes;
    mSentBpm             = mBpm;
    mHealthSent          = SDK::send_msg<CustomMessage::Health>(
        mKernel, mSentSteps, mSentActivityMinutes, mSentBpm);
}

void Service::publishClockFormat()
{
    if (mFormatSent && mIs12h == mSentIs12h && mMonthFirst == mSentMonthFirst) {
        return;
    }
    mSentIs12h      = mIs12h;
    mSentMonthFirst = mMonthFirst;
    mFormatSent     = SDK::send_msg<CustomMessage::ClockFormat>(
        mKernel, mSentIs12h, mSentMonthFirst);
}

void Service::publishGoals()
{
    if (mGoalsSent && mStepsGoal == mSentStepsGoal && mActivityGoal == mSentActivityGoal) {
        return;
    }
    mSentStepsGoal    = mStepsGoal;
    mSentActivityGoal = mActivityGoal;
    mGoalsSent        = SDK::send_msg<CustomMessage::Goals>(
        mKernel, mSentStepsGoal, mSentActivityGoal);
}

void Service::publishFaceConfig()
{
    if (mConfigSent && mConfig == mSentConfig) {
        return;
    }
    mSentConfig = mConfig;
    mConfigSent = SDK::send_msg<CustomMessage::FaceConfigMsg>(mKernel, mSentConfig);
}
