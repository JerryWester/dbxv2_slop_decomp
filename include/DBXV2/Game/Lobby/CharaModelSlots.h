#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Common {
class IChara;
}

namespace Lobby {

// The slots of Common::IChara whose arguments its header does not give.
struct CharaModelSlots {
    void* m_unk000[47];
    void (*vf47)(Common::IChara* model, void* value);
    void* m_unk180[8];
    int (*vf56)(Common::IChara* model);
    void* m_unk1c8[76];
    void (*vf133)(Common::IChara* model, int arg1, const int* arg2);
    void* m_unk430[17];
    void (*vf151)(Common::IChara* model, const char* node, const Eva::EmVector* scale);
};
static inline const CharaModelSlots* GetSlots(Common::IChara* model) {
    return *reinterpret_cast<const CharaModelSlots**>(model);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
