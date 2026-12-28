#pragma once

#include <cstdint>

#include "Commands.hpp"
#include "FaceConfig.hpp"
#include "SDK/Interfaces/ICustomMessageHandler.hpp"
#include "SDK/Interfaces/IGuiLifeCycleCallback.hpp"
#include "SDK/Kernel/Kernel.hpp"

class ModelListener;

class Model
    : public SDK::Interface::IGuiLifeCycleCallback
    , public SDK::Interface::ICustomMessageHandler
{
public:
    Model();
    ~Model() = default;

    void bind(ModelListener* listener) { mListener = listener; }

    void onStart() override {}
    void onResume() override;
    void onSuspend() override {}
    void onStop() override {}
    bool customMessageHandler(SDK::MessageBase* msg) override;

    uint8_t hour() const { return mHour; }
    uint8_t minute() const { return mMinute; }
    uint8_t mday() const { return mMday; }
    uint8_t wday() const { return mWday; }
    uint8_t mon() const { return mMon; }

    bool is12h() const { return mIs12h; }
    bool monthFirst() const { return mMonthFirst; }

    uint8_t  battery() const { return mBattery; }
    uint32_t steps() const { return mSteps; }
    uint32_t activityMinutes() const { return mActivityMinutes; }
    uint16_t bpm() const { return mBpm; }

    uint32_t stepsGoal() const { return mStepsGoal; }
    uint32_t activityGoal() const { return mActivityGoal; }

    const FaceConfig::Config& config() const { return mConfig; }

private:
    void readInitialClock();
    void notify();

    const SDK::Kernel& mKernel;
    ModelListener* mListener = nullptr;

    uint8_t mHour   = 9;
    uint8_t mMinute = 41;
    uint8_t mMday   = 28;
    uint8_t mWday   = 1;
    uint8_t mMon    = 11;

    bool mIs12h      = false;
    bool mMonthFirst = false;

    uint8_t  mBattery         = 86;
    uint32_t mSteps           = 0;
    uint32_t mActivityMinutes = 0;
    uint16_t mBpm             = 0;

    uint32_t mStepsGoal    = 10000;
    uint32_t mActivityGoal = 30;

    FaceConfig::Config mConfig;
};
