#include "Game/Event/WaitInstall.h"

namespace XG {
namespace Game {
namespace Event {

IPhase* WaitInstall::Create(int mode) {
    return XG_NEW WaitInstall();
}

void WaitInstall::Finish() {
    m_menu->Finish();
}

int WaitInstall::IsFinished() {
    return m_menu->IsFinished();
}

void WaitInstall::Start() {
    m_menu->Start();
}

int WaitInstall::GetNextPhase() {
    return 3;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
