#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

CharaPet::~CharaPet() {
    ReleasePart1(1);
    ReleasePart2(1);
    ReleasePart3(1);
    ReleasePart4(1);

    PetSoundMgr* mgr = g_pet_sound_mgr;
    if (m_idx28 != -1) {
        mgr->Stop(0, m_vec2d0[m_idx28]->id, true);
        m_idx28 = -1;
    }
    if (m_idx24 != -1) {
        mgr->Stop(0, m_vec2d0[m_idx24]->id, true);
    }
    m_idx24 = -1;

    if (m_owner10->m_unk39c == 0) {
        int arg = 0;
        CLobbyNetControl::GetInstance()->FuncE4E0(&arg);
    }

    m_vec288.clear();
    m_vec2a0.clear();
    m_vec2b8.clear();
    m_vec2d0.clear();

    Finalize();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
