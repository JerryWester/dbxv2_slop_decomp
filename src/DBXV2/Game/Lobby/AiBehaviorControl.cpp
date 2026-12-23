#include "XG/HeapManager.h"
#include "XG/Heap.h"
#include "Game/Lobby/AIBehaviorAction.h"
#include "Game/Lobby/AIBehaviorFw.h"
#include "Game/Lobby/AIBehaviorMove.h"
#include "Game/Lobby/AIBehaviorNpcMove.h"
#include "Game/Lobby/AIBehaviorRun.h"
#include "Game/Lobby/CharaAi.h"

namespace XG {
namespace Game {
namespace Lobby {

AiBehaviorControl::AiBehaviorControl() : m_behavior(nullptr), m_unk08(0), m_kind(KIND_NONE) {}

AiBehaviorControl::~AiBehaviorControl() {
    if (m_behavior != nullptr) {
        delete m_behavior;
        m_behavior = nullptr;
    }
    m_kind = KIND_NONE;
}

void AiBehaviorControl::Change(int kind, int result) {
    if (m_kind == kind && result != AiConst::BEHAVIOR_FINISHED) {
        return;
    }
    IAiBehavior* behavior = nullptr;
    switch (kind) {
    case KIND_FW:
        behavior = XG_NEW AIBehaviorFw;
        break;
    case KIND_MOVE:
        behavior = XG_NEW AIBehaviorMove;
        break;
    case KIND_ACTION:
        behavior = XG_NEW AIBehaviorAction;
        break;
    case KIND_RUN:
        behavior = XG_NEW AIBehaviorRun;
        break;
    case KIND_NPC_MOVE:
        behavior = XG_NEW AIBehaviorNpcMove;
        break;
    }
    if (behavior != nullptr) {
        m_unk08 = 1;
        delete m_behavior;
        m_behavior = behavior;
        m_kind = kind;
    }
}

int AiBehaviorControl::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (m_behavior != nullptr && chara != nullptr) {
        return m_behavior->Update(elapsed, order, chara);
    }
    return -1;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
