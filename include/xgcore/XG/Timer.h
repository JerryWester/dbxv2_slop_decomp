#pragma once
// XG::Timer: frame timer of the application framework (IFramework::DoGetTimer).
#include "XG/Api.h"

namespace XG {

class XGCORE_API Timer {
public:
    void Reset();
    void Start();
    void Stop();
    void Update();
    float GetElapsedTime() const;  // seconds since the last frame
    float GetTotalTime() const;
};

}  // namespace XG
