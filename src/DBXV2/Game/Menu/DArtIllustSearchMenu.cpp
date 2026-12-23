#include "XG/Heap.h"
#include "Game/Menu/DArtIllustSearchMenu.h"
#include "Game/Menu/DArtBookResource.h"
#include "Game/Menu/DArtIllustSearch.h"
#include "Game/Menu/DArtOptionUI.h"
#include "Game/Sound/Handle.h"
#include <algorithm>
#include <string>
#include <unordered_map>

// Out of line in retail.
namespace std {
extern template basic_string<char>::basic_string(const char*);  // 0x14013c5c0
}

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

enum { kVisibleRows = 10, kVisibleEntries = 5, kGuideReset = 0xe6, kGuideSelect = 0xe7 };

inline DArtIllustSearchDetailMenu::DArtIllustSearchDetailMenu(DArtSearchSystem* search, DArtOptionUI* option,
                                                              std::vector<DABookName> names, int group,
                                                              Sound::Handle* sound)
    : OggyBaseSe(0, 10), m_search240(search), m_option248(option), m_names250(std::move(names)), m_group268(group),
      m_cursor26c(0), m_sound270(sound) {
    SetState(&DArtIllustSearchDetailMenu::StateLoad);
}

inline DArtIllustSearchDetailMenu::~DArtIllustSearchDetailMenu() {
    m_option248->DetailSearchInitList(0);
}

void DArtIllustSearchDetailMenu::vf09(float elapsed) {
    Update();
}

void DArtIllustSearchDetailMenu::vf12() {
    SetState(nullptr);
}

const wchar_t* DArtIllustSearchDetailMenu::GetEntryText(unsigned int index) {
    if (index >= static_cast<unsigned int>(m_names250.size())) {
        return nullptr;
    }
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    const std::wstring key = sub_1402aad60(m_names250[index].name);
    return message->ResolveTextW(key.c_str(), 0);
}

void DArtIllustSearchDetailMenu::StateEnd() {
    if (GetPrevCount() == 0) {
        m_option248->DetailSearchEnd();
    }
    if (m_option248->DetailSearchIsEnded()) {
        SetMenuFlagMask(1, 1);
        SetState(nullptr);
    }
}

void DArtIllustSearchDetailMenu::StateLoad() {
    if (!m_option248->vf07()) return;
    unsigned int count = static_cast<unsigned int>(m_names250.size());
    m_option248->DetailSearchInitList(count);
    if (count > kVisibleEntries) count = kVisibleEntries;
    for (unsigned int i = 0; i < count; ++i) {
        const int is_selected = m_search240->vf06((m_names250.begin() + i)->id);
        m_option248->DetailSearchAddItem(i, GetEntryText(i), is_selected);
    }
    SetState(&DArtIllustSearchDetailMenu::StateStart);
}

void DArtIllustSearchDetailMenu::StateStart() {
    if (GetPrevCount() == 0) {
        m_option248->DetailSearchStart();
    }
    if (m_option248->DetailSearchIsStarted()) {
        SetState(&DArtIllustSearchDetailMenu::StateSelect);
    }
}

inline void DArtIllustSearchDetailMenu::UncheckAll() {
    if (m_search240 == nullptr) return;
    unsigned int count = static_cast<unsigned int>(m_names250.size());
    for (unsigned int i = 0; i < count; ++i) {
        m_search240->vf10(m_group268, i, 0);
    }
    if (count > kVisibleEntries) count = kVisibleEntries;
    for (unsigned int i = 0; i < count; ++i) {
        m_option248->DetailSearchSetCheck(i, 0);
    }
}

