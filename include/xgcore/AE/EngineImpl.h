#pragma once
// Expanded by the game in FrameworkCore::vf04 (0x1800c0650), for xgcore only.
// The DLL still exports it.
#include "AE/Engine.h"

namespace XG {
namespace AE {

inline void Finalize() {
    if (s_engine) {
        s_engine->Finalize();
        if (s_engine) delete s_engine;
        s_engine = nullptr;
    }
}

}  // namespace AE
}  // namespace XG
