#include "Game/Lobby/CLobbyScript.h"
#include "Eva/EmDrawContext.h"

namespace {
// Non-owning ABI view of the lazily created resource manager: only the
// device begin/end slots (36/37) are observed here.
struct LobbyResManagerABI;
struct LobbyResManagerVTableABI {
    void* unreviewed_slots[36];
    void (*begin)(LobbyResManagerABI* manager, XG::GE::DeviceWin32Dx11* device);
    void (*end)(LobbyResManagerABI* manager, XG::GE::DeviceWin32Dx11* device);
};
struct LobbyResManagerABI {
    const LobbyResManagerVTableABI* table;
};
}  // namespace

extern "C" void* sub_140790710();

// Strings are released through the shared out-of-line destructors
// (sub_140041a50, sub_140049330).
namespace std {
extern template basic_string<char>::~basic_string();
extern template basic_string<wchar_t>::~basic_string();
extern template void list<pair<const string, int>>::clear() noexcept;  // sub_1402472c0
}

namespace XG {
namespace Game {
namespace Lobby {

CLobbyScript::CLobbyScript() {
    m_unk130 = nullptr;
    m_drawable_d0 = nullptr;
    m_ui_d8 = nullptr;
    m_data_mgr = nullptr;
    m_unk1c0 = nullptr;
    for (int i = 0; i < 6; ++i) {
        m_unk770[i] = nullptr;
    }
    m_unk7e0 = nullptr;
    Finalize();
}

CLobbyScript::~CLobbyScript() {
    if (m_script_id >= 0) {
        LobbyScriptDataMgrRef* mgr = m_data_mgr;
        if (mgr != nullptr) {
            std::unordered_map<int, LobbyScriptRefEntry>* ref_map = mgr->GetRefMap();
            mgr->m_monitor.Lock();
            int key = m_script_id;
            std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map->find(key);
            if (it != ref_map->end()) {
                --it->second.ref_count;
                if (it->second.ref_count <= 0) {
                    ref_map->erase(it);
                }
            }
            mgr->m_monitor.Unlock();
        }
    }
    Finalize();
}

// GUESS: names; implementations external.
void sub_1405f7010(LobbyScriptUiD8* ui);
void sub_1405f6ff0(LobbyScriptUiD8* ui, Eva::EmDrawContext* ctx);

// NON_MATCHING: same structure and calls; retail keeps ctx in rbp and the UI
// pointer in r14 where this build swaps them (#563).
void CLobbyScript::vf01(Eva::EmDrawContext* ctx) {
    if (LobbyScriptUiD8* ui = m_ui_d8) {
        sub_1405f7010(ui);
        auto* manager = static_cast<LobbyResManagerABI*>(sub_140790710());
        manager->table->begin(manager, ctx->GetGeDevice());
        sub_1405f6ff0(ui, ctx);
        manager = static_cast<LobbyResManagerABI*>(sub_140790710());
        manager->table->end(manager, ctx->GetGeDevice());
    }
    if (LobbyScriptDrawableD0* drawable = m_drawable_d0) {
        auto* manager = static_cast<LobbyResManagerABI*>(sub_140790710());
        manager->table->begin(manager, ctx->GetGeDevice());
        drawable->table->draw(drawable, ctx);
        manager = static_cast<LobbyResManagerABI*>(sub_140790710());
        manager->table->end(manager, ctx->GetGeDevice());
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
