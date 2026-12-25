#pragma once
// Expanded by the game in the application framework, for xgcore only. The DLL
// still exports both functions.
#include "AE/Engine.h"

namespace XG {
namespace AE {

// The class of the engine is private to Engine.cpp; the device is its first member.
inline IXAudio2* getXAudio2() {
    return s_engine ? *reinterpret_cast<IXAudio2**>(reinterpret_cast<char*>(s_engine) + 8) : nullptr;
}

inline void Finalize() {
    if (s_engine) {
        s_engine->Finalize();
        if (s_engine) delete s_engine;
        s_engine = nullptr;
    }
}

}  // namespace AE
}  // namespace XG
