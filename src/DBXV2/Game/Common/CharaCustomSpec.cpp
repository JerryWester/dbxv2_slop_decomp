#include "Game/Common/CharaCustomSpec.h"
#include "XG/Heap.h"
#include <algorithm>

namespace XG { namespace Game { namespace Common {
CharaCustomSpec::CharaCustomSpec() {}
inline CharaCustomSpec::~CharaCustomSpec() {}
namespace {
inline float scaledValue(float minimum, float maximum, int level) {
    maximum = (std::max)(minimum, maximum);
    float fraction = 0.0f;
    if (level != 1) fraction = (std::min)(static_cast<float>(level - 1), 98.0f) * (1.0f / 98.0f);
    return (maximum - minimum) * fraction + minimum;
}
}
void CharaCustomSpec::Apply(PscSpec* output, int id, int level) const {
    if (id < 0) return;
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomSpecEntry* entry = static_cast<const CharaCustomSpecEntry*>(
            GetData2D(sizeof(CharaCustomSpecEntry), i, 0));
        if (entry == nullptr || id != entry->id) continue;
        level = (std::max)(level, 1);
        output->health = scaledValue(entry->health[0], entry->health[1], level);
        output->ki = scaledValue(entry->ki[0], entry->ki[1], level);
        output->kiGain = entry->kiGain;
        output->stamina = scaledValue(entry->stamina[0], entry->stamina[1], level);
        output->staminaRecovery = entry->staminaRecovery;
        output->staminaRecovery2 = entry->staminaRecovery2;
        output->staminaRecovery3 = entry->staminaRecovery3;
        output->staminaAttack = entry->staminaAttack;
        output->staminaDefence = entry->staminaDefence;
        output->speed70 = entry->speed70;
        output->speed74 = entry->speed74;
        output->speed78 = entry->speed78;
        output->speed7c = entry->speed7c;
        output->basicAttack = scaledValue(entry->basicAttack[0], entry->basicAttack[1], level);
        output->basicKiBlast = scaledValue(entry->basicKiBlast[0], entry->basicKiBlast[1], level);
        output->strikeAttack = scaledValue(entry->strikeAttack[0], entry->strikeAttack[1], level);
        output->kiBlastAttack = scaledValue(entry->kiBlastAttack[0], entry->kiBlastAttack[1], level);
        output->basicDefence = entry->basicDefence;
        output->basicKiBlastDefence = entry->basicKiBlastDefence;
        output->strikeDefence = entry->strikeDefence;
        output->kiBlastDefence = entry->kiBlastDefence;
        output->valuec4 = entry->valuec4;
        break;
    }
}
}}}
