#include "XG/Heap.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/DArtOptionUI.h"
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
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

const char* const s_files[2] = {
    "data/ui/iggy/ARTBOOK_OPTION.iggy",
    "data/ui/iggy/ARTBOOK_OPTION.iggytex",
};

}  // namespace

void sub_14066d850(OggyBase* self, int value);

extern const char* g_dart_option_functions[69];  // dat_1414ba7a0: "Release", "Start", ...

DArtOptionUI::DArtOptionUI() : OggyBaseSe(2, 0), m_dialog630(nullptr) {
    for (unsigned int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    m_guide420.SetGuide(0, 0, 0);
    sub_1402c75d0(2);
}

DArtOptionUI::~DArtOptionUI() {
    if (m_dialog630 != nullptr) {
        delete m_dialog630;
        m_dialog630 = nullptr;
    }
    ClearJob0();
    sub_1402c8200();
}

inline void DArtOptionUI::Call(int function) {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_members1f0[function], nullptr, 0, nullptr);
    }
}

void DArtOptionUI::vf12() {
    SetMenuFlagMask(1, 1);
}

void DArtOptionUI::vf18(int value) {
    sub_14066d850(this, value);
}

int DArtOptionUI::vf07() {
    return OggyBase::vf07() != 0;
}

void DArtOptionUI::vf09(float elapsed) {
    if (IsSuspended()) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        const char** name = g_dart_option_functions;
        std::uintptr_t* member = m_members1f0;
        for (int i = 0; i < kMovieFunctionCount; ++i) {
            *member++ = m_ui40->interface->lookup(m_ui40, *name++);
        }
    }
    OggyBase::vf09(elapsed);
    m_guide420.vf09(elapsed);
    if (m_dialog630 != nullptr) {
        m_dialog630->vf09(elapsed);
    }
}

void DArtOptionUI::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended()) {
        return;
    }
    OggyBase::vf11(context);
    m_guide420.vf11(context);
    if (m_dialog630 != nullptr) {
        m_dialog630->vf11(context);
    }
}

void DArtOptionUI::Release() {
    Call(kRelease);
}

int DArtOptionUI::IsStarted() {
    return CallBool(kIsStarted);
}

int DArtOptionUI::IsEnded() {
    return CallBool(kIsEnded);
}

void DArtOptionUI::FadeStart() {
    Call(kFadeStart);
}

void DArtOptionUI::FadeEnd() {
    Call(kFadeEnd);
}

void DArtOptionUI::Build(int kind) {
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(2, 0);
    SetMenuFlagMask(4, 0);
    switch (kind) {
    case 0:
        Call(kBuildMenu);
        break;
    case 1:
        Call(kBuildPlaySetting);
        break;
    case 2:
        Call(kBuildBGM);
        break;
    case 3:
        Call(kBuildSearch);
        break;
    }
}

void DArtOptionUI::InitMenuButton(unsigned int count) {
    CallWithInt(kInitMenuButton, count);
}

void DArtOptionUI::ClearMenuButton() {
    Call(kClearMenuButton);
}

void DArtOptionUI::AddMenuButton(unsigned int index, const wchar_t* text, int flag) {
    CallWithIntBoolText(kAddMenuButton, index, flag, text);
}

int DArtOptionUI::MenuPushDecide() {
    return CallInt(kMenuPushDecide);
}

void DArtOptionUI::MenuPushDown() {
    Call(kMenuPushDown);
}

void DArtOptionUI::MenuPushUp() {
    Call(kMenuPushUp);
}

void DArtOptionUI::PlaySettingSetHeader(const wchar_t* text) {
    CallWithText(kPlaySettingSetHeader, text);
}

void DArtOptionUI::PlaySettingSetOKButton(const wchar_t* text) {
    CallWithText(kPlaySettingSetOKButton, text);
}

int DArtOptionUI::PlaySettingAddSettingContent(const wchar_t* text) {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        do {
            OggyDataValues values(1);
            values.SetWideString(0, text);
            auto* interface = m_ui40->interface;
            if (!interface->set_member(m_ui40, m_members1f0[kPlaySettingAddSettingContent], &result,
                                  values.GetCount(), values.GetData())) {
                break;
            }
            OggyDataValues output(1);
            output.SetValue(0, &result);
            return static_cast<int>(output.GetInt64(0));
        } while (false);
    }
    return 0;
}

