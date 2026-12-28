#include "gui/model/Model.hpp"

#include <ctime>

#include "SDK/Kernel/KernelProviderGUI.hpp"
#include "SDK/Messages/MessageGuard.hpp"
#include "SDK/Port/LVGL/LvglPort.hpp"
#include "gui/model/ModelListener.hpp"

Model::Model()
    : mKernel(SDK::KernelProviderGUI::GetInstance().getKernel())
{
    readInitialClock();
    SDK::LVGL::Port::GetInstance().setAppLifeCycleCallback(this);
    SDK::LVGL::Port::GetInstance().setCustomMessageHandler(this);
}

void Model::readInitialClock()
{
    const std::time_t utc = std::time(nullptr);
    std::tm           local {};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&local, &utc);
#else
    localtime_r(&utc, &local);
#endif
    mHour   = static_cast<uint8_t>(local.tm_hour);
    mMinute = static_cast<uint8_t>(local.tm_min);
    mMday   = static_cast<uint8_t>(local.tm_mday);
    mWday   = static_cast<uint8_t>(local.tm_wday);
    mMon    = static_cast<uint8_t>(local.tm_mon);
}

void Model::onResume()
{
    readInitialClock();
    if (auto msg = SDK::make_msg<CustomMessage::Refresh>(mKernel)) {
        msg.send();
    }
    notify();
}

bool Model::customMessageHandler(SDK::MessageBase* msg)
{
    if (!msg) {
        return false;
    }

    switch (msg->getType()) {
        case CustomMessage::TIME: {
            auto* m = static_cast<CustomMessage::Time*>(msg);
            mHour   = m->hour;
            mMinute = m->minute;
            mMday   = m->mday;
            mWday   = m->wday;
            mMon    = m->mon;
            notify();
            return true;
        }
        case CustomMessage::BATTERY: {
            auto* m  = static_cast<CustomMessage::Battery*>(msg);
            mBattery = m->level;
            notify();
            return true;
        }
        case CustomMessage::HEALTH: {
            auto* m          = static_cast<CustomMessage::Health*>(msg);
            mSteps           = m->steps;
            mActivityMinutes = m->activityMinutes;
            mBpm             = m->bpm;
            notify();
            return true;
        }
        case CustomMessage::CLOCK_FORMAT: {
            auto* m     = static_cast<CustomMessage::ClockFormat*>(msg);
            mIs12h      = m->is12h;
            mMonthFirst = m->monthFirst;
            notify();
            return true;
        }
        case CustomMessage::GOALS: {
            auto* m       = static_cast<CustomMessage::Goals*>(msg);
            mStepsGoal    = m->steps;
            mActivityGoal = m->activityMinutes;
            notify();
            return true;
        }
        case CustomMessage::FACE_CONFIG: {
            auto* m = static_cast<CustomMessage::FaceConfigMsg*>(msg);
            mConfig = m->config;
            notify();
            return true;
        }
        default:
            return false;
    }
}

void Model::notify()
{
    if (mListener) {
        mListener->onStateChanged();
    }
}
