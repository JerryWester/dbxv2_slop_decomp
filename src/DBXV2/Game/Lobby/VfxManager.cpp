#include "Game/Lobby/VfxManager.h"

namespace XG {
namespace Game {
namespace Lobby {

VfxManager::VfxManager() {
    // Both subsystems register themselves in their globals from their constructors.
    XG_NEW VfxSystem1();
    m_vec38.clear();
    m_vec50.clear();
    XG_NEW VfxSystem2();
}

VfxManager::~VfxManager() {
    std::vector<VfxEntry*>::iterator it = m_vec98.begin();
    std::vector<VfxEntry*>::iterator end = m_vec98.end();
    for (; it != end; ++it) {
        VfxEntry* p = *it;
        g_vfx_sys1->Unregister(p);
        p->m_unk08 = 0;
        p->m_unk0c = -1;
        p->m_unk10 = nullptr;
        p->m_unk60 = 1;
        const XG::Eva::EmMatrix& id = XG::Eva::EmMathConst::mIdentity;
        p->m_mat20.Row(0) = id.Row(0);
        p->m_mat20.Row(1) = id.Row(1);
        p->m_mat20.Row(2) = id.Row(2);
        p->m_mat20.Row(3) = id.Row(3);
    }

    m_mutex.Lock();

    for (std::vector<unsigned char*>::iterator it = m_vec38.begin(); it != m_vec38.end();) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_vec38.erase(it);
    }
    ClearVec8(m_vec38);

    for (std::vector<unsigned char*>::iterator it = m_vec50.begin(); it != m_vec50.end();) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_vec50.erase(it);
    }
    ClearVec8(m_vec50);

    m_mutex.Unlock();

    for (unsigned int i = 0; i < m_vec98.size(); ++i) {
        if (m_vec98[i] != nullptr) {
            delete m_vec98[i];
            m_vec98[i] = nullptr;
        }
    }
    std::vector<VfxEntry*>().swap(m_vec98);

    g_vfx_sys1->Func39D0(-1);
    g_vfx_sys2->FuncC2F0();
    g_vfx_sys1->Func49A0();
    g_vfx_sys2->FuncC3F0();

    delete g_vfx_sys1;
    delete g_vfx_sys2;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
