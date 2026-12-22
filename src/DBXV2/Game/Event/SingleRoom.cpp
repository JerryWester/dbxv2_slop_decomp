#include "Game/Event/SingleRoom.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_1402c7560(OggyBase* self, int index, int value);
}

namespace Event {

extern Lobby::LobbyCharaTable* g_141568240;

IPhase* SingleRoom::Create(int mode) {
    return XG_NEW SingleRoom();
}

// The phase ends once the loading screen is gone or suspended.
int SingleRoom::IsFinished() {
    if (m_finished == 0) {
        return 0;
    }
    if (m_load != nullptr && !m_load->IsSuspended()) {
        m_load->Menu::Load::vf21();
        return 0;
    }
    return 1;
}

void SingleRoom::Start() {
    m_load = XG_NEW Menu::LoadNormal(0);
    Menu::sub_1402c7560(m_load, 0x17, 1);
    SetProc(&SingleRoom::ProcStart);
}

void SingleRoom::Update() {
    float delta = Common::GetFrameDelta();
    if (m_load != nullptr) {
        m_load->vf09(delta);
    }
    Exec(0);
    m_time += delta;
}

// Replaces the entry with this number in the shared character table.
void SingleRoom::SetCharacter(int id, const Lobby::LobbyCharaEntry* entry) {
    Lobby::LobbyCharaTable* table = g_141568240;
    if (table != nullptr) {
        table->Register(id);
        Lobby::LobbyCharaEntry* added = table->AddEntry();
        *added = *entry;
        added->m_id = id;
        table->Set(added, id);
    }
}

int SingleRoom::GetNextPhase() {
    return 6;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
