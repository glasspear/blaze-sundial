#pragma once

#include <cstddef>

#include "SDK/AppConfig/AppConfig.hpp"

namespace SundialConfig
{

inline constexpr const char* kFileName = "app_config.json";

extern const SDK::AppConfig::Field kFields[];
extern const size_t                kFieldCount;

} // namespace SundialConfig