void DArtIllustSearchDetailMenu::StateSelect() {
    if (m_search240 == nullptr) return;
    int is_closed = 0;
    if (sub_1406195d0()) {
        m_cursor26c = m_option248->DetailSearchPushDecide();
        m_search240->vf12(m_names250[m_cursor26c].id);
        const int is_selected = m_search240->vf06(m_names250[m_cursor26c].id);
        m_sound270->PlayCue(is_selected ? 9 : 1, 0, 0, 0, 0);
    } else if (sub_1406195a0()) {
        is_closed = 1;
        PlayIndexedMenuSound(0);
    } else if (sub_140619ac0()) {
        if (m_search240->vf03(m_group268)) {
            UncheckAll();
            PlayIndexedMenuSound(1);
        }
    } else if (sub_1406196d0()) {
        m_option248->DetailSearchPushDown();
        PlayIndexedMenuSound(3);
    } else if (sub_140619a90()) {
        m_option248->DetailSearchPushUp();
        PlayIndexedMenuSound(3);
    } else if (sub_140619880()) {
        if (m_cursor26c > 0) {
            PlayIndexedMenuSound(3);
        }
        m_cursor26c = m_option248->DetailSearchPushLeft();
    } else if (sub_1406199d0()) {
        if (m_cursor26c < static_cast<unsigned int>(m_names250.size()) - 1) {
            PlayIndexedMenuSound(3);
        }
        m_cursor26c = m_option248->DetailSearchPushRight();
    }
    const int start = m_option248->DetailSearchIsRequestList();
    if (start >= 0) {
        int count = static_cast<int>(m_names250.size()) - start;
        if (static_cast<unsigned int>(count) > kVisibleEntries) count = kVisibleEntries;
        for (int i = 0; i < count; ++i) {
            const unsigned int index = start + i;
            const int is_selected = m_search240->vf06(m_names250[index].id);
            m_option248->DetailSearchAddItem(i, GetEntryText(index), is_selected);
        }
    }
    m_option248->SetGuide(m_search240->vf03(m_group268) ? kGuideReset : kGuideSelect, 0, 0);
    if (is_closed) {
        SetState(&DArtIllustSearchDetailMenu::StateEnd);
    }
}

DArtIllustSearchMenu::DArtIllustSearchMenu(DArtSearchSystem* search, DArtOptionUI* option)
    : OggyBaseSe(2, 10), m_search240(search), m_detail248(nullptr), m_option250(option), m_sound290(nullptr) {
    SetState(&DArtIllustSearchMenu::StateLoad);
}

inline DArtIllustSearchMenu::~DArtIllustSearchMenu() {
    sub_140363bf0(m_sound290);
    if (m_detail248 != nullptr) {
        delete m_detail248;
        m_detail248 = nullptr;
    }
}

void DArtIllustSearchMenu::vf12() {
    SetState(nullptr);
}

void DArtIllustSearchMenu::vf09(float elapsed) {
    if (m_detail248 != nullptr) {
        m_detail248->vf09(elapsed);
    }
    Update();
}

int DArtIllustSearchMenu::IsChanged() {
    int is_changed = 0;
    for (auto it = m_groups258.begin(); it != m_groups258.end(); ++it) {
        const int id = it->id;
        const int is_selected = m_search240->vf03(id);
        if (is_selected != m_selected280[id][0]) {
            is_changed = 1;
        }
        const unsigned int count = static_cast<unsigned int>(m_entries270[id].size());
        for (unsigned int i = 0; i < count; ++i) {
            const int is_entry_selected = m_search240->vf06(m_entries270[id][i].id);
            if (is_entry_selected != m_selected280[id][i + 1]) {
                is_changed = 1;
            }
        }
        if (is_changed) break;
    }
    return is_changed;
}

const wchar_t* DArtIllustSearchMenu::GetGroupText(int index) {
    if (index >= m_groups258.size()) {
        return nullptr;
    }
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    return message->ResolveTextW(sub_1402aad60(m_groups258[index].name).c_str(), 0);
}

void DArtIllustSearchMenu::StateDetail() {
    if (GetPrevCount() == 0) {
        const int id = m_groups258[m_option250->SearchGetSelectIndex()].id;
        m_detail248 = new (nullptr, -1, nullptr)
            DArtIllustSearchDetailMenu(m_search240, m_option250, m_entries270[id], id, m_sound290);
    }
    if (m_detail248 != nullptr && (m_detail248->GetMenuFlag1() || m_detail248->IsSuspended()) &&
        m_search240 != nullptr) {
        const int button = m_option250->SearchGetButtonIndex();
        const int id = m_groups258[m_option250->SearchGetSelectIndex()].id;
        const int is_selected = m_search240->vf03(id);
        m_option250->SearchSetGroupStatus(button, m_search240->vf04(id));
        m_option250->SearchSetCheck(button, is_selected);
        if (m_detail248 != nullptr) {
            delete m_detail248;
            m_detail248 = nullptr;
        }
        SetState(&DArtIllustSearchMenu::StateSelect);
    }
}

void DArtIllustSearchMenu::StateEnd() {
    if (GetPrevCount() == 0) {
        m_option250->FadeEnd();
        m_option250->End();
        m_option250->SetGuide(0, 0, 0);
        const int is_changed = GetMenuFlag2();
        const int select = is_changed ? -1 : m_option250->SearchGetSelectIndex();
        const int start = is_changed ? -1 : m_option250->SearchGetStartIndex();
        m_search240->SetCursor(select, start);
    }
    if (m_option250->IsEnded() && (m_detail248 == nullptr || m_option250->DetailSearchIsEnded())) {
        SetMenuFlagMask(1, 1);
        SetState(nullptr);
    }
}