void DArtOptionUI::PlaySettingAddSettingItem(int content, const wchar_t* text, int flag) {
    CallWithIntBoolText(kPlaySettingAddSettingItem, content, flag, text);
}

int DArtOptionUI::PlaySettingPushDecide() {
    return CallBool(kPlaySettingPushDecide);
}

int DArtOptionUI::PlaySettingPushUp() {
    return CallInt(kPlaySettingPushUp);
}

int DArtOptionUI::PlaySettingPushDown() {
    return CallInt(kPlaySettingPushDown);
}

int DArtOptionUI::PlaySettingPushRight() {
    return CallInt(kPlaySettingPushRight);
}

int DArtOptionUI::PlaySettingPushLeft() {
    return CallInt(kPlaySettingPushLeft);
}

void DArtOptionUI::PlaySettingClear() {
    Call(kPlaySettingClear);
}

void DArtOptionUI::BGMSetHeader(const wchar_t* text) {
    CallWithText(kBGMSetHeader, text);
}

void DArtOptionUI::BGMSetItemNum(int count) {
    CallWithInt(kBGMSetItemNum, count);
}

void DArtOptionUI::BGMSetSelect(int index) {
    CallWithInt(kBGMSetSelect, index);
}

void DArtOptionUI::BGMSetCheck(int index) {
    CallWithInt(kBGMSetCheck, index);
}

void DArtOptionUI::BGMInitList() {
    Call(kBGMInitList);
}

void DArtOptionUI::BGMSetItemData(int index, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(2);
        values.SetInt64(0, index);
        values.SetWideString(1, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[kBGMSetItemData], nullptr, values.GetCount(), values.GetData());
    }
}

int DArtOptionUI::BGMIsRequestList() {
    return CallInt(kBGMIsRequestList);
}

int DArtOptionUI::BGMGetSelectIndex() {
    return CallInt(kBGMGetSelectIndex);
}

int DArtOptionUI::BGMPushDecide() {
    const int result = CallInt(kBGMPushDecide);
    PlayIndexedMenuSound(0);
    SetMenuFlagMask(2, 1);
    SetMenuFlagMask(4, 1);
    return result;
}

void DArtOptionUI::BGMPushCancel() {
    Call(kBGMPushCancel);
    PlayIndexedMenuSound(1);
    SetMenuFlagMask(2, 1);
    SetMenuFlagMask(4, 0);
}

void DArtOptionUI::BGMPushU() {
    if (CallBool(kBGMPushU)) {
        PlayIndexedMenuSound(3);
    }
}

void DArtOptionUI::BGMPushD() {
    if (CallBool(kBGMPushD)) {
        PlayIndexedMenuSound(3);
    }
}

void DArtOptionUI::BGMPushL() {
    if (CallBool(kBGMPushL)) {
        PlayIndexedMenuSound(3);
    }
}

void DArtOptionUI::BGMPushR() {
    if (CallBool(kBGMPushR)) {
        PlayIndexedMenuSound(3);
    }
}

void DArtOptionUI::SearchInitList() {
    Call(kSearchInitList);
}

int DArtOptionUI::SearchIsRequestList() {
    return CallInt(kSearchIsRequestList);
}

void DArtOptionUI::SearchSetSearchText(const wchar_t* first, const wchar_t* second, const wchar_t* third,
                                       const wchar_t* fourth) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(4);
        values.SetWideString(0, first);
        values.SetWideString(1, second);
        values.SetWideString(2, third);
        values.SetWideString(3, fourth);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[kSearchSetSearchText], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::SearchSetItemData(unsigned int index, const wchar_t* text, int flag, int value) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(4);
        values.SetInt64(0, index);
        values.SetWideString(1, text);
        values.SetInt(2, flag);
        values.SetInt64(3, value);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[kSearchSetItemData], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::SearchSetItemNum(int count) {
    CallWithInt(kSearchSetItemNum, count);
}

void DArtOptionUI::SearchSetSelect(int first, int second) {
    CallWithInts(kSearchSetSelect, first, second);
}

void DArtOptionUI::SearchSetCheck(unsigned int index, int is_checked) {
    CallWithIntBool(kSearchSetCheck, index, is_checked);
}

void DArtOptionUI::SearchSetGroupStatus(unsigned int group, int status) {
    CallWithInts(kSearchSetGroupStatus, group, status);
}

