#include "XG/Heap.h"
#include "Game/Menu/DArtOptionMenu.h"
#include "Game/Menu/DArtBookResource.h"
#include "Game/Menu/DArtOptionUI.h"
#include <utility>

namespace XG { namespace Game { namespace Menu {
int sub_1406195a0();  // cancel
int sub_1406195d0();  // decide
int sub_1406196d0();  // GUESS: down, from its use
int sub_140619a90();  // GUESS: up, from its use

namespace {

const wchar_t* const s_item_texts[] = {
    L"DAB_MENU_03", L"DAB_MENU_04", L"DAB_HED_BGM", L"DAB_MENU_01", L"DAB_MENU_02",
};

enum { kGuideMenu = 0x68 };

}  // namespace

DArtOptionMenu::DArtOptionMenu(DArtOptionUI* option, std::vector<Entry> entries)
    : OggyBaseSe(0, 10), m_option240(option), m_index260(0) {
    m_entries248 = std::move(entries);
    m_option240->Build(0);
    m_option240->InitMenuButton(static_cast<unsigned int>(m_entries248.size()));
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    for (unsigned int i = 0; i < m_entries248.size(); ++i) {
        const wchar_t* key = s_item_texts[m_entries248[i].item];
        m_option240->AddMenuButton(i, message->ResolveTextW(key, 0), m_entries248[i].is_enabled);
    }
    SetState(&DArtOptionMenu::StateStart);
}

DArtOptionMenu::~DArtOptionMenu() {
    m_option240->ClearMenuButton();
    m_option240->Release();
    m_entries248.clear();
}

int DArtOptionMenu::GetDecidedItem() {
    if (GetMenuFlag2()) {
        return m_entries248[m_index260].item;
    }
    return -1;
}

void DArtOptionMenu::StateStart() {
    if (GetPrevCount() == 0) {
        m_option240->FadeStart();
        m_option240->SetGuide(kGuideMenu, 0, 0);
        m_option240->Start();
        PlayIndexedMenuSound(5);
    }
    if (m_option240->IsStarted()) {
        SetState(&DArtOptionMenu::StateSelect);
    }
}

void DArtOptionMenu::StateSelect() {
    int is_decided = 0;
    if (sub_1406195d0()) {
        m_index260 = m_option240->MenuPushDecide();
        const int is_enabled = m_entries248[m_index260].is_enabled;
        PlayIndexedMenuSound(!is_enabled ? 2 : 0);
        is_decided = is_enabled != 0;
        if (!is_enabled) {
            return;
        }
    } else if (sub_1406195a0()) {
        PlayIndexedMenuSound(1);
    } else {
        if (sub_1406196d0()) {
            m_option240->MenuPushDown();
            PlayIndexedMenuSound(3);
        } else if (sub_140619a90()) {
            m_option240->MenuPushUp();
            PlayIndexedMenuSound(3);
        }
        return;
    }
    SetMenuFlagMask(4, is_decided);
    SetState(&DArtOptionMenu::StateEnd);
}

void DArtOptionMenu::StateEnd() {
    if (GetPrevCount() == 0) {
        m_option240->End();
        m_option240->FadeEnd();
        m_option240->SetGuide(0, 0, 0);
    }
    if (m_option240->IsEnded()) {
        SetMenuFlagMask(1, 1);
        SetState(nullptr);
    }
}
}}}  // namespace XG::Game::Menu