void DArtIllustSearchMenu::StateLoad() {
    if (!m_option250->vf07()) return;
    m_option250->Build(3);
    m_sound290 = Sound::CreateHandle(0, 0);
    m_selected280.clear();
    m_groups258.clear();
    m_entries270.clear();
    const Common::Message::File* message =
        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
    m_option250->SearchSetSearchText(message->ResolveTextW(L"DAB_SEARCH_00", 0),
                                     message->ResolveTextW(L"DAB_SEARCH_04", 0),
                                     message->ResolveTextW(L"DAB_SEARCH_02", 0),
                                     message->ResolveTextW(L"DAB_SEARCH_01", 0));

    DArtBookResource* resource = DArtBookResource::GetInstancePtr();
    const void* define = resource->GetData(DArtBookResource::kIllustDefine);
    const void* sort_group = resource->GetData(DArtBookResource::kSortGroup);
    const void* sort_chara = resource->GetData(DArtBookResource::kSortChara);
    const void* group = resource->GetData(DArtBookResource::kIllustGroup);
    if (define == nullptr || sort_group == nullptr || group == nullptr || sort_chara == nullptr) return;
    {
        DABookNameDefine names;
        std::vector<DABookName> group_names;
        names.SetData(const_cast<void*>(define), "DID");
        names.GetNames(1, &group_names);
        std::vector<DABookName> entry_names;
        names.SetData(const_cast<void*>(define), "DID");
        names.GetNames(0, &entry_names);

        std::vector<const DABookSortRecord*> group_order;
        DABookSortData group_sort;
        group_sort.SetData(const_cast<void*>(sort_group), "DSS");
        group_sort.GetOrder(&group_order);
        std::vector<const DABookSortRecord*> entry_order;
        DABookSortData entry_sort;
        entry_sort.SetData(const_cast<void*>(sort_chara), "DSS");
        entry_sort.GetOrder(&entry_order);

        DABookIllustGroupData group_data;
        group_data.SetData(const_cast<void*>(group), "DIG");
        std::vector<DABookGroup> groups;
        group_data.GetGroups(&groups);

        std::vector<int> selected;
        std::unordered_map<int, int> positions;
        for (int i = 0; i < entry_order.size(); ++i) {
            positions[(*(entry_order.begin() + i))->id] = i;
        }
        auto it = group_order.begin();
        while (it != group_order.end()) {
            const int id = (*it)->id;
            const int is_selected = m_search240->vf03(id);
            m_groups258.push_back(group_names[id]);
            std::vector<int> states;
            states.push_back(is_selected);
            if (is_selected) {
                selected.push_back(id);
            }
            std::vector<DABookName> entries;
            std::vector<int> ids = groups[id].ids;
            if (ids.size() > 1) {
                std::sort(ids.begin(), ids.end(), [&](int a, int b) { return positions[a] < positions[b]; });
                for (unsigned int i = 0; i < ids.size(); ++i) {
                    const int entry = ids[i];
                    const int is_entry_selected = m_search240->vf06(entry);
                    entries.push_back(entry_names[entry]);
                    states.push_back(is_entry_selected);
                }
                if (entries.size() > 0) {
                    m_entries270.insert(std::make_pair(id, entries));
                }
            }
            m_selected280.insert(std::make_pair(id, states));
            ++it;
        }
        // The selected groups go to the front, in their order.
        if (selected.size() > 0) {
            for (auto id = selected.end(); id != selected.begin();) {
                --id;
                auto it = std::find_if(m_groups258.begin(), m_groups258.end(),
                                       [&](const DABookName& row) { return row.id == *id; });
                if (it != m_groups258.end()) {
                    std::rotate(m_groups258.begin(), it, it + 1);
                }
            }
        }
    }
    m_option250->SearchSetItemNum(static_cast<int>(m_groups258.size()));
    const int select = m_search240->GetSelectIndex();
    const int start = m_search240->GetStartIndex();
    m_option250->SearchSetSelect(select, start);
    m_option250->SearchInitList();
    UpdateGuide();
    UpdateList();
    SetState(&DArtIllustSearchMenu::StateStart);
}

