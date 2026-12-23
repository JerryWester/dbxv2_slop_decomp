#include "XG/Heap.h"
#include "Game/Menu/DArtMovieSearchMenu.h"
#include "Game/Menu/DArtBookResource.h"
#include "Game/Menu/DArtIllustSearch.h"
#include "Game/Menu/DArtOptionUI.h"
#include "Game/Sound/Handle.h"
#include <algorithm>
#include <string>

namespace XG { namespace Game {
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);
}
namespace Menu {
int sub_1406195a0();  // cancel
int sub_1406195d0();  // decide
int sub_1406196d0();  // GUESS: down, from its use
int sub_140619880();  // GUESS: left, from its use
int sub_1406199d0();  // GUESS: right, from its use
int sub_140619a90();  // GUESS: up, from its use
int sub_140619ac0();  // GUESS: the button that resets the search
void sub_140363bf0(void* handle);                    // releases a sound
std::wstring sub_1402aad60(const std::string& text);  // converts to wide characters

enum { kVisibleRows = 10, kGuideReset = 0xe6, kGuideSelect = 0xe7 };

DArtMovieSearchMenu::DArtMovieSearchMenu(DArtSearchSystem* search, DArtOptionUI* option)
    : OggyBaseSe(2, 10), m_search240(search), m_option248(option), m_sound278(nullptr) {
    SetState(&DArtMovieSearchMenu::StateLoad);
}

inline DArtMovieSearchMenu::~DArtMovieSearchMenu() {
    sub_140363bf0(m_sound278);
}

const wchar_t* DArtMovieSearchMenu::GetGroupText(int index) {
    if (index >= m_groups250.size()) {
        return nullptr;
    }
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    const std::string key(m_groups250[index].name);
    return message->ResolveTextW(sub_1402aad60(key).c_str(), 0);
}

void DArtMovieSearchMenu::StateEnd() {
    if (GetPrevCount() == 0) {
        m_option248->FadeEnd();
        m_option248->End();
        m_option248->SetGuide(0, 0, 0);
        const int is_changed = GetMenuFlag2();
        const int select = is_changed ? -1 : m_option248->SearchGetSelectIndex();
        const int start = is_changed ? -1 : m_option248->SearchGetStartIndex();
        m_search240->SetCursor(select, start);
    }
    if (m_option248->IsEnded()) {
        SetMenuFlagMask(1, 1);
        SetState(nullptr);
    }
}

void DArtMovieSearchMenu::StateLoad() {
    if (!m_option248->vf07()) return;
    m_option248->Build(3);
    m_sound278 = Sound::CreateHandle(0, 0);
    m_selected268.clear();
    m_groups250.clear();
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    m_option248->SearchSetSearchText(message->ResolveTextW(L"DAB_SEARCH_00", 0), L"", L"", L"");

    DArtBookResource* resource = DArtBookResource::GetInstancePtr();
    const void* movies = resource->GetData(DArtBookResource::kMovieDefine);
    const void* sort = resource->GetData(DArtBookResource::kSortGroup);
    if (movies == nullptr || sort == nullptr) return;
    {
        DABookNameDefine names;
        names.SetData(const_cast<void*>(movies), "DID");
        names.GetNames(1, &m_groups250);

        std::vector<int> selected;
        for (auto it = m_groups250.begin(); it != m_groups250.end(); ++it) {
            const int id = it->id;
            const int is_selected = m_search240->vf03(id);
            m_selected268.insert(std::make_pair(id, is_selected));
            if (is_selected) {
                selected.push_back(id);
            }
        }
        // The selected groups go to the front, in their order.
        if (selected.size() > 0) {
            for (auto id = selected.end(); id != selected.begin();) {
                --id;
                auto it = std::find_if(m_groups250.begin(), m_groups250.end(),
                                       [&](const DABookName& row) { return row.id == *id; });
                if (it != m_groups250.end()) {
                    std::rotate(m_groups250.begin(), it, it + 1);
                }
            }
        }
    }
    m_option248->SearchSetItemNum(static_cast<int>(m_groups250.size()));
    const int select = m_search240->GetSelectIndex();
    const int start = m_search240->GetStartIndex();
    m_option248->SearchSetSelect(select, start);
    m_option248->SearchInitList();
    UpdateGuide();
    UpdateList();
    SetState(&DArtMovieSearchMenu::StateStart);
}

void DArtMovieSearchMenu::StateReset() {
    if (GetPrevCount() == 0) {
        const Common::Message::File* message =
            DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
        const wchar_t* text = message->ResolveTextW(L"DAB_DLG_SEARCH_01", 0);
        m_option248->OpenDialog(2, text, 0, nullptr, nullptr, 1);
    }
    if (m_option248->IsDialogSuspended()) {
        SetState(&DArtMovieSearchMenu::StateSelect);
    }
    if (m_option248->GetDialogFlag2() && m_search240 != nullptr) {
        m_search240->vf15(0, 0);
        for (unsigned int i = 0; i < kVisibleRows; ++i) {
            m_option248->SearchSetCheck(i, 0);
        }
        SetState(&DArtMovieSearchMenu::StateSelect);
    }
}

void DArtMovieSearchMenu::StateSelect() {
    if (m_search240 == nullptr) return;
    int is_closed = 0;
    int is_changed = 0;
    const int select = m_option248->SearchGetSelectIndex();
    if (sub_140619ac0()) {
        for (const DABookName& row : m_groups250) {
            if (m_search240->vf03(row.id)) {
                SetState(&DArtMovieSearchMenu::StateReset);
                break;
            }
        }
    } else if (sub_1406195d0()) {
        const int button = m_option248->SearchGetButtonIndex();
        const int id = m_groups250[select].id;
        const int status = m_search240->vf04(id);
        if (status == 2) {
            PlayIndexedMenuSound(status);
            return;
        }
        const int is_selected = m_search240->vf03(id);
        m_search240->vf14(id);
        m_option248->SearchSetCheck(button, is_selected == 0);
        m_sound278->PlayCue(is_selected == 0 ? 9 : 1, 0, 0, 0, 0);
    } else if (sub_1406195a0()) {
        const unsigned int count = m_search240->vf07();
        for (unsigned int i = 0; i < count; ++i) {
            if (m_search240->vf03(i)) {
                is_closed = 1;
                break;
            }
        }
        m_search240->vf01(is_closed);
        for (auto it = m_groups250.begin(); it != m_groups250.end(); ++it) {
            const int id = it->id;
            const int is_selected = m_search240->vf03(id);
            if (is_selected != m_selected268[id]) {
                is_changed = 1;
                break;
            }
        }
        is_closed = 1;
        PlayIndexedMenuSound(0);
    } else if (sub_1406196d0()) {
        m_option248->SearchPushDown();
        PlayIndexedMenuSound(3);
    } else if (sub_140619a90()) {
        m_option248->SearchPushUp();
        PlayIndexedMenuSound(3);
    } else if (sub_140619880()) {
        if (m_option248->SearchGetSelectIndex() > 0) {
            PlayIndexedMenuSound(3);
        }
        m_option248->SearchPushLeft();
    } else if (sub_1406199d0()) {
        m_option248->SearchPushRight();
        if (select < static_cast<int>(m_groups250.size()) - 1) {
            PlayIndexedMenuSound(3);
        }
        m_option248->SearchGetSelectIndex();
    }
    UpdateGuide();
    UpdateList();
    if (is_closed) {
        SetMenuFlagMask(4, is_changed);
        SetState(&DArtMovieSearchMenu::StateEnd);
    }
}

void DArtMovieSearchMenu::StateStart() {
    if (GetPrevCount() == 0) {
        m_option248->FadeStart();
        m_option248->Start();
    }
    if (m_option248->IsStarted()) {
        SetState(&DArtMovieSearchMenu::StateSelect);
    }
}

void DArtMovieSearchMenu::UpdateList() {
    const int start = m_option248->SearchIsRequestList();
    if (start >= 0) {
        const int count = std::min<unsigned int>(static_cast<int>(m_groups250.size()) - start, kVisibleRows);
        for (int i = 0; i < count; ++i) {
            const int id = m_groups250[start + i].id;
            m_option248->SearchSetItemData(i, GetGroupText(i + start), m_search240->vf03(id), m_search240->vf04(id));
        }
    }
}

void DArtMovieSearchMenu::UpdateGuide() {
    for (const DABookName& row : m_groups250) {
        if (m_search240->vf03(row.id)) {
            m_option248->SetGuide(kGuideReset, 0, 0);
            return;
        }
    }
    m_option248->SetGuide(kGuideSelect, 0, 0);
}
}}}  // namespace XG::Game::Menu
