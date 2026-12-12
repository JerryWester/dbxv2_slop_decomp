#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

// Abstract interface; the six remaining slots are pure virtual and unnamed.
class XGCORE_API Mixer {
public:
    virtual ~Mixer() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
};

// Notifications from the engine to one listener installed by the application.
namespace PA {

class IListener {
public:
    virtual ~IListener() {}  // GUESS: slot 0 is never called here
    // GUESS: parameter meanings
    virtual void OnSyncFrame(float a, float b, float c, int d) = 0;  // [1]
    virtual void OnPreMix(const Mixer& mixer) = 0;                   // [2]
    virtual void OnPostMix(const Mixer& mixer) = 0;                  // [3]
};

XGCORE_API void SetListener(IListener* listener);
XGCORE_API void NotifySyncFrame(float a, float b, float c, int d);
XGCORE_API void NotifyPreMix(const Mixer& mixer);
XGCORE_API void NotifyPostMix(const Mixer& mixer);

}  // namespace PA
}  // namespace GE
}  // namespace XG
