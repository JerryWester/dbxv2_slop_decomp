#include "XG/Heap.h"
#include "Game/Menu/ServerSelectUI.h"
#include <cstddef>

// Both are shared out of line in retail.
extern template std::vector<XG::Game::Menu::ServerSelectItem>::vector(
    const std::vector<XG::Game::Menu::ServerSelectItem>&);
extern template void std::vector<XG::Game::Menu::ServerSelectItem>::_Tidy();

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d580(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_14066dbd0(OggyBase* self);

// Movie slots.
enum {
    kSlotServerCount = 0,
    kSlotServers = 1,  // two per server
    kSlotSelected = 0x11,
    kSlotAccepted = 0x12,
};

extern const char* g_server_select_files[2];  // dat_1414bd610: SERVERSELE.iggy, .iggytex

ServerSelectUI::ServerSelectUI(std::vector<ServerSelectItem> servers, int current, int selected)
    : OggyBaseSe(2, 19), m_servers(servers), m_current(current), m_decided(-1), m_selected(selected),
      m_dialog(nullptr) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_server_select_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/title_menu_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    if (m_selected < 0) {
        m_selected = m_current;
    }
    if (m_selected < 0) {
        m_selected = 0;
    }
}

inline ServerSelectUI::~ServerSelectUI() {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_ui40 != nullptr) {
        sub_14066dbd0(this);
    }
    OggyBase::vf04();
}

void ServerSelectUI::vf14(const OggyEventPrefix* event) {
    sub_14066d850(this, 0);
    m_decided = static_cast<int>(event->first_number);
    if (m_current >= 0 && m_current != m_decided) {
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        CmnDialog* dialog = XG_NEW CmnDialog();
        m_dialog = dialog;
        dialog->Open(2, sub_14066d170(this, L"TTL_DLG_20_008", 0, 0), 0, nullptr, nullptr, 0, -1, -1);
    } else {
        m_current = m_decided;
        sub_14066d830(this, 4, 1);
        sub_1402c82a0(this, kSlotAccepted, 1);
    }
}

void ServerSelectUI::vf11(Eva::EmDrawContext* ctx) {
    if (m_ui40 != nullptr) {
        OggyBase::vf11(ctx);
        if (m_dialog != nullptr) {
            m_dialog->vf11(ctx);
        }
    }
}

int ServerSelectUI::GetSelected() const {
    if (m_decided >= 0) {
        return m_decided;
    }
    if (m_selected >= 0) {
        return m_selected;
    }
    return m_current;
}

void ServerSelectUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        sub_1402c82a0(this, kSlotServerCount, static_cast<int>(m_servers.size()));
        for (int i = 0; i < m_servers.size(); ++i) {
            sub_1402c82a0(this, kSlotServers + i * 2, m_servers[i].first);
            sub_1402c82a0(this, kSlotServers + i * 2 + 1, m_servers[i].second);
        }
        sub_1402c82a0(this, kSlotSelected, m_selected < 0 ? 0 : m_selected);
    }
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (sub_14066d5a0(m_dialog)) {
            const bool accepted = sub_14066d580(m_dialog) != 0;
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
            if (accepted) {
                m_current = m_decided;
                sub_14066d830(this, 4, 1);
                sub_1402c82a0(this, kSlotAccepted, 1);
            } else {
                sub_14066d850(this, 1);
                sub_1402c82a0(this, kSlotAccepted, 0);
            }
        }
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
