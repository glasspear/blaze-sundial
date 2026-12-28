#include "AppConfigFields.hpp"

namespace SundialConfig
{

using SDK::AppConfig;

// Keep the literal config filename here so validate_app_config.py --check-bounds verifies it.
[[maybe_unused]] static constexpr const char* kConfigFileLiteral = "app_config.json";

const AppConfig::Field kFields[] = {
    AppConfig::stringField("faceStyle", "sundial", 4, 10),
    AppConfig::boolField("lightTheme", false),
    AppConfig::boolField("solarPalette", false),
    AppConfig::boolField("autoTheme", false),
    AppConfig::boolField("peakIcons", true),
    AppConfig::boolField("cuckooChime", false),
    AppConfig::intField("cuckooStartHour", 8, 0, 23),
    AppConfig::intField("cuckooEndHour", 21, 0, 23),
};

const size_t kFieldCount = sizeof(kFields) / sizeof(kFields[0]);

} // namespace SundialConfig
