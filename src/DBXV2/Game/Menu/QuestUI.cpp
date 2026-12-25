#include "XG/Heap.h"
#include "Game/Menu/QuestUI.h"
#include "Game/Common/OggyLibraryBase.h"
#include "Game/Common/StringUtil.h"
#include "XG/OggyDataValues.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
// Indices into g_quest_ui_methods, as far as this file uses them.
enum QuestMethod {
    kMethodBuild,
    kMethodDateStart = 3,
    kMethodListStart = 7,
    kMethodListIsStarted,
    kMethodListEnd,
    kMethodListIsEnded,
    kMethodListSetScroll,
    kMethodListSetNumber,
    kMethodListSetCount,
    kMethodListSetState,
    kMethodListSetNew,
    kMethodDetailStart = 17,
    kMethodDetailIsStarted,
    kMethodDetailEnd,
    kMethodDetailIsEnded,
    kMethodDetailChange,
    kMethodDetailSetWindow = 23,
    kMethodDetailSetTitle,
    kMethodDetailSetSpin,
    kMethodDetailSelectPage,
    kMethodDetailSetPage1SuccessWhite = 28,
    kMethodBuildEx = 38,
    kMethodDetailExStart,
    kMethodDetailExIsStarted,
    kMethodDetailExEnd,
    kMethodDetailExIsEnded,
    kMethodDetailExSetTitle,
    kMethodDetailExSetPageMode = 50,
    kMethodBuildCBF = 54,
    kMethodDetailCBFStart,
    kMethodDetailCBFIsStarted,
    kMethodDetailCBFEnd,
    kMethodDetailCBFIsEnded,
    kMethodListCBFStart,
    kMethodListCBFIsStarted,
    kMethodListCBFEnd,
    kMethodListCBFIsEnded,
    kMethodListCBFSetScroll,
    kMethodListCBFSetNumber,
    kMethodListCBFSetCount,
    kMethodListCBFSetState,
    kMethodListCBFSetNew,
    kMethodDetailCBFSelectPage = 69,
    kMethodDetailCBFSetTitle,
    kMethodDetailCBFSetSpin,
    kMethodDetailCBFSetDisableRewardMenu = 82,
    kMethodBuildAllstar,
    kMethodDetailAllstarStart,
    kMethodDetailAllstarIsStarted,
    kMethodDetailAllstarEnd,
    kMethodDetailAllstarIsEnded,
    kMethodDetailAllstarSetTitle,
    kMethodDetailAllstarSetPageMode = 95,
};

// dat_1414bcaa0: the 99 method names.
extern const char* g_quest_ui_methods[];

