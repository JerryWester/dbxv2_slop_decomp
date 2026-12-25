#include "XG/Heap.h"
#include "Game/Menu/OsqDetailUI.h"
#include "Game/Common/OggyLibraryBase.h"
#include "Game/Menu/KeyboardLayout.h"
#include "XG/OggyDataValues.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
KeyboardLayout* sub_140698980();  // the only object

// Indices into g_osq_detail_ui_methods.
enum OsqDetailMethod {
    kMethodStart,
    kMethodIsStarted,
    kMethodEnd,
    kMethodIsEnded,
    kMethodDetailStart,
    kMethodDetailIsStarted,
    kMethodDetailEnd,
    kMethodDetailIsEnded,
    kMethodDetailSetShow,
    kMethodSetRate,
    kMethodTabSetText,
    kMethodTabSetState,
    kMethodTabSetButtonStateL,
    kMethodTabSetButtonStateR,
    kMethodDetail1SetQuest,
    kMethodDetail1SetScore,
    kMethodDetail1SetDifficulty,
    kMethodDetail1SetStory,
    kMethodDetail1SetDifficultyLevel,
    kMethodDetail2SetMainTitle,
    kMethodDetail2SetMainContent,
    kMethodDetail2SetMainImage,
    kMethodDetail2SetSubTitle,
    kMethodDetail2SetSubContent,
    kMethodDetail2SetSubScroll,
};

// dat_1414bf200: the method names, in the order above.
extern const char* g_osq_detail_ui_methods[];

OsqDetailUI::OsqDetailUI() : OggyBaseSe(2, 10), m_keyboard_kind(-1) {
    OggyBase::vf03();
    m_loading = 0;
    m_x = 0.0f;
    m_y = 0.0f;
    std::memset(m_methods, 0, sizeof(m_methods));
    m_library = nullptr;
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void OsqDetailUI::UnloadImpl() {
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline OsqDetailUI::~OsqDetailUI() {
    UnloadImpl();
    OggyBase::vf04();
    if (m_library != nullptr) {
        delete m_library;
        m_library = nullptr;
    }
}

int OsqDetailUI::Query(int method) {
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

void OsqDetailUI::CallFlag(int method, int value) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(1);
        arguments.SetInt(0, value);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void OsqDetailUI::CallText(int method, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(1);
        arguments.SetWideString(0, text);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void OsqDetailUI::CallTexts(int method, const wchar_t* first, const wchar_t* second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void OsqDetailUI::CallNumber(int method, long long value) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(1);
        arguments.SetInt64(0, value);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void OsqDetailUI::CallNumbers(int method, long long first, long long second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetInt64(0, first);
        arguments.SetInt64(1, second);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                      arguments.GetData());
    }
}

void OsqDetailUI::Create() {
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    m_library->Register("../../COMMON/swf/CMN_QUEST.swf");
    vf08(0, -1, 1);
    const char* const* name = g_osq_detail_ui_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void OsqDetailUI::Detail1SetDifficultyLevel(int first, int second) {
    CallNumbers(kMethodDetail1SetDifficultyLevel, first, second);
}

void OsqDetailUI::Detail1SetQuest(const std::wstring& first, const std::wstring& second) {
    CallTexts(kMethodDetail1SetQuest, first.c_str(), second.c_str());
}

void OsqDetailUI::Detail1SetStory(const std::wstring& first, const std::wstring& second) {
    CallTexts(kMethodDetail1SetStory, first.c_str(), second.c_str());
}

void OsqDetailUI::Detail2SetMainTitle(const std::wstring& text) {
    CallText(kMethodDetail2SetMainTitle, text.c_str());
}

void OsqDetailUI::Detail2SetSubScroll(unsigned int first, unsigned int second) {
    CallNumbers(kMethodDetail2SetSubScroll, first, second);
}

void OsqDetailUI::Detail2SetSubTitle(const std::wstring& text) {
    CallText(kMethodDetail2SetSubTitle, text.c_str());
}

void OsqDetailUI::DetailEnd(int flag) {
    CallFlag(kMethodDetailEnd, flag);
}

int OsqDetailUI::DetailIsEnded() {
    return Query(kMethodDetailIsEnded);
}

int OsqDetailUI::DetailIsStarted() {
    return Query(kMethodDetailIsStarted);
}

void OsqDetailUI::DetailSetShow(unsigned int page) {
    CallNumber(kMethodDetailSetShow, page);
}

void OsqDetailUI::DetailStart(int flag) {
    CallFlag(kMethodDetailStart, flag);
}

void OsqDetailUI::vf11(Eva::EmDrawContext* ctx) {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_slot14(m_ui40, m_x, m_y);
        OggyBase::vf11(ctx);
    }
}

void OsqDetailUI::End(int flag) {
    CallFlag(kMethodEnd, flag);
}

int OsqDetailUI::IsLoaded() {
    if (m_loading && m_library->IsLoaded()) {
        return vf07();
    }
    return 0;
}

void OsqDetailUI::Load() {
    UnloadImpl();
    SetSourceCharacterFile(0, "data/ui/iggy/OSQ_QUEST.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/OSQ_QUEST.iggytex", 1, 1);
    SetFileIndices(0, 1);
    vf05();
    m_loading = 1;
    m_library = XG_NEW Common::OggyLibraryBase();
    m_library->SetFiles("data/ui/iggy/CMN_QUEST.iggy", "data/ui/iggy/CMN_QUEST.iggytex", 1, 1);
    m_library->RequestFiles();
}

void OsqDetailUI::Unload() {
    UnloadImpl();
}

int OsqDetailUI::IsEnded() {
    return Query(kMethodIsEnded);
}

int OsqDetailUI::IsStarted() {
    return Query(kMethodIsStarted);
}

void OsqDetailUI::SetPosition(float x, float y) {
    m_x = x;
    m_y = y;
}

void OsqDetailUI::Start(int flag) {
    CallFlag(kMethodStart, flag);
}

void OsqDetailUI::TabSetButtonStateL(int state) {
    CallNumber(kMethodTabSetButtonStateL, state);
}

void OsqDetailUI::TabSetButtonStateR(int state) {
    CallNumber(kMethodTabSetButtonStateR, state);
}

void OsqDetailUI::TabSetState(unsigned int index, int state) {
    CallNumbers(kMethodTabSetState, index, state);
}

void OsqDetailUI::TabSetText(const std::wstring& first, const std::wstring& second) {
    CallTexts(kMethodTabSetText, first.c_str(), second.c_str());
}

void OsqDetailUI::vf09(float elapsed) {
    if (Common::OggyUiPrefix* ui = m_ui40) {
        sub_140698980()->UpdateIcons(ui, &m_keyboard_kind);
    }
    if (m_ui40 != nullptr) {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
