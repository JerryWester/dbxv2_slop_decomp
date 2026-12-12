#include "GE/PA.h"

namespace XG {
namespace GE {
namespace PA {

static IListener* s_listener;  // dat_1805d2d70

void SetListener(IListener* listener) { s_listener = listener; }

void NotifySyncFrame(float a, float b, float c, int d) {
    if (s_listener) s_listener->OnSyncFrame(a, b, c, d);
}

void NotifyPreMix(const Mixer& mixer) {
    if (s_listener) s_listener->OnPreMix(mixer);
}

void NotifyPostMix(const Mixer& mixer) {
    if (s_listener) s_listener->OnPostMix(mixer);
}

}  // namespace PA
}  // namespace GE
}  // namespace XG
