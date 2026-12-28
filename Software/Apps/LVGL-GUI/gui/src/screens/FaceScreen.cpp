#include "gui/screens/FaceScreen.hpp"

#include <cmath>
#include <cstdio>

#include "SDK/GUI/Color.hpp"
#include "gui/PeakIcons.hpp"
#include "una_kit/Assets.hpp"
#include "una_kit/Theme.hpp"

namespace
{

constexpr int32_t kCenter = 120;
constexpr float   kPi     = 3.14159265f;

const char* kDayNames[] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
const char* kMonNames[] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

struct Palette
{
    uint32_t primary;
    uint32_t secondary;
};

uint32_t resolveAccent(FaceConfig::Accent accent, bool lightTheme)
{
    switch (accent) {
        case FaceConfig::Accent::Amber:
            return SDK::GUI::Color::YELLOW_DARK;
        case FaceConfig::Accent::Teal:
            return lightTheme ? SDK::GUI::Color::TEAL_DARK : SDK::GUI::Color::TEAL;
        case FaceConfig::Accent::Cyan:
            return lightTheme ? SDK::GUI::Color::TEAL_DARK : SDK::GUI::Color::CYAN_LIGHT;
        case FaceConfig::Accent::Green:
            return SDK::GUI::Color::GREEN;
        case FaceConfig::Accent::Red:
            return SDK::GUI::Color::RED;
        case FaceConfig::Accent::White:
            return lightTheme ? SDK::GUI::Color::BLACK : SDK::GUI::Color::WHITE;
    }
    return SDK::GUI::Color::YELLOW_DARK;
}

Palette resolvePalette(const FaceConfig::Config& cfg, uint8_t hour, bool lightTheme)
{
    if (!cfg.solarPalette) {
        return {
            resolveAccent(cfg.accent, lightTheme),
            lightTheme ? UnaKit::Theme::Light::Header : UnaKit::Theme::Dark::Title
        };
    }

    const FaceConfig::SolarPhase phase = FaceConfig::solarPhaseForHour(hour);
    switch (phase) {
        case FaceConfig::SolarPhase::Dawn:
            return lightTheme
                       ? Palette { SDK::GUI::Color::CRIMSON, SDK::GUI::Color::SIENNA_DARK }
                       : Palette { SDK::GUI::Color::SALMON, SDK::GUI::Color::YELLOW_DARK };
        case FaceConfig::SolarPhase::Morning:
            return lightTheme
                       ? Palette { SDK::GUI::Color::SIENNA_DARK, SDK::GUI::Color::TEAL_DARK }
                       : Palette { SDK::GUI::Color::YELLOW_DARK, SDK::GUI::Color::SEAFOAM };
        case FaceConfig::SolarPhase::Midday:
            return lightTheme
                       ? Palette { SDK::GUI::Color::AZURE, SDK::GUI::Color::TEAL_DARK }
                       : Palette { SDK::GUI::Color::SKY, SDK::GUI::Color::AQUA };
        case FaceConfig::SolarPhase::Sunset:
            return lightTheme
                       ? Palette { SDK::GUI::Color::ORANGE_DARK, SDK::GUI::Color::PLUM }
                       : Palette { SDK::GUI::Color::ORANGE_DARK, SDK::GUI::Color::ROSE_DARK };
        case FaceConfig::SolarPhase::Night:
            return lightTheme
                       ? Palette { SDK::GUI::Color::INDIGO, SDK::GUI::Color::TEAL_BLUE }
                       : Palette { SDK::GUI::Color::PERIWINKLE, SDK::GUI::Color::CORNFLOWER };
    }
    return { resolveAccent(cfg.accent, lightTheme), SDK::GUI::Color::TEAL };
}

void formatWithComma(uint32_t value, char* buf, size_t cap)
{
    if (value >= 1000u) {
        const unsigned long thousands = static_cast<unsigned long>(value / 1000u);
        const unsigned long rem       = static_cast<unsigned long>(value % 1000u);
        std::snprintf(buf, cap, "%lu,%03lu", thousands, rem);
    } else {
        std::snprintf(buf, cap, "%lu", static_cast<unsigned long>(value));
    }
}

void setHidden(lv_obj_t* obj, bool hidden)
{
    if (!obj) {
        return;
    }
    if (hidden) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

lv_obj_t* makeLabel(lv_obj_t* parent, const lv_font_t* font, lv_text_align_t align)
{
    lv_obj_t* lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(lbl, font, 0);
    lv_obj_set_style_text_align(lbl, align, 0);
    lv_label_set_text(lbl, "");
    return lbl;
}

lv_obj_t* makeArc(lv_obj_t* parent, int32_t size, int32_t startDeg, int32_t endDeg, int32_t width)
{
    lv_obj_t* arc = lv_arc_create(parent);
    lv_obj_set_size(arc, size, size);
    lv_obj_center(arc);
    lv_arc_set_bg_angles(arc, startDeg, endDeg);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 0);
    lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(arc, width, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    return arc;
}

lv_obj_t* makeLine(lv_obj_t* parent, int32_t width)
{
    lv_obj_t* line = lv_line_create(parent);
    lv_obj_set_style_line_width(line, width, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    return line;
}

} // namespace

FaceScreen::FaceScreen(Model& model)
    : mModel(model)
{
}

FaceScreen::~FaceScreen()
{
    mModel.bind(nullptr);
    if (mRoot) {
        lv_obj_delete(mRoot);
        mRoot = nullptr;
    }
}

void FaceScreen::create()
{
    mRoot = lv_obj_create(nullptr);
    lv_obj_remove_flag(mRoot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_width(mRoot, 0, 0);
    lv_obj_set_style_radius(mRoot, 0, 0);
    lv_obj_set_style_pad_all(mRoot, 0, 0);

    // Goal rim arcs (left = steps, right = active min)
    mStepArc     = makeArc(mRoot, 232, 130, 230, 5);
    mActivityArc = makeArc(mRoot, 232, 310, 410, 5);

    // Sundial solar daylight arc (top semicircle)
    mSunArc = makeArc(mRoot, 198, 202, 338, 3);
    mSunDot = lv_obj_create(mRoot);
    lv_obj_set_size(mSunDot, 12, 12);
    lv_obj_set_style_radius(mSunDot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(mSunDot, 0, 0);
    lv_obj_remove_flag(mSunDot, LV_OBJ_FLAG_SCROLLABLE);

    // Analog 12-hour ticks & hands
    for (int i = 0; i < 12; ++i) {
        const float angle = static_cast<float>(i) * (kPi / 6.0f) - (kPi * 0.5f);
        const bool  card  = (i % 3) == 0;
        const float rIn   = card ? 94.0f : 100.0f;
        const float rOut  = 108.0f;
        mTickPts[i][0]    = {
            static_cast<lv_value_precise_t>(kCenter + rIn * std::cos(angle)),
            static_cast<lv_value_precise_t>(kCenter + rIn * std::sin(angle))
        };
        mTickPts[i][1] = {
            static_cast<lv_value_precise_t>(kCenter + rOut * std::cos(angle)),
            static_cast<lv_value_precise_t>(kCenter + rOut * std::sin(angle))
        };
        mTicks[i] = makeLine(mRoot, card ? 4 : 2);
        lv_line_set_points(mTicks[i], mTickPts[i], 2);
    }

    mHourHand  = makeLine(mRoot, 6);
    mMinHand   = makeLine(mRoot, 4);
    mCenterHub = lv_obj_create(mRoot);
    lv_obj_set_size(mCenterHub, 12, 12);
    lv_obj_set_style_radius(mCenterHub, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(mCenterHub, 0, 0);
    lv_obj_remove_flag(mCenterHub, LV_OBJ_FLAG_SCROLLABLE);

    // Thin horizon rules for digital layouts
    mRuleTop = lv_obj_create(mRoot);
    lv_obj_set_style_border_width(mRuleTop, 0, 0);
    lv_obj_set_style_radius(mRuleTop, 0, 0);
    mRuleBottom = lv_obj_create(mRoot);
    lv_obj_set_style_border_width(mRuleBottom, 0, 0);
    lv_obj_set_style_radius(mRuleBottom, 0, 0);

    // Peak stacked layout widgets
    for (int i = 0; i < 4; ++i) {
        mBattSegs[i] = lv_obj_create(mRoot);
        lv_obj_set_size(mBattSegs[i], 9, 12);
        lv_obj_set_style_radius(mBattSegs[i], 2, 0);
        lv_obj_set_style_border_width(mBattSegs[i], 0, 0);
        lv_obj_remove_flag(mBattSegs[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    auto makeDot = [this]() {
        lv_obj_t* dot = lv_obj_create(mRoot);
        lv_obj_set_size(dot, 8, 8);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_remove_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
        return dot;
    };
    mPeakDot1 = makeDot();
    mPeakDot2 = makeDot();
    mPeakDot3 = makeDot();

    mPeakIcon1 = lv_image_create(mRoot);
    mPeakIcon2 = lv_image_create(mRoot);
    mPeakIcon3 = lv_image_create(mRoot);

    mPeakRule1 = lv_obj_create(mRoot);
    lv_obj_set_size(mPeakRule1, 116, 1);
    lv_obj_set_style_border_width(mPeakRule1, 0, 0);
    lv_obj_set_style_radius(mPeakRule1, 0, 0);
    mPeakRule2 = lv_obj_create(mRoot);
    lv_obj_set_size(mPeakRule2, 116, 1);
    lv_obj_set_style_border_width(mPeakRule2, 0, 0);
    lv_obj_set_style_radius(mPeakRule2, 0, 0);

    // Digital time
    mTimeLabel     = makeLabel(mRoot, &poppins_semibold_60, LV_TEXT_ALIGN_CENTER);
    mMeridiemLabel = makeLabel(mRoot, &poppins_regular_14, LV_TEXT_ALIGN_CENTER);

    // Five data-driven complication slots
    mSlotTop    = makeLabel(mRoot, &poppins_medium_18, LV_TEXT_ALIGN_CENTER);
    mSlotLeft   = makeLabel(mRoot, &poppins_regular_16, LV_TEXT_ALIGN_CENTER);
    mSlotRight  = makeLabel(mRoot, &poppins_regular_16, LV_TEXT_ALIGN_CENTER);
    mSlotBottom = makeLabel(mRoot, &poppins_semibold_20, LV_TEXT_ALIGN_CENTER);
    mSlotSub    = makeLabel(mRoot, &poppins_regular_14, LV_TEXT_ALIGN_CENTER);

    mModel.bind(this);
    render();
}

void FaceScreen::onStateChanged()
{
    render();
}

void FaceScreen::formatSlot(FaceConfig::SlotMetric metric, char* buf, size_t cap) const
{
    if (!buf || cap == 0) {
        return;
    }
    buf[0] = '\0';

    switch (metric) {
        case FaceConfig::SlotMetric::None:
            break;
        case FaceConfig::SlotMetric::Date: {
            const uint8_t wd = (mModel.wday() < 7) ? mModel.wday() : 0;
            const uint8_t mo = (mModel.mon() < 12) ? mModel.mon() : 0;
            if (mModel.monthFirst()) {
                std::snprintf(buf, cap, "%s %s %u", kDayNames[wd], kMonNames[mo],
                              static_cast<unsigned>(mModel.mday()));
            } else {
                std::snprintf(buf, cap, "%s %u %s", kDayNames[wd],
                              static_cast<unsigned>(mModel.mday()), kMonNames[mo]);
            }
            break;
        }
        case FaceConfig::SlotMetric::Steps:
            formatWithComma(mModel.steps(), buf, cap);
            break;
        case FaceConfig::SlotMetric::ActiveMin:
            std::snprintf(buf, cap, "%lu MIN",
                          static_cast<unsigned long>(mModel.activityMinutes()));
            break;
        case FaceConfig::SlotMetric::Hr:
            if (mModel.bpm() > 0 && mModel.config().hrEnabled) {
                std::snprintf(buf, cap, "%u BPM", static_cast<unsigned>(mModel.bpm()));
            } else {
                std::snprintf(buf, cap, "-- BPM");
            }
            break;
        case FaceConfig::SlotMetric::Battery:
            std::snprintf(buf, cap, "%u%%", static_cast<unsigned>(mModel.battery()));
            break;
        case FaceConfig::SlotMetric::DayProgress: {
            const uint32_t mins = static_cast<uint32_t>(mModel.hour()) * 60u + mModel.minute();
            const uint32_t pct  = (mins * 100u) / 1440u;
            std::snprintf(buf, cap, "DAY %u%%", static_cast<unsigned>(pct));
            break;
        }
    }
}

void FaceScreen::render()
{
    if (!mRoot) {
        return;
    }

    const FaceConfig::Config& cfg     = mModel.config();
    const bool                light   = FaceConfig::effectiveLightTheme(cfg, mModel.hour());
    const Palette             pal     = resolvePalette(cfg, mModel.hour(), light);

    const uint32_t bg        = light ? UnaKit::Theme::Light::Bg : UnaKit::Theme::Dark::Bg;
    const uint32_t fg        = light ? UnaKit::Theme::Light::TextPrimary : UnaKit::Theme::Dark::TextPrimary;
    const uint32_t muted     = light ? UnaKit::Theme::Light::TextMuted : UnaKit::Theme::Dark::TextMuted;
    const uint32_t track     = light ? UnaKit::Theme::Light::Track : UnaKit::Theme::Dark::Track;
    const uint32_t accent    = pal.primary;
    const uint32_t secondary = pal.secondary;

    lv_obj_set_style_bg_color(mRoot, lv_color_hex(bg), 0);
    lv_obj_set_style_bg_opa(mRoot, LV_OPA_COVER, 0);

    const bool isSundial = (cfg.style == FaceConfig::Style::Sundial);
    const bool isPeak    = (cfg.style == FaceConfig::Style::Peak);
    const bool isMinimal = (cfg.style == FaceConfig::Style::Minimal);
    const bool isTrail   = (cfg.style == FaceConfig::Style::Trail);
    const bool isAnalog  = (cfg.style == FaceConfig::Style::Analog);

    // Goal arcs progress (0..100)
    const int32_t stepPct = (mModel.stepsGoal() > 0)
                                ? static_cast<int32_t>((mModel.steps() * 100u) / mModel.stepsGoal())
                                : 0;
    const int32_t actPct  = (mModel.activityGoal() > 0)
                                ? static_cast<int32_t>((mModel.activityMinutes() * 100u) / mModel.activityGoal())
                                : 0;

    const bool    showArcs = !isMinimal;
    const int32_t arcSize  = isPeak ? 228 : 232;
    const int32_t arcWidth = isPeak ? 9 : 5;
    setHidden(mStepArc, !(showArcs && cfg.showStepArc));
    setHidden(mActivityArc, !(showArcs && cfg.showActivityArc));

    lv_obj_set_size(mStepArc, arcSize, arcSize);
    lv_obj_center(mStepArc);
    lv_obj_set_style_arc_width(mStepArc, arcWidth, LV_PART_MAIN);
    lv_obj_set_style_arc_width(mStepArc, arcWidth, LV_PART_INDICATOR);
    lv_arc_set_value(mStepArc, (stepPct > 100) ? 100 : stepPct);
    lv_obj_set_style_arc_color(mStepArc, lv_color_hex(track), LV_PART_MAIN);
    lv_obj_set_style_arc_color(mStepArc, lv_color_hex(accent), LV_PART_INDICATOR);

    lv_obj_set_size(mActivityArc, arcSize, arcSize);
    lv_obj_center(mActivityArc);
    lv_obj_set_style_arc_width(mActivityArc, arcWidth, LV_PART_MAIN);
    lv_obj_set_style_arc_width(mActivityArc, arcWidth, LV_PART_INDICATOR);
    lv_arc_set_value(mActivityArc, (actPct > 100) ? 100 : actPct);
    lv_obj_set_style_arc_color(mActivityArc, lv_color_hex(track), LV_PART_MAIN);
    lv_obj_set_style_arc_color(mActivityArc, lv_color_hex(secondary), LV_PART_INDICATOR);

    // Format clock time
    uint8_t dispHour = mModel.hour();
    const char* meridiem = "";
    if (mModel.is12h()) {
        meridiem = (dispHour >= 12) ? "PM" : "AM";
        dispHour = static_cast<uint8_t>(dispHour % 12);
        if (dispHour == 0) {
            dispHour = 12;
        }
    }
    char timeBuf[16];
    if (isPeak) {
        if (mModel.is12h()) {
            std::snprintf(timeBuf, sizeof(timeBuf), "%u%02u",
                          static_cast<unsigned>(dispHour), static_cast<unsigned>(mModel.minute()));
        } else {
            std::snprintf(timeBuf, sizeof(timeBuf), "%02u%02u",
                          static_cast<unsigned>(dispHour), static_cast<unsigned>(mModel.minute()));
        }
    } else if (mModel.is12h()) {
        std::snprintf(timeBuf, sizeof(timeBuf), "%u:%02u",
                      static_cast<unsigned>(dispHour), static_cast<unsigned>(mModel.minute()));
    } else {
        std::snprintf(timeBuf, sizeof(timeBuf), "%02u:%02u",
                      static_cast<unsigned>(dispHour), static_cast<unsigned>(mModel.minute()));
    }
    lv_label_set_text(mTimeLabel, timeBuf);
    lv_label_set_text(mMeridiemLabel, meridiem);
    lv_obj_set_style_text_color(mTimeLabel, lv_color_hex(fg), 0);
    lv_obj_set_style_text_color(mMeridiemLabel, lv_color_hex(muted), 0);

    // Format slot strings
    char topBuf[28];
    char leftBuf[28];
    char rightBuf[28];
    char botBuf[28];
    char subBuf[28];
    formatSlot(cfg.slotTop, topBuf, sizeof(topBuf));
    formatSlot(cfg.slotLeft, leftBuf, sizeof(leftBuf));
    formatSlot(cfg.slotRight, rightBuf, sizeof(rightBuf));
    formatSlot(cfg.slotBottom, botBuf, sizeof(botBuf));
    formatSlot(cfg.slotSub, subBuf, sizeof(subBuf));

    lv_label_set_text(mSlotTop, topBuf);
    lv_label_set_text(mSlotLeft, leftBuf);
    lv_label_set_text(mSlotRight, rightBuf);
    lv_label_set_text(mSlotBottom, botBuf);
    if (cfg.slotSub == FaceConfig::SlotMetric::None && cfg.cuckooChime) {
        lv_label_set_text(mSlotSub, "CUCKOO");
    } else {
        lv_label_set_text(mSlotSub, subBuf);
    }

    lv_obj_set_style_text_color(mSlotTop, lv_color_hex(muted), 0);
    lv_obj_set_style_text_color(mSlotLeft, lv_color_hex(fg), 0);
    lv_obj_set_style_text_color(mSlotRight, lv_color_hex(fg), 0);
    lv_obj_set_style_text_color(mSlotBottom, lv_color_hex(isPeak ? fg : accent), 0);
    lv_obj_set_style_text_color(mSlotSub, lv_color_hex(muted), 0);

    // Peak 4-segment battery bar & stacked dividers/dots
    const bool showBattBar = isPeak && (cfg.slotSub == FaceConfig::SlotMetric::Battery);
    const int  litSegs     = (mModel.battery() == 0)
                                 ? 0
                                 : ((mModel.battery() >= 76) ? 4
                                    : (mModel.battery() >= 51) ? 3
                                    : (mModel.battery() >= 26) ? 2 : 1);
    const uint32_t battOn  = (mModel.battery() <= 20)
                                 ? SDK::GUI::Color::RED
                                 : SDK::GUI::Color::GREEN;
    for (int i = 0; i < 4; ++i) {
        setHidden(mBattSegs[i], !showBattBar);
        if (showBattBar) {
            const int32_t xOff = -18 + i * 12;
            lv_obj_align(mBattSegs[i], LV_ALIGN_TOP_MID, xOff, 18);
            lv_obj_set_style_bg_color(mBattSegs[i],
                                      lv_color_hex((i < litSegs) ? battOn : track), 0);
            lv_obj_set_style_bg_opa(mBattSegs[i], LV_OPA_COVER, 0);
        }
    }
    auto applyPeakMarker = [&](FaceConfig::SlotMetric metric,
                               lv_obj_t*              dot,
                               lv_obj_t*              icon,
                               uint32_t               color,
                               int32_t                rowY) {
        const bool hasMetric = isPeak && (metric != FaceConfig::SlotMetric::None);
        const lv_image_dsc_t* dsc = hasMetric ? PeakIcons::iconForMetric(metric) : nullptr;
        const bool showIcon = hasMetric && cfg.peakIcons && (dsc != nullptr);
        const bool showDot  = hasMetric && !showIcon;

        setHidden(icon, !showIcon);
        setHidden(dot, !showDot);

        if (showIcon) {
            lv_image_set_src(icon, dsc);
            lv_obj_align(icon, LV_ALIGN_TOP_LEFT, 64, rowY + 3);
            lv_obj_set_style_image_recolor(icon, lv_color_hex(color), 0);
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        }
        if (showDot) {
            lv_obj_align(dot, LV_ALIGN_TOP_LEFT, 68, rowY + 7);
            lv_obj_set_style_bg_color(dot, lv_color_hex(color), 0);
            lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        }
    };

    applyPeakMarker(cfg.slotLeft, mPeakDot1, mPeakIcon1, accent, 127);
    applyPeakMarker(cfg.slotBottom, mPeakDot2, mPeakIcon2, secondary, 157);
    applyPeakMarker(cfg.slotRight, mPeakDot3, mPeakIcon3, accent, 187);

    setHidden(mPeakRule1, !isPeak);
    setHidden(mPeakRule2, !isPeak);
    if (isPeak) {
        lv_obj_set_style_bg_color(mPeakRule1, lv_color_hex(track), 0);
        lv_obj_set_style_bg_opa(mPeakRule1, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(mPeakRule2, lv_color_hex(track), 0);
        lv_obj_set_style_bg_opa(mPeakRule2, LV_OPA_COVER, 0);
    }

    const lv_text_align_t slotAlign = isPeak ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER;
    lv_obj_set_style_text_align(mSlotLeft, slotAlign, 0);
    lv_obj_set_style_text_align(mSlotBottom, slotAlign, 0);
    lv_obj_set_style_text_align(mSlotRight, slotAlign, 0);

    // Sundial solar arc & glowing sun dot (06:00 -> 20:00 daylight span)
    setHidden(mSunArc, !isSundial);
    setHidden(mSunDot, !isSundial);
    if (isSundial) {
        const float dayHour = static_cast<float>(mModel.hour()) +
                              static_cast<float>(mModel.minute()) / 60.0f;
        float t = (dayHour - 6.0f) / 14.0f;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        lv_arc_set_value(mSunArc, static_cast<int32_t>(t * 100.0f));
        lv_obj_set_style_arc_color(mSunArc, lv_color_hex(track), LV_PART_MAIN);
        lv_obj_set_style_arc_color(mSunArc, lv_color_hex(accent), LV_PART_INDICATOR);

        const float deg = 202.0f + t * 136.0f;
        const float rad = deg * (kPi / 180.0f);
        const int32_t sx = static_cast<int32_t>(kCenter + 97.5f * std::cos(rad));
        const int32_t sy = static_cast<int32_t>(kCenter + 97.5f * std::sin(rad));
        lv_obj_set_pos(mSunDot, sx - 6, sy - 6);
        lv_obj_set_style_bg_color(mSunDot, lv_color_hex(accent), 0);
        lv_obj_set_style_bg_opa(mSunDot, LV_OPA_COVER, 0);
    }

    // Analog dial ticks & hands
    for (int i = 0; i < 12; ++i) {
        setHidden(mTicks[i], !isAnalog);
        lv_obj_set_style_line_color(mTicks[i], lv_color_hex((i % 3 == 0) ? accent : muted), 0);
    }
    setHidden(mHourHand, !isAnalog);
    setHidden(mMinHand, !isAnalog);
    setHidden(mCenterHub, !isAnalog);
    if (isAnalog) {
        const float mFrac   = static_cast<float>(mModel.minute()) / 60.0f;
        const float hAngle  = (static_cast<float>(mModel.hour() % 12) + mFrac) * (kPi / 6.0f) - (kPi * 0.5f);
        const float mAngle  = mFrac * (2.0f * kPi) - (kPi * 0.5f);
        mHourPts[0] = { kCenter, kCenter };
        mHourPts[1] = {
            static_cast<lv_value_precise_t>(kCenter + 54.0f * std::cos(hAngle)),
            static_cast<lv_value_precise_t>(kCenter + 54.0f * std::sin(hAngle))
        };
        mMinPts[0] = { kCenter, kCenter };
        mMinPts[1] = {
            static_cast<lv_value_precise_t>(kCenter + 82.0f * std::cos(mAngle)),
            static_cast<lv_value_precise_t>(kCenter + 82.0f * std::sin(mAngle))
        };
        lv_line_set_points(mHourHand, mHourPts, 2);
        lv_line_set_points(mMinHand, mMinPts, 2);
        lv_obj_set_style_line_color(mHourHand, lv_color_hex(fg), 0);
        lv_obj_set_style_line_color(mMinHand, lv_color_hex(accent), 0);
        lv_obj_set_pos(mCenterHub, kCenter - 6, kCenter - 6);
        lv_obj_set_style_bg_color(mCenterHub, lv_color_hex(accent), 0);
        lv_obj_set_style_bg_opa(mCenterHub, LV_OPA_COVER, 0);
    }

    // Digital time & rules placement per style
    setHidden(mTimeLabel, isAnalog);
    setHidden(mMeridiemLabel, isAnalog || !mModel.is12h());
    setHidden(mRuleTop, !(isSundial || isTrail));
    setHidden(mRuleBottom, !(isSundial || isTrail));

    lv_obj_set_style_bg_color(mRuleTop, lv_color_hex(isTrail ? accent : track), 0);
    lv_obj_set_style_bg_opa(mRuleTop, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(mRuleBottom, lv_color_hex(isTrail ? accent : track), 0);
    lv_obj_set_style_bg_opa(mRuleBottom, LV_OPA_COVER, 0);

    if (isSundial) {
        lv_obj_set_width(mSlotTop, 140);
        lv_obj_align(mSlotTop, LV_ALIGN_TOP_MID, 0, 42);
        lv_obj_set_size(mRuleTop, 136, 1);
        lv_obj_align(mRuleTop, LV_ALIGN_TOP_MID, 0, 68);

        lv_obj_align(mTimeLabel, LV_ALIGN_CENTER, 0, -14);
        lv_obj_align(mMeridiemLabel, LV_ALIGN_CENTER, 0, 18);

        lv_obj_set_size(mRuleBottom, 160, 1);
        lv_obj_align(mRuleBottom, LV_ALIGN_TOP_MID, 0, 136);

        lv_obj_set_width(mSlotLeft, 78);
        lv_obj_align(mSlotLeft, LV_ALIGN_TOP_LEFT, 36, 146);
        lv_obj_set_width(mSlotRight, 78);
        lv_obj_align(mSlotRight, LV_ALIGN_TOP_RIGHT, -36, 146);

        lv_obj_set_width(mSlotBottom, 120);
        lv_obj_align(mSlotBottom, LV_ALIGN_TOP_MID, 0, 170);
        lv_obj_set_width(mSlotSub, 110);
        lv_obj_align(mSlotSub, LV_ALIGN_TOP_MID, 0, 198);

        setHidden(mSlotTop, cfg.slotTop == FaceConfig::SlotMetric::None);
        setHidden(mSlotLeft, cfg.slotLeft == FaceConfig::SlotMetric::None);
        setHidden(mSlotRight, cfg.slotRight == FaceConfig::SlotMetric::None);
        setHidden(mSlotBottom, cfg.slotBottom == FaceConfig::SlotMetric::None);
        setHidden(mSlotSub, cfg.slotSub == FaceConfig::SlotMetric::None && !cfg.cuckooChime);
    } else if (isPeak) {
        lv_obj_set_width(mSlotTop, 140);
        lv_obj_align(mSlotTop, LV_ALIGN_TOP_MID, 0, 36);
        lv_obj_align(mTimeLabel, LV_ALIGN_TOP_MID, 0, 54);
        lv_obj_align(mMeridiemLabel, LV_ALIGN_TOP_MID, 0, 108);
        setHidden(mMeridiemLabel, true);

        lv_obj_set_width(mSlotLeft, 106);
        lv_obj_align(mSlotLeft, LV_ALIGN_TOP_LEFT, 90, 127);

        lv_obj_align(mPeakRule1, LV_ALIGN_TOP_MID, 0, 152);

        lv_obj_set_width(mSlotBottom, 106);
        lv_obj_align(mSlotBottom, LV_ALIGN_TOP_LEFT, 90, 155);

        lv_obj_align(mPeakRule2, LV_ALIGN_TOP_MID, 0, 183);

        lv_obj_set_width(mSlotRight, 106);
        lv_obj_align(mSlotRight, LV_ALIGN_TOP_LEFT, 90, 187);

        lv_obj_set_width(mSlotSub, 100);
        lv_obj_align(mSlotSub, LV_ALIGN_TOP_MID, 0, 16);

        setHidden(mSlotTop, cfg.slotTop == FaceConfig::SlotMetric::None);
        setHidden(mSlotLeft, cfg.slotLeft == FaceConfig::SlotMetric::None);
        setHidden(mSlotBottom, cfg.slotBottom == FaceConfig::SlotMetric::None);
        setHidden(mSlotRight, cfg.slotRight == FaceConfig::SlotMetric::None);
        setHidden(mSlotSub, cfg.slotSub == FaceConfig::SlotMetric::None ||
                                cfg.slotSub == FaceConfig::SlotMetric::Battery);
    } else if (isMinimal) {
        lv_obj_set_width(mSlotTop, 140);
        lv_obj_align(mSlotTop, LV_ALIGN_TOP_MID, 0, 56);
        lv_obj_align(mTimeLabel, LV_ALIGN_CENTER, 0, -2);
        lv_obj_align(mMeridiemLabel, LV_ALIGN_CENTER, 0, 32);
        lv_obj_set_width(mSlotBottom, 140);
        lv_obj_align(mSlotBottom, LV_ALIGN_TOP_MID, 0, 162);

        setHidden(mSlotTop, cfg.slotTop == FaceConfig::SlotMetric::None);
        setHidden(mSlotLeft, true);
        setHidden(mSlotRight, true);
        setHidden(mSlotBottom, cfg.slotBottom == FaceConfig::SlotMetric::None);
        setHidden(mSlotSub, true);
    } else if (isTrail) {
        lv_obj_set_width(mSlotTop, 140);
        lv_obj_align(mSlotTop, LV_ALIGN_TOP_MID, 0, 34);
        lv_obj_set_size(mRuleTop, 164, 2);
        lv_obj_align(mRuleTop, LV_ALIGN_TOP_MID, 0, 62);

        lv_obj_align(mTimeLabel, LV_ALIGN_CENTER, 0, -14);
        lv_obj_align(mMeridiemLabel, LV_ALIGN_CENTER, 0, 18);

        lv_obj_set_size(mRuleBottom, 176, 2);
        lv_obj_align(mRuleBottom, LV_ALIGN_TOP_MID, 0, 136);

        lv_obj_set_width(mSlotLeft, 64);
        lv_obj_align(mSlotLeft, LV_ALIGN_TOP_LEFT, 22, 152);
        lv_obj_set_width(mSlotBottom, 88);
        lv_obj_align(mSlotBottom, LV_ALIGN_TOP_MID, 0, 150);
        lv_obj_set_width(mSlotRight, 64);
        lv_obj_align(mSlotRight, LV_ALIGN_TOP_RIGHT, -22, 152);
        lv_obj_set_width(mSlotSub, 120);
        lv_obj_align(mSlotSub, LV_ALIGN_TOP_MID, 0, 188);

        setHidden(mSlotTop, cfg.slotTop == FaceConfig::SlotMetric::None);
        setHidden(mSlotLeft, cfg.slotLeft == FaceConfig::SlotMetric::None);
        setHidden(mSlotRight, cfg.slotRight == FaceConfig::SlotMetric::None);
        setHidden(mSlotBottom, cfg.slotBottom == FaceConfig::SlotMetric::None);
        setHidden(mSlotSub, cfg.slotSub == FaceConfig::SlotMetric::None && !cfg.cuckooChime);
    } else {
        // Analog
        lv_obj_set_width(mSlotTop, 120);
        lv_obj_align(mSlotTop, LV_ALIGN_TOP_MID, 0, 52);
        lv_obj_set_width(mSlotLeft, 58);
        lv_obj_align(mSlotLeft, LV_ALIGN_LEFT_MID, 32, 0);
        lv_obj_set_width(mSlotRight, 58);
        lv_obj_align(mSlotRight, LV_ALIGN_RIGHT_MID, -32, 0);
        lv_obj_set_width(mSlotBottom, 100);
        lv_obj_align(mSlotBottom, LV_ALIGN_TOP_MID, 0, 160);
        lv_obj_set_width(mSlotSub, 90);
        lv_obj_align(mSlotSub, LV_ALIGN_TOP_MID, 0, 186);

        setHidden(mSlotTop, cfg.slotTop == FaceConfig::SlotMetric::None);
        setHidden(mSlotLeft, cfg.slotLeft == FaceConfig::SlotMetric::None);
        setHidden(mSlotRight, cfg.slotRight == FaceConfig::SlotMetric::None);
        setHidden(mSlotBottom, cfg.slotBottom == FaceConfig::SlotMetric::None);
        setHidden(mSlotSub, cfg.slotSub == FaceConfig::SlotMetric::None && !cfg.cuckooChime);
    }
}
