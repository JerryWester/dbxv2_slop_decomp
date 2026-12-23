#pragma once
#include "Game/Common/EgcDefaultConverter.h"
#include "Game/Common/CharaCustomDefault.h"

namespace XG { namespace Game { namespace Common {
// Observed 0x78-byte table row. Each value goes into the field of
// PscSpec with the same name; the pairs are the values at level 1 and 99.
struct CharaCustomSpecEntry {
    int id;
    float health[2], ki[2];
    float kiGain;
    float stamina[2];
    float staminaRecovery, staminaRecovery2, staminaRecovery3, staminaAttack, staminaDefence;
    float speed70, speed74, speed78, speed7c;
    float basicAttack[2], basicKiBlast[2], strikeAttack[2], kiBlastAttack[2];
    float basicDefence, basicKiBlastDefence, strikeDefence, kiBlastDefence, valuec4;
};
static_assert(sizeof(CharaCustomSpecEntry) == 0x78, "native row stride");
static_assert(offsetof(CharaCustomSpecEntry, speed70) == 0x34 &&
              offsetof(CharaCustomSpecEntry, basicAttack) == 0x44 &&
              offsetof(CharaCustomSpecEntry, valuec4) == 0x74, "native input offsets");

class CharaCustomSpec : public EgcDefaultConverter {
public:
    CharaCustomSpec();
    ~CharaCustomSpec() override;
    // Updates only the observed payload fields of an existing PSC record.
    // Negative or absent ids leave it unchanged. Names are inferred.
    void Apply(PscSpec* output, int id, int level) const;
};
static_assert(sizeof(CharaCustomSpec) == 0x10, "embedded subobject extent");
}}}
