#pragma once
#include "XG/Api.h"

namespace XG {
// Exported counter and frequency used to form millisecond procedure clocks.
XGCORE_API unsigned __int64 GetTimeBaseCount();
XGCORE_API unsigned __int64 GetTimeBaseFrequency();
}  // namespace XG
