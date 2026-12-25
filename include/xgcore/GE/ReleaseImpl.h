#pragma once
// Expanded by the game in FrameworkCore::vf04 (0x1800c0650), for xgcore only.
// The DLL still exports them.
#include "GE/EngineImpl.h"

namespace XG {
namespace GE {

inline void DeviceBase::Release() {
    if (m_priority) {
        delete m_priority;
        m_priority = nullptr;
    }
}

inline void SharedCmdUnit::Release() {
    delete m_unit;
    m_unit = nullptr;
}

inline void Finalize() {
    if (Engine::s_instance) {
        static_cast<EngineImpl*>(Engine::s_instance)->Finalize();
        delete Engine::s_instance;
        Engine::s_instance = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
