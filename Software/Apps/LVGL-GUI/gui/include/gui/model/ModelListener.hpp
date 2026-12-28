#pragma once

#include <cstdint>

#include "FaceConfig.hpp"

class ModelListener
{
public:
    virtual ~ModelListener() = default;

    virtual void onStateChanged() {}
};
