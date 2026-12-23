#include "Game/Menu/OggyBase.h"
#include "Game/Menu/TalkWin.h"
#include "Game/Lobby/CLobbyScript.h"
#include "Eva/EmDrawContext.h"
#include "XG/OggyManager.h"

// Out of line in retail: the destructor of the wide strings (0x140049330).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template void list<pair<const string, int>>::clear() noexcept;  // sub_1402472c0
}

namespace XG {
namespace Game {
namespace Lobby {

CLobbyScript::CLobbyScript() {
    m_unk130 = nullptr;
    m_menu_d0 = nullptr;
    m_talk_window_d8 = nullptr;
    m_data_mgr = nullptr;
    m_unk1c0 = nullptr;
    for (int i = 0; i < 6; ++i) {
        m_unk770[i] = nullptr;
    }
    m_unk7e0 = nullptr;
    Finalize();
}

// Not exact: this and the data manager are in each other's register.
CLobbyScript::~CLobbyScript() {
    if (m_script_id >= 0) {
        LobbyScriptDataMgrRef* mgr = m_data_mgr;
        if (mgr != nullptr) {
            std::unordered_map<int, LobbyScriptRefEntry>& ref_map = mgr->GetRefMap();
            mgr->m_monitor.Lock();
            int key = m_script_id;
            std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map.find(key);
            if (it != ref_map.end()) {
                --it->second.ref_count;
                if (it->second.ref_count <= 0) {
                    ref_map.erase(it);
                }
            }
            mgr->m_monitor.Unlock();
        }
    }
    Finalize();
}

void CLobbyScript::vf01(Eva::EmDrawContext* ctx) {
    if (Menu::TalkWin* window = m_talk_window_d8) {
        window->DrawSprites(ctx);
        sub_140790710()->BeginDraw(ctx->GetGeDevice());
        window->DrawMessage(ctx);
        sub_140790710()->SetDevice(ctx->GetGeDevice());
    }
    if (Menu::OggyBase* menu = m_menu_d0) {
        sub_140790710()->BeginDraw(ctx->GetGeDevice());
        menu->vf11(ctx);
        sub_140790710()->SetDevice(ctx->GetGeDevice());
    }
}

// Gives the data of the script back; returns 0 without a manager or as long as the data is not loaded.
int CLobbyScript::ReleaseData() {
    LobbyScriptDataMgrRef* mgr = m_data_mgr;
    if (mgr != nullptr) {
        std::unordered_map<int, LobbyScriptRefEntry>& ref_map = mgr->GetRefMap();
        MonitorLock lock(mgr->m_monitor);
        int key = m_script_id;
        std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map.find(key);
        if (it == ref_map.end()) {
            m_script_id = -1;
            m_unk7ec = -1;
            return 1;
        }
        if (it->second.is_loaded != 0) {
            --it->second.ref_count;
            if (it->second.ref_count <= 0) {
                ref_map.erase(it);
            }
            m_script_id = -1;
            m_unk7ec = -1;
            return 1;
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
