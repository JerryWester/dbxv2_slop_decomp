#include "Game/Common/Chara.h"

namespace XG {
namespace Game {
namespace Common {

Chara::~Chara() {
    if (m_color_fade_engine != nullptr) {
        void* engine = m_color_fade_engine;
        m_unk30->RemoveColorFade(engine);
        XG::Eva::IEmColorFadeEngineHolder::GetInstance()->DestroyEngine(m_color_fade_engine);
        m_color_fade_engine = nullptr;
    }

    if (m_obj48 != nullptr) {
        delete m_obj48;
        m_obj48 = nullptr;
    }
    if (m_obj50 != nullptr) {
        delete m_obj50;
        m_obj50 = nullptr;
    }

    for (int i = 0; i < 0x63; ++i) {
        if (m_arr58[i] != nullptr) {
            delete m_arr58[i];
            m_arr58[i] = nullptr;
        }
    }

    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            delete m_arr3c0[i];
            m_arr3c0[i] = nullptr;
        }
    }

    for (unsigned int i = 0; i < 2; ++i) {
        if (m_arr798[i] != nullptr) {
            delete m_arr798[i];
            m_arr798[i] = nullptr;
        }
    }

    if (m_world778 != nullptr) {
        m_world778->m_monitor.Lock();
    }

    std::list<CharaListEntry570>::iterator end = m_list570.end();
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin();
         it != end; ++it) {
        if (it->id.IsValid() && m_world778 != nullptr) {
            m_world778->Func86F0(it->id, 1);
            m_world778->Func8560(it->id, 1);
        }
    }
    m_list570.clear();

    if (m_world778 != nullptr) {
        m_world778->m_monitor.Unlock();
    }

    if (m_buf658 != nullptr) {
        delete[] m_buf658;
        m_buf658 = nullptr;
    }
    if (m_buf660 != nullptr) {
        delete[] m_buf660;
        m_buf660 = nullptr;
    }

    m_unk30->Release();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
