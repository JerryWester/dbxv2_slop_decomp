#include "XG/Heap.h"
#include "Game/Battle/IAiBehavior.h"

#include "Game/Battle/AIBehaviorAttack.h"
#include "Game/Battle/AIBehaviorCellMax.h"
#include "Game/Battle/AIBehaviorCommonCombo.h"
#include "Game/Battle/AIBehaviorFootwork.h"
#include "Game/Battle/AIBehaviorGrateApe.h"
#include "Game/Battle/AIBehaviorMove.h"
#include "Game/Battle/AIBehaviorQuest.h"
#include "Game/Battle/AIBehaviorSpecial.h"

namespace XG {
namespace Game {
namespace Battle {

AiBehaviorControl::AiBehaviorControl() : m_behavior(nullptr), m_created(0) {}

AiBehaviorControl::~AiBehaviorControl() {
    if (m_behavior != nullptr) {
        delete m_behavior;
        m_behavior = nullptr;
    }
}

void AiBehaviorControl::Create(int kind, int combo) {
    IAiBehavior* behavior = nullptr;
    switch (kind) {
        case KIND_ATTACK:
            behavior = XG_NEW AIBehaviorAttack();
            break;
        case KIND_COMMON_COMBO:
            behavior = XG_NEW AIBehaviorCommonCombo(combo);
            break;
        case KIND_MOVE:
            behavior = XG_NEW AIBehaviorMove();
            break;
        case KIND_FOOTWORK:
            behavior = XG_NEW AIBehaviorFootwork();
            break;
        case KIND_GRATE_APE:
            behavior = XG_NEW AIBehaviorGrateApe();
            break;
        case KIND_QUEST:
            behavior = XG_NEW AIBehaviorQuest();
            break;
        case KIND_SPECIAL:
            behavior = XG_NEW AIBehaviorSpecial();
            break;
        case KIND_CELL_MAX:
            behavior = XG_NEW AIBehaviorCellMax();
            break;
    }
    if (behavior != nullptr) {
        m_created = 1;
        delete m_behavior;
        m_behavior = behavior;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
