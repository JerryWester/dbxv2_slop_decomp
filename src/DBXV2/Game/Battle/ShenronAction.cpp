#include "Game/Battle/ShenronAction.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronAction::ShenronAction(int unk3f8)
    : m_subject3f0(nullptr),
      m_unk3f8(unk3f8),
      m_state3fc(0),
      m_unk400(0) {
    m_subject3f0 = new (nullptr, -1, nullptr) ShenronActionSubject();
}

ShenronAction::~ShenronAction() {
    if (m_subject3f0 != nullptr) {
        delete m_subject3f0;
        m_subject3f0 = nullptr;
    }
}

void ShenronAction::vf45() {
    m_state3fc = 0;
    vf00();
    ShenronActionCommand cmd;
    cmd.m_type00 = 1;
    m_subject3f0->Notify(cmd);
}

int ShenronAction::vf44() {
    m_state3fc = 1;
    ShenronActionCommand cmd;
    cmd.m_type00 = 0;
    m_subject3f0->Notify(cmd);
    return 1;
}

unsigned short ShenronAction::GetActionId(unsigned short offset) const {
    return static_cast<unsigned short>(1500 + offset);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