int DArtOptionUI::SearchGetSelectIndex() {
    return CallInt(kSearchGetSelectIndex);
}

int DArtOptionUI::SearchGetStartIndex() {
    return CallInt(kSearchGetStartIndex);
}

int DArtOptionUI::SearchGetButtonIndex() {
    return CallInt(kSearchGetButtonIndex);
}

void DArtOptionUI::SearchPushUp() {
    Call(kSearchPushUp);
}

void DArtOptionUI::SearchPushDown() {
    Call(kSearchPushDown);
}

void DArtOptionUI::SearchPushLeft() {
    Call(kSearchPushLeft);
}

void DArtOptionUI::SearchPushRight() {
    Call(kSearchPushRight);
}

void DArtOptionUI::DetailSearchStart() {
    Call(kDetailSearchStart);
}

int DArtOptionUI::DetailSearchIsStarted() {
    return CallBool(kDetailSearchIsStarted);
}

void DArtOptionUI::DetailSearchEnd() {
    Call(kDetailSearchEnd);
}

int DArtOptionUI::DetailSearchIsEnded() {
    return CallBool(kDetailSearchIsEnded);
}

void DArtOptionUI::DetailSearchInitList(unsigned int count) {
    CallWithInt(kDetailSearchInitList, count);
}

int DArtOptionUI::DetailSearchIsRequestList() {
    return CallInt(kDetailSearchIsRequestList);
}

void DArtOptionUI::DetailSearchSetCheck(unsigned int index, int is_checked) {
    CallWithIntBool(kDetailSearchSetCheck, index, is_checked);
}

void DArtOptionUI::DetailSearchAddItem(unsigned int index, const wchar_t* text, int flag) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(3);
        values.SetInt64(0, index);
        values.SetWideString(1, text);
        values.SetInt(2, flag);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[kDetailSearchAddItem], nullptr, values.GetCount(), values.GetData());
    }
}

int DArtOptionUI::DetailSearchPushDecide() {
    return CallInt(kDetailSearchPushDecide);
}

void DArtOptionUI::DetailSearchPushDown() {
    Call(kDetailSearchPushDown);
}

void DArtOptionUI::DetailSearchPushUp() {
    Call(kDetailSearchPushUp);
}

int DArtOptionUI::DetailSearchPushLeft() {
    return CallInt(kDetailSearchPushLeft);
}

int DArtOptionUI::DetailSearchPushRight() {
    return CallInt(kDetailSearchPushRight);
}

void DArtOptionUI::SetGuide(int guide, int is_forced, int extra) {
    m_guide420.SetGuide(guide, is_forced, extra);
}

void DArtOptionUI::OpenDialog(int mode, const wchar_t* text, int p3, const wchar_t* p4, const wchar_t* p5, int p6) {
    if (m_dialog630 != nullptr) {
        delete m_dialog630;
        m_dialog630 = nullptr;
    }
    m_dialog630 = XG_NEW CmnDialog();
    m_dialog630->Open(mode, text, p3, p4, p5, p6, -1, -1);
}

int DArtOptionUI::GetDialogFlag2() {
    return m_dialog630 != nullptr ? m_dialog630->GetMenuFlag2() : 0;
}

int DArtOptionUI::IsDialogSuspended() {
    return m_dialog630 != nullptr ? m_dialog630->IsSuspended() : 0;
}

int DArtOptionUI::CallBool(int function) {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f0[function], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 0;
}

int DArtOptionUI::CallInt(int function) {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f0[function], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return static_cast<int>(values.GetInt64(0));
        }
    }
    return 0;
}

void DArtOptionUI::CallWithText(int function, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetWideString(0, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[function], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::CallWithInt(int function, long long value) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetInt64(0, value);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[function], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::CallWithIntBool(int function, long long value, int flag) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(2);
        values.SetInt64(0, value);
        values.SetInt(1, flag);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[function], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::CallWithIntBoolText(int function, long long value, int flag, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(3);
        values.SetInt64(0, value);
        values.SetInt(1, flag);
        values.SetWideString(2, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[function], nullptr, values.GetCount(), values.GetData());
    }
}

void DArtOptionUI::CallWithInts(int function, long long first, long long second) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(2);
        values.SetInt64(0, first);
        values.SetInt64(1, second);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[function], nullptr, values.GetCount(), values.GetData());
    }
}
}}}  // namespace XG::Game::Menu