QuestUI::QuestUI() : OggyBaseSe(2, 10) {
    OggyBase::vf03();
    m_loading = 0;
    m_kind = kKindNormal;
    m_library = nullptr;
    std::memset(m_methods, 0, sizeof(m_methods));
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void QuestUI::UnloadImpl() {
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline QuestUI::~QuestUI() {
    UnloadImpl();
    OggyBase::vf04();
    if (m_library != nullptr) {
        delete m_library;
        m_library = nullptr;
    }
}

int QuestUI::Query(int method) {
    if (m_ui40 != nullptr) {
        OggyDataValue result = {};
        if (m_ui40->interface->set_member(m_ui40, m_methods[method], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 1;
}

inline void QuestUI::Invoke(int method) {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, 0, nullptr);
    }
}

void QuestUI::Build(int value) {
    unsigned int third = 3;
    if (m_ui40 != nullptr && m_ui40->interface->query_slot24(m_ui40)) {
        third = m_ui40->interface->get_slot25(m_ui40);
    }
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    m_library->Register("../../COMMON/swf/CMN_QUEST.swf");
    vf08(0, -1, third);
    const char* const* name = g_quest_ui_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
    if (m_kind == kKindEx) {
        Invoke(kMethodBuildEx);
    } else if (m_kind == kKindCBF) {
        Invoke(kMethodBuildCBF);
    } else if (m_kind == kKindAllstar) {
        Invoke(kMethodBuildAllstar);
    } else {
        CallFlag(kMethodBuild, value);
    }
}

void QuestUI::CallFlag(int method, int value) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(1);
        arguments.SetInt(0, value);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void QuestUI::CallFlags(int method, int first, int second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetInt(0, first);
        arguments.SetInt(1, second);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void QuestUI::CallTexts(int method, const wchar_t* first, const wchar_t* second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void QuestUI::CallTextNumber(int method, const wchar_t* text, long long number) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetWideString(0, text);
        arguments.SetInt64(1, number);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void QuestUI::CallNumbers(int method, long long first, long long second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetInt64(0, first);
        arguments.SetInt64(1, second);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void QuestUI::Create(int kind, unsigned int third) {
    m_kind = kind;
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    m_library->Register("../../COMMON/swf/CMN_QUEST.swf");
    vf08(0, -1, third);
    const char* const* name = g_quest_ui_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void QuestUI::DateStart() {
    Invoke(kMethodDateStart);
}

void QuestUI::DetailAllstarSetPageMode(int mode) {
    if (m_kind == kKindAllstar) {
        CallNumber(kMethodDetailAllstarSetPageMode, mode != 0);
    }
}

void QuestUI::DetailCBFSetDisableRewardMenu() {
    if (m_ui40 != nullptr && m_kind == kKindCBF) {
        Invoke(kMethodDetailCBFSetDisableRewardMenu);
    }
}

void QuestUI::DetailChange(int value) {
    CallNumber(kMethodDetailChange, value);
}

void QuestUI::DetailEnd() {
    if (m_kind == kKindEx) {
        Invoke(kMethodDetailExEnd);
    } else if (m_kind == kKindCBF) {
        Invoke(kMethodDetailCBFEnd);
    } else if (m_kind == kKindAllstar) {
        Invoke(kMethodDetailAllstarEnd);
    } else {
        Invoke(kMethodDetailEnd);
    }
}

void QuestUI::DetailExSetPageMode(int mode) {
    int kind = m_kind;
    if (m_ui40 != nullptr && kind == kKindEx) {
        CallNumber(kMethodDetailExSetPageMode, mode != 0);
    } else if (kind == kKindAllstar) {
        CallNumber(kMethodDetailAllstarSetPageMode, mode != 0);
    }
}

int QuestUI::DetailIsEnded() {
    if (m_kind == kKindEx) {
        return Query(kMethodDetailExIsEnded);
    } else if (m_kind == kKindCBF) {
        return Query(kMethodDetailCBFIsEnded);
    } else if (m_kind == kKindAllstar) {
        return Query(kMethodDetailAllstarIsEnded);
    }
    return Query(kMethodDetailIsEnded);
}

int QuestUI::DetailIsStarted() {
    if (m_kind == kKindEx) {
        return Query(kMethodDetailExIsStarted);
    } else if (m_kind == kKindCBF) {
        return Query(kMethodDetailCBFIsStarted);
    } else if (m_kind == kKindAllstar) {
        return Query(kMethodDetailAllstarIsStarted);
    }
    return Query(kMethodDetailIsStarted);
}

void QuestUI::DetailSelectPage(unsigned int page) {
    CallNumber(m_kind != kKindCBF ? kMethodDetailSelectPage : kMethodDetailCBFSelectPage, page);
}

void QuestUI::DetailSetPage1SuccessWhite() {
    Invoke(kMethodDetailSetPage1SuccessWhite);
}

void QuestUI::DetailSetSpin(int first, int second, int third) {
    wchar_t text[32];
    Common::FormatString(text, 32, L"%d/%d", first, second);
    CallTextNumber(m_kind != kKindCBF ? kMethodDetailSetSpin : kMethodDetailCBFSetSpin, text, third);
}

void QuestUI::DetailSetSpin() {
    CallTextNumber(m_kind != kKindCBF ? kMethodDetailSetSpin : kMethodDetailCBFSetSpin, L"", 0);
}

void QuestUI::DetailSetTitle(const wchar_t* first, const wchar_t* second) {
    if (m_kind == kKindEx) {
        CallTexts(kMethodDetailExSetTitle, first, second);
    } else if (m_kind == kKindCBF) {
        CallTexts(kMethodDetailCBFSetTitle, first, second);
    } else {
        CallTexts(m_kind == kKindAllstar ? kMethodDetailAllstarSetTitle : kMethodDetailSetTitle, first,
                  second);
    }
}

void QuestUI::DetailSetWindow(int flag) {
    switch (m_kind) {
    case kKindNormal:
    case kKindEx:
    case kKindAllstar:
        CallFlag(kMethodDetailSetWindow, flag);
        break;
    }
}

void QuestUI::DetailStart() {
    if (m_kind == kKindEx) {
        Invoke(kMethodDetailExStart);
    } else if (m_kind == kKindCBF) {
        Invoke(kMethodDetailCBFStart);
    } else if (m_kind == kKindAllstar) {
        Invoke(kMethodDetailAllstarStart);
    } else {
        Invoke(kMethodDetailStart);
    }
}

int QuestUI::IsLoaded() {
    if (m_loading && m_library->IsLoaded()) {
        return vf07();
    }
    return 0;
}

void QuestUI::Load() {
    UnloadImpl();
    SetSourceCharacterFile(0, "data/ui/iggy/QUEST.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/QUEST.iggytex", 1, 1);
    SetFileIndices(0, 1);
    vf05();
    m_loading = 1;
    m_library = XG_NEW Common::OggyLibraryBase();
    m_library->SetFiles("data/ui/iggy/CMN_QUEST.iggy", "data/ui/iggy/CMN_QUEST.iggytex", 1, 1);
    m_library->RequestFiles();
}

void QuestUI::Unload() {
    UnloadImpl();
}

void QuestUI::ListEnd() {
    if (m_kind == kKindCBF) {
        Invoke(kMethodListCBFEnd);
    } else {
        Invoke(kMethodListEnd);
    }
}

int QuestUI::ListIsEnded() {
    if (m_kind == kKindCBF) {
        return Query(kMethodListCBFIsEnded);
    }
    return Query(kMethodListIsEnded);
}

int QuestUI::ListIsStarted() {
    if (m_kind == kKindCBF) {
        return Query(kMethodListCBFIsStarted);
    }
    return Query(kMethodListIsStarted);
}

void QuestUI::ListSetCount(unsigned int count) {
    CallNumber(m_kind != kKindCBF ? kMethodListSetCount : kMethodListCBFSetCount, count);
}

void QuestUI::ListSetNew(unsigned int index, int is_new) {
    CallNumberFlag(m_kind != kKindCBF ? kMethodListSetNew : kMethodListCBFSetNew, index, is_new);
}

void QuestUI::ListSetNumber(int first, int second) {
    CallFlags(m_kind != kKindCBF ? kMethodListSetNumber : kMethodListCBFSetNumber, first, second);
}

void QuestUI::ListSetScroll(unsigned int first, unsigned int second) {
    CallNumbers(m_kind != kKindCBF ? kMethodListSetScroll : kMethodListCBFSetScroll, first, second);
}

void QuestUI::ListSetState(unsigned int index, int state) {
    CallNumbers(m_kind != kKindCBF ? kMethodListSetState : kMethodListCBFSetState, index, state);
}

void QuestUI::ListStart() {
    if (m_kind == kKindCBF) {
        Invoke(kMethodListCBFStart);
    } else {
        Invoke(kMethodListStart);
    }
}

void QuestUI::PlaySound1() {
    PlayIndexedMenuSound(1);
}

void QuestUI::PlaySound3() {
    PlayIndexedMenuSound(3);
}

void QuestUI::PlaySound0() {
    PlayIndexedMenuSound(0);
}

void QuestUI::PlaySound4() {
    PlayIndexedMenuSound(4);
}
}}}  // namespace XG::Game::Menu
