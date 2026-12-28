#pragma once

#include <lvgl.h>

#include "gui/model/Model.hpp"
#include "gui/model/ModelListener.hpp"

class FaceScreen : public ModelListener
{
public:
    explicit FaceScreen(Model& model);
    ~FaceScreen() override;

    void create();
    void onStateChanged() override;
    lv_obj_t* root() const { return mRoot; }

private:
    void formatSlot(FaceConfig::SlotMetric metric, char* buf, size_t cap) const;
    void render();

    Model&    mModel;
    lv_obj_t* mRoot = nullptr;

    // Rim arcs (shared across Sundial, Trail, Analog)
    lv_obj_t* mStepArc     = nullptr;
    lv_obj_t* mActivityArc = nullptr;

    // Sundial solar daylight arc & sun dot
    lv_obj_t* mSunArc = nullptr;
    lv_obj_t* mSunDot = nullptr;

    // Digital time & rules
    lv_obj_t* mTimeLabel     = nullptr;
    lv_obj_t* mMeridiemLabel = nullptr;
    lv_obj_t* mRuleTop       = nullptr;
    lv_obj_t* mRuleBottom    = nullptr;

    // Analog dial elements
    lv_obj_t*        mTicks[12] = {};
    lv_point_precise_t mTickPts[12][2] = {};
    lv_obj_t*        mHourHand = nullptr;
    lv_obj_t*        mMinHand  = nullptr;
    lv_point_precise_t mHourPts[2] = {};
    lv_point_precise_t mMinPts[2]  = {};
    lv_obj_t*        mCenterHub = nullptr;

    // Peak stacked layout elements
    lv_obj_t* mBattSegs[4] = {};
    lv_obj_t* mPeakDot1    = nullptr;
    lv_obj_t* mPeakDot2    = nullptr;
    lv_obj_t* mPeakDot3    = nullptr;
    lv_obj_t* mPeakIcon1   = nullptr;
    lv_obj_t* mPeakIcon2   = nullptr;
    lv_obj_t* mPeakIcon3   = nullptr;
    lv_obj_t* mPeakRule1   = nullptr;
    lv_obj_t* mPeakRule2   = nullptr;

    // Complication slots
    lv_obj_t* mSlotTop    = nullptr;
    lv_obj_t* mSlotLeft   = nullptr;
    lv_obj_t* mSlotRight  = nullptr;
    lv_obj_t* mSlotBottom = nullptr;
    lv_obj_t* mSlotSub    = nullptr;
};
