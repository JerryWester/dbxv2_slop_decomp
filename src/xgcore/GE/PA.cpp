#include "GE/PAImpl.h"

namespace XG {
namespace GE {
namespace PA {

IListener* s_listener;

void SetListener(IListener* listener) { s_listener = listener; }

void NotifyPreMix(const Mixer& mixer) {
    if (s_listener) s_listener->OnPreMix(mixer);
}

void NotifyPostMix(const Mixer& mixer) {
    if (s_listener) s_listener->OnPostMix(mixer);
}

}  // namespace PA
}  // namespace GE
}  // namespace XG
