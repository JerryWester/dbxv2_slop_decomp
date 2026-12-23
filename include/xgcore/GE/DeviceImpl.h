#pragma once
// Members of DeviceBase that the game expands in other units, for xgcore only
// (EmMeshGroup::DrawMesh, 0x1800328c0). The class still exports them.
#include "GE/Device.h"

namespace XG {
namespace GE {

inline void DeviceBase::SetVertexShaderConstantFloatPointer(unsigned int reg, const float* data, unsigned int count) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (0x30 << 16) | 3;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    cmd[2] = reinterpret_cast<unsigned long long>(data);
}

}  // namespace GE
}  // namespace XG
