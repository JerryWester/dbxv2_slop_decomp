#pragma once
#include "XG/Api.h"

namespace XG {

// All components are in the range 0..1.
XGCORE_API void HSV2RGB(float& r, float& g, float& b, float h, float s, float v);
// Black gets saturation 1, not 0.
XGCORE_API void RGB2HSV(float& h, float& s, float& v, float r, float g, float b);

}  // namespace XG
