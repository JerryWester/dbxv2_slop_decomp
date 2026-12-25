#pragma once
// Device commands that the game expands in FrameworkCore::vf06 (0x1800c0b30),
// for xgcore only. The class still exports them.
#include "GE/Device.h"

namespace XG {
namespace GE {

// The slots of CmdUnit have two sets of names (see GE/Resource.h).
#ifdef XG_GE_CMDUNIT_EXPORT_NAMES
inline void addNewTag(CmdUnit* unit, unsigned int priority) { unit->AddNewTag(priority); }
inline unsigned long long* reserveCommand(CmdUnit* unit, unsigned __int64 qwords, unsigned int align) {
    return unit->ReserveCommand(qwords, align);
}
#else
inline void addNewTag(CmdUnit* unit, unsigned int priority) { unit->SetPriority(priority); }
inline unsigned long long* reserveCommand(CmdUnit* unit, unsigned __int64 qwords, unsigned int align) {
    return unit->Allocate(qwords, align);
}
#endif

inline unsigned long long floatArg(float f) {
    CommandArg arg;
    arg.f = f;
    return arg.u64;
}

inline ErrorCode DeviceBase::Begin(unsigned int priority) {
    if (!m_command_list) return static_cast<ErrorCode>(-3);
    m_priority->value = 0;
    m_priority->value = priority;
    addNewTag(m_command_list, m_priority->value);
    return static_cast<ErrorCode>(0);
}

inline ErrorCode DeviceBase::End() {
    CmdUnit* unit = m_command_list;
    if (!unit) return static_cast<ErrorCode>(-3);
    reserveCommand(unit, 1, 8)[0] = 0x01 << 16;
    return static_cast<ErrorCode>(0);
}

inline void DeviceBase::ResetSurface(unsigned int flags) {
    unsigned long long* cmd = reserveCommand(m_command_list, 2, 8);
    cmd[0] = (0x07 << 16) | 2;
    cmd[1] = flags;
}

inline void DeviceBase::SetViewport(unsigned int x, unsigned int y, unsigned int width, unsigned int height, float min_z,
                             float max_z) {
    unsigned long long* cmd = reserveCommand(m_command_list, 5, 8);
    cmd[0] = (0x0e << 16) | 5;
    cmd[1] = (x << 16) | static_cast<unsigned long long>(y);
    cmd[2] = (width << 16) | static_cast<unsigned long long>(height);
    cmd[3] = floatArg(min_z);
    cmd[4] = floatArg(max_z);
}

}  // namespace GE
}  // namespace XG