void DArtIllustSearchMenu::StateReset() {
    if (GetPrevCount() == 0) {
        const Common::Message::File* message =
            DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
        const wchar_t* text = message->ResolveTextW(L"DAB_DLG_SEARCH_01", 0);
        m_option250->OpenDialog(2, text, 0, nullptr, nullptr, 1);
    }
    if (m_option250->IsDialogSuspended()) {
        SetState(&DArtIllustSearchMenu::StateSelect);
    }
    if (m_option250->GetDialogFlag2() && m_search240 != nullptr) {
        m_search240->vf15(0, 0);
        for (unsigned int i = 0; i < kVisibleRows; ++i) {
            m_option250->SearchSetCheck(i, 0);
            const int id = m_groups258[static_cast<int>(m_option250->SearchGetStartIndex() + i)].id;
            m_option250->SearchSetGroupStatus(i, m_search240->vf04(id));
        }
        SetState(&DArtIllustSearchMenu::StateSelect);
    }
}

void DArtIllustSearchMenu::StateSelect() {
    if (m_search240 == nullptr) return;
    int is_closed = 0;
    int is_changed = 0;
    const int select = m_option250->SearchGetSelectIndex();
    if (sub_140619ac0()) {
        for (const DABookName& row : m_groups258) {
            if (m_search240->vf03(row.id)) {
                SetState(&DArtIllustSearchMenu::StateReset);
                break;
            }
        }
    } else if (sub_1406195d0()) {
        const int button = m_option250->SearchGetButtonIndex();
        const int id = m_groups258[select].id;
        const int is_selected = m_search240->vf03(id);
        if (m_search240->vf04(id) != -1) {
            SetState(&DArtIllustSearchMenu::StateDetail);
            if (is_selected == 0) {
                m_search240->vf14(id);
                m_option250->SearchSetCheck(button, 1);
                m_option250->SearchSetGroupStatus(button, m_search240->vf04(id));
                m_sound290->PlayCue(9, 0, 0, 0, 0);
            } else {
                m_sound290->PlayCue(5, 0, 0, 0, 0);
            }
        } else {
            m_search240->vf14(id);
            m_option250->SearchSetCheck(button, is_selected == 0);
            m_sound290->PlayCue(is_selected == 0 ? 9 : 1, 0, 0, 0, 0);
        }
    } else if (sub_1406195a0()) {
        int has_selection = 0;
        const unsigned int count = m_search240->vf07();
        for (unsigned int i = 0; i < count; ++i) {
            if (m_search240->vf03(i)) {
                has_selection = 1;
                break;
            }
        }
        m_search240->vf01(has_selection);
        is_changed = IsChanged();
        is_closed = 1;
        PlayIndexedMenuSound(0);
    } else if (sub_1406196d0()) {
        m_option250->SearchPushDown();
        PlayIndexedMenuSound(3);
    } else if (sub_140619a90()) {
        m_option250->SearchPushUp();
        PlayIndexedMenuSound(3);
    } else if (sub_140619880()) {
        if (m_option250->SearchGetSelectIndex() > 0) {
            PlayIndexedMenuSound(3);
        }
        m_option250->SearchPushLeft();
    } else if (sub_1406199d0()) {
        const int current = m_option250->SearchGetSelectIndex();
        if (current < static_cast<int>(m_groups258.size()) - 1) {
            PlayIndexedMenuSound(3);
        }
        m_option250->SearchPushRight();
    }
    UpdateGuide();
    UpdateList();
    if (is_closed) {
        SetMenuFlagMask(4, is_changed);
        SetState(&DArtIllustSearchMenu::StateEnd);
    }
}

void DArtIllustSearchMenu::StateStart() {
    if (GetPrevCount() == 0) {
        m_option250->FadeStart();
        m_option250->Start();
    }
    if (m_option250->IsStarted()) {
        SetState(&DArtIllustSearchMenu::StateSelect);
    }
}

void DArtIllustSearchMenu::UpdateList() {
    const int start = m_option250->SearchIsRequestList();
    if (start >= 0) {
        const int count = std::min<unsigned int>(static_cast<int>(m_groups258.size()) - start, kVisibleRows);
        for (int i = 0; i < count; ++i) {
            const int id = m_groups258[start + i].id;
            m_option250->SearchSetItemData(i, GetGroupText(i + start), m_search240->vf03(id), m_search240->vf04(id));
        }
    }
}

void DArtIllustSearchMenu::UpdateGuide() {
    for (const DABookName& row : m_groups258) {
        if (m_search240->vf03(row.id)) {
            m_option250->SetGuide(kGuideReset, 0, 0);
            return;
        }
    }
    m_option250->SetGuide(kGuideSelect, 0, 0);
}
}}}  // namespace XG::Game::Menu
