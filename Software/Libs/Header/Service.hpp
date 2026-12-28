#pragma once

#include <cstdint>
#include <ctime>

#include "FaceConfig.hpp"
#include "SDK/AppConfig/AppConfig.hpp"
#include "SDK/Kernel/Kernel.hpp"
#include "SDK/SensorLayer/SensorConnection.hpp"
#include "SDK/SensorLayer/SensorDataBatch.hpp"
#include "SDK/SensorLayer/SensorTypes.hpp"

class Service
{
public:
    explicit Service(SDK::Kernel& kernel);
    virtual ~Service();

    void run();

private:
    void connect();
    void disconnect();
    void syncHeartRateSubscription();
    void handleSensorData(uint16_t handle, SDK::Sensor::DataBatch& data);
    void refreshSystemSettings();
    void reloadConfig();
    void republishAll();
    void expireHeartRate();
    void maybePlayCuckooChime(uint8_t hour, uint8_t minute);

    void publishTime(const std::tm& local);
    void publishBatteryLevel(uint8_t level);
    void publishHealth();
    void publishClockFormat();
    void publishGoals();
    void publishFaceConfig();

    static bool isHeartRateTrusted(float bpm, float trustLevel);

    SDK::Kernel&            mKernel;
    SDK::AppConfig          mAppConfig;
    SDK::Sensor::Connection mBatterySensor;
    SDK::Sensor::Connection mStepSensor;
    SDK::Sensor::Connection mActivitySensor;
    SDK::Sensor::Connection mHeartRateSensor;

    FaceConfig::Config mConfig;
    FaceConfig::Config mSentConfig;
    bool               mConfigSent = false;

    uint8_t mHour      = 0;
    uint8_t mMinute    = 0;
    uint8_t mMday      = 0;
    uint8_t mWday      = 0;
    uint8_t mMon       = 0;
    bool    mTimeSent  = false;
    int8_t  mLastChimedHour = -1;

    uint8_t mLevel     = 0;
    bool    mLevelSent = false;

    uint32_t mSteps               = 0;
    uint32_t mActivityMinutes     = 0;
    uint16_t mBpm                 = 0;
    uint32_t mBpmAt               = 0;
    uint32_t mSentSteps           = 0;
    uint32_t mSentActivityMinutes = 0;
    uint16_t mSentBpm             = 0;
    bool     mHealthSent          = false;

    uint32_t mSettingsAt     = 0;
    bool     mIs12h          = false;
    bool     mMonthFirst     = false;
    bool     mSentIs12h      = false;
    bool     mSentMonthFirst = false;
    bool     mFormatSent     = false;

    uint32_t mStepsGoal        = 10000;
    uint32_t mActivityGoal     = 30;
    uint32_t mSentStepsGoal    = 0;
    uint32_t mSentActivityGoal = 0;
    bool     mGoalsSent        = false;
};
