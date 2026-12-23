#include "XG/Heap.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/PopupRuleUI.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
extern const char* g_popup_rule_functions_1414bc8d0[7];  // "Start", "IsStarted", ...

namespace {
// GUESS: name. The 32-byte value that a function of the movie returns.
struct UiResult {
    int type;
    int unknown04;
    int unknown08;
    int unknown0c;
    double number;
    void* unknown18;
};
static_assert(sizeof(UiResult) == 0x20, "UI value size");
}  // namespace

PopupRuleUI::PopupRuleUI() : OggyBaseSe(2, 10) {
    Common::OggyBase::vf03();
    m_is_loading1f0 = 0;
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
}

PopupRuleUI::~PopupRuleUI() {
    Unload();
    Common::OggyBase::vf04();
}

inline void PopupRuleUI::ReleaseMovie() {
    ReleaseUiMovie();
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
}

inline void PopupRuleUI::Unload() {
    ReleaseMovie();
    sub_1402c8200();
    m_is_loading1f0 = 0;
}

void PopupRuleUI::Load() {
    Unload();
    SetSourceCharacterFile(0, "data/ui/iggy/POPUP_RULE.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/POPUP_RULE.iggytex", 1, 0);
    SetFileIndices(0, 1);
    vf05();
    m_is_loading1f0 = 1;
}

int PopupRuleUI::IsLoaded() {
    if (!m_is_loading1f0) return 0;
    return vf07();
}

void PopupRuleUI::Create() {
    ReleaseMovie();
    vf08(0, -1, -1);
    const char* const* name = g_popup_rule_functions_1414bc8d0;
    std::uintptr_t* member = m_members1f8;
    for (int i = 0; i < kFunctionNum; ++i) {
        *member++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void PopupRuleUI::vf09(float elapsed) {
    if (m_ui40) OggyBase::vf09(elapsed);
}

void PopupRuleUI::vf11(Eva::EmDrawContext* context) {
    if (m_ui40) OggyBase::vf11(context);
}

inline void PopupRuleUI::Call(int function) {
    if (m_ui40) m_ui40->interface->set_member(m_ui40, m_members1f8[function], nullptr, 0, nullptr);
}

// 1 without a movie or a result. Retail expands it in both callers.
__forceinline int PopupRuleUI::CallBool(int function) {
    if (m_ui40) {
        UiResult value = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f8[function], &value, 0, nullptr)) {
            OggyDataValues results(1);
            results.SetValue(0, &value);
            return results.IsNonzero(0);
        }
    }
    return 1;
}

inline void PopupRuleUI::Call(int function, const OggyDataValues& arguments) {
    m_ui40->interface->set_member(m_ui40, m_members1f8[function], nullptr, arguments.GetCount(), arguments.GetData());
}

void PopupRuleUI::Start() { Call(kStart); }

int PopupRuleUI::IsStarted() { return CallBool(kIsStarted); }

void PopupRuleUI::End() { Call(kEnd); }

int PopupRuleUI::IsEnded() { return CallBool(kIsEnded); }

void PopupRuleUI::SetTitle(const wchar_t* title) {
    if (!m_ui40) return;
    OggyDataValues arguments(1);
    arguments.SetWideString(0, title);
    Call(kSetTitle, arguments);
}

void PopupRuleUI::SetContentCount(unsigned int count) {
    if (!m_ui40) return;
    OggyDataValues arguments(1);
    arguments.SetInt64(0, count);
    Call(kSetContentCount, arguments);
}

void PopupRuleUI::SetContent(unsigned int index, const wchar_t* first, const wchar_t* second) {
    if (!m_ui40) return;
    OggyDataValues arguments(3);
    arguments.SetInt64(0, index);
    arguments.SetWideString(1, first);
    arguments.SetWideString(2, second);
    Call(kSetContent, arguments);
}
}}}  // namespace XG::Game::Menu
