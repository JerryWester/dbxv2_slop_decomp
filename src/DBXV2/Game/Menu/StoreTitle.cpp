#include "XG/Heap.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/StoreTitle.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(StoreTitle, m_members1f0) == 0x1f0, "UI member handles");
static_assert(offsetof(StoreTitle, m_mode220) == 0x220, "mode");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c7810(Common::OggyBase* self);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);

extern const char* g_store_title_members[6];  // dat_1414bd650: "MenuStart", ...

StoreTitle::StoreTitle(int mode) : OggyBaseSe(2, 1) {
    m_mode220 = mode;
    vf03();
    for (int i = 0; i < 6; ++i) {
        m_members1f0[i] = 0;
    }
    sub_1402c8040(this, 0, "data/ui/iggy/STORETITLE.iggy", 1, 0);
    sub_1402c8040(this, 1, "data/ui/iggy/STORETITLE.iggytex", 1, 1);
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_title_text", 1);
    OggyBase::vf05();
}

void StoreTitle::Open() {
    sub_1402c7810(this);
    for (int i = 0; i < 6; ++i) {
        m_members1f0[i] = 0;
    }
    vf08(1, -1, -1);
    const char* const* name = g_store_title_members;
    std::uintptr_t* member = m_members1f0;
    for (std::size_t remaining = 6; remaining != 0; --remaining, ++name, ++member) {
        *member = m_ui40->interface->lookup(m_ui40, *name);
    }
}

void StoreTitle::Close() {
    sub_14066d830(this, 2, 1);
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_members1f0[1], nullptr, 0, nullptr);
    }
}

// GUESS: name. The 32-byte UI value IsEnded receives; only the number at
// +0x10 is read (through OggyDataValues).
struct UiResult {
    int type;
    int unknown04;
    int unknown08;
    int unknown0c;
    double number;
    void* unknown18;
};
static_assert(sizeof(UiResult) == 0x20, "UI value size");

int StoreTitle::IsEnded() {
    if (m_ui40 == nullptr) {
        return 0;
    }
    UiResult result = {};
    if (!m_ui40->interface->set_member(m_ui40, m_members1f0[4], &result, 0, nullptr)) {
        return 1;
    }
    OggyDataValues values(1);
    values.SetValue(0, &result);
    return values.IsNonzero(0);
}

void StoreTitle::SetText(int member, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetWideString(0, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[member], nullptr, values.GetCount(), values.GetData());
    }
}

void StoreTitle::Start() {
    const wchar_t* text;
    if (m_mode220 == 2) {
        text = sub_14066d170(this, L"HED_STP_00_000", 0, 0);
    } else {
        text = sub_14066d170(this, L"HED_SHP_10_000", 0, 0);
    }
    SetText(2, text);
    {
        OggyDataValues values(1);
        values.SetInt64(0, m_mode220);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[5], nullptr, values.GetCount(), values.GetData());
    }
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_members1f0[0], nullptr, 0, nullptr);
    }
}
}}}  // namespace XG::Game::Menu
