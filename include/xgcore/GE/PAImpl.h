#pragma once
// For xgcore only. The DLL has NotifySyncFrame on its own (0x1800e4660) and
// expanded in EngineImpl::SyncFrame (0x1800e9130, from 0x1800e93e5).
#include "GE/PA.h"

namespace XG {
namespace GE {
namespace PA {

extern IListener* s_listener;  // dat_1805d2d70

inline void NotifySyncFrame(float a, float b, float c, int d) {
    if (s_listener) s_listener->OnSyncFrame(a, b, c, d);
}

}  // namespace PA
}  // namespace GE
}  // namespace XG
