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
#include "Game/Battle/BattleAI.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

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

// Frees the behavior when the order is over.
// Gives up the behavior; the memory is marked when it was an attack, a combo or
// number 7.
inline int AiBehaviorControl::Finish(BattleAIMemory& memory) {
    if (memory.m_owner != nullptr) {
        BattleAI* ai = reinterpret_cast<BattleAI*>(memory.m_owner->m_bad_status.m_hook1f0);
        if (ai != nullptr) ai->ClearUnk2B0();
    }
    if (m_behavior == nullptr) return 0;
    int id = m_behavior->GetId();
    if (id == 0 || id == 1 || id == 7) {
        memory.m_unkc8 = 1;
        memory.m_unkd0 = 1;
    }
    if (m_behavior != nullptr) {
        delete m_behavior;
        m_behavior = nullptr;
    }
    return 0;
}

int AiBehaviorControl::Update(Fix16 seconds, BattleAIMemory& memory) {
    int created = m_created;
    m_created = 0;
    int result = IAiBehavior::RESULT_NONE;
    switch (memory.m_order) {
        case 0:
            break;
        case 3:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
            result = Run(seconds, memory);
            if (result != IAiBehavior::RESULT_NONE && result != IAiBehavior::RESULT_ABORT) return 1;
            break;
        case 29:
            result = Run(seconds, memory);
            if (result == IAiBehavior::RESULT_7) return result;
            break;
        case 5:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 96:
            if (memory.m_time60.value < memory.m_time64.value) {
                result = Run(seconds, memory);
                if (result == IAiBehavior::RESULT_6) return result;
            }
            break;
        case 103:
            if (memory.m_time60.value < memory.m_time64.value) {
                result = Run(seconds, memory);
                if (result == IAiBehavior::RESULT_NONE) return 0;
                if (result != IAiBehavior::RESULT_ABORT) return 1;
            }
            break;
        default:
            if (memory.m_time60.value >= memory.m_time64.value) break;
            // fall through
        case 121:
            result = Run(seconds, memory);
            break;
    }
    if (result != IAiBehavior::RESULT_NONE && result != IAiBehavior::RESULT_ABORT) return 1;
    if (result == IAiBehavior::RESULT_NONE && (created || memory.Func7D040())) return 1;
    return Finish(memory);
}

int AiBehaviorControl::Run(Fix16 seconds, BattleAIMemory& memory) {
    if (m_behavior == nullptr) return IAiBehavior::RESULT_NONE;
    Mob* owner = memory.m_owner;
    if (owner != nullptr && owner->GetLevel() == 0xcc && !memory.m_queue1d8.m_unk34) return IAiBehavior::RESULT_RUNNING;
    switch (m_behavior->Update(seconds, memory)) {
        case IAiBehavior::RESULT_UNTIL_IDLE:
            if (memory.m_time60.value != 0 && Func867C0(memory.m_owner)) return IAiBehavior::RESULT_NONE;
            memory.m_time60 += seconds;
            return IAiBehavior::RESULT_RUNNING;
        case IAiBehavior::RESULT_RUNNING:
            memory.m_time60 += seconds;
            return IAiBehavior::RESULT_RUNNING;
        case IAiBehavior::RESULT_UNTIL_IDLE_CLEAR:
            if (memory.m_time60.value != 0 && Func867C0(memory.m_owner)) {
                Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
                if (command != nullptr) command->ClearInputRing();
                return IAiBehavior::RESULT_NONE;
            }
            memory.m_time60 += seconds;
            return IAiBehavior::RESULT_RUNNING;
        case IAiBehavior::RESULT_4:
            return IAiBehavior::RESULT_NONE;
        case IAiBehavior::RESULT_6:
            memory.m_time60 += seconds;
            return IAiBehavior::RESULT_6;
        case IAiBehavior::RESULT_ABORT:
            return IAiBehavior::RESULT_ABORT;
        case IAiBehavior::RESULT_7:
            return IAiBehavior::RESULT_7;
    }
    return IAiBehavior::RESULT_NONE;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
