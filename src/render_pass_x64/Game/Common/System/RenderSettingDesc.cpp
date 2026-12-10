#include "Game/Common/System/RenderSettings.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

int RenderSettingDesc::GetDoFQuality(int quality) const {
    switch (unk18) {
    case 0: return -1;
    case 1: goto reduced;
    case 2: return quality;
    default: goto reduced;
    }
reduced:
    return quality / 4;
}

int RenderSettingDesc::GetGlareQuality() const { return unk14 * 3; }

float RenderSettingDesc::GetMapLODMul() const {
    // RenderSettings accepts LOD values 0..3; the last value is the original lookup result.
    static const float multipliers[] = {0.5f, 1.0f, 2.0f, 1000.0f};
    return multipliers[unk04];
}

static_assert(sizeof(RenderSettingDesc) == 0x48, "Retail render descriptor layout");

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
