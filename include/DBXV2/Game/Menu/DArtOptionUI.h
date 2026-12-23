#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
class CmnDialog;

// Option panel of the digital art book (ARTBOOK_OPTION.iggy): the menu, the play
// settings, the list of the music and the search. RTTI names OggyBaseSe as the
// direct base. Most methods call the function of the movie with the same name;
// the names come from the table at 0x1414ba7a0. GUESS: the other names and what
// the arguments mean.
class DArtOptionUI : public OggyBaseSe {
public:
    DArtOptionUI();                                  // 0x1404d9970
    ~DArtOptionUI() override;                        // 0x1404d9a50, ??_G 0x1404d9ac0
    int vf07() override;                             // 0x1404da7a0
    void vf09(float elapsed) override;               // 0x1404daf80
    void vf11(Eva::EmDrawContext* context) override; // 0x1404da6b0
    void vf12() override;                            // folded: 0x14008f4e0
    virtual void vf18(int value);                    // folded: 0x1404c3b20

    // Whole panel.
    void Release();  // 0x1404daab0
    void Start();  // folded: 0x140462c40
    void End();  // folded: 0x140462c00
    int IsStarted();  // 0x1404da7c0
    int IsEnded();  // 0x1404da790
    void FadeStart();  // 0x1404da750
    void FadeEnd();  // 0x1404da710
    void Build(int kind);  // 0x1404d9e30

    // Buttons of the menu.
    void InitMenuButton(unsigned int count);  // 0x1404da840
    void ClearMenuButton();  // 0x1404da7f0
    void AddMenuButton(unsigned int index, const wchar_t* text, int flag);  // 0x1404da7d0
    int MenuPushDecide();  // 0x1404da830
    void MenuPushDown();  // 0x1404da850
    void MenuPushUp();  // 0x1404da890

    // Play settings.
    void PlaySettingSetHeader(const wchar_t* text);  // 0x1404daa90
    void PlaySettingSetOKButton(const wchar_t* text);  // 0x1404daaa0
    int PlaySettingAddSettingContent(const wchar_t* text);  // 0x1404da8d0
    void PlaySettingAddSettingItem(int content, const wchar_t* text, int flag);  // 0x1404da9e0
    int PlaySettingPushDecide();  // 0x1404daa40
    int PlaySettingPushUp();  // 0x1404daa80
    int PlaySettingPushDown();  // 0x1404daa50
    int PlaySettingPushRight();  // 0x1404daa70
    int PlaySettingPushLeft();  // 0x1404daa60
    void PlaySettingClear();  // 0x1404daa00

    // List of the music.
    void BGMSetHeader(const wchar_t* text);  // 0x1404d9d50
    void BGMSetItemNum(int count);  // 0x1404d9e10
    void BGMSetSelect(int index);  // 0x1404d9e20
    void BGMSetCheck(int index);  // 0x1404d9d40
    void BGMInitList();  // 0x1404d9b60
    void BGMSetItemData(int index, const wchar_t* text);  // 0x1404d9d60
    int BGMIsRequestList();  // 0x1404d9ba0
    int BGMGetSelectIndex();  // 0x1404d9b50
    int BGMPushDecide();  // 0x1404d9c20
    void BGMPushCancel();  // 0x1404d9bb0
    void BGMPushU();  // 0x1404d9d10
    void BGMPushD();  // 0x1404d9c80
    void BGMPushL();  // 0x1404d9cb0
    void BGMPushR();  // 0x1404d9ce0

    // Search.
    void SearchInitList();  // 0x1404dab20
    int SearchIsRequestList();  // 0x1404dab60
    void SearchSetSearchText(const wchar_t* first, const wchar_t* second, const wchar_t* third,
                             const wchar_t* fourth);  // 0x1404dada0
    void SearchSetItemData(unsigned int index, const wchar_t* text, int flag, int value);  // 0x1404dac90
    void SearchSetItemNum(int count);  // 0x1404dad80
    void SearchSetSelect(int first, int second);  // 0x1404dad90
    void SearchSetCheck(unsigned int index, int is_checked);  // 0x1404dac70
    void SearchSetGroupStatus(unsigned int group, int status);  // 0x1404dac80
    int SearchGetSelectIndex();  // 0x1404dab00
    int SearchGetStartIndex();  // 0x1404dab10
    int SearchGetButtonIndex();  // 0x1404daaf0
    void SearchPushUp();  // 0x1404dac30
    void SearchPushDown();  // 0x1404dab70
    void SearchPushLeft();  // 0x1404dabb0
    void SearchPushRight();  // 0x1404dabf0

    // Detailed search.
    void DetailSearchStart();  // 0x1404da630
    int DetailSearchIsStarted();  // 0x1404da560
    void DetailSearchEnd();  // 0x1404da4f0
    int DetailSearchIsEnded();  // 0x1404da540
    void DetailSearchInitList(unsigned int count);  // 0x1404da530
    int DetailSearchIsRequestList();  // 0x1404da550
    void DetailSearchSetCheck(unsigned int index, int is_checked);  // 0x1404da620
    void DetailSearchAddItem(unsigned int index, const wchar_t* text, int flag);  // 0x1404da410
    int DetailSearchPushDecide();  // 0x1404da570
    void DetailSearchPushDown();  // 0x1404da580
    void DetailSearchPushUp();  // 0x1404da5e0
    int DetailSearchPushLeft();  // 0x1404da5c0
    int DetailSearchPushRight();  // 0x1404da5d0

    // Button guide and dialog.
    void SetGuide(int guide, int is_forced, int extra);  // 0x1404dae90
    void OpenDialog(int mode, const wchar_t* text, int p3, const wchar_t* p4, const wchar_t* p5,
                    int p6);  // 0x1404daea0
    int GetDialogFlag2();  // 0x1404da670
    int IsDialogSuspended();  // 0x1404da690

private:
    // Index of a function of the movie in the table of the names.
    enum MovieFunction {
        kRelease,
        kStart,
        kIsStarted,
        kEnd,
        kIsEnded,
        kFadeStart,
        kFadeEnd,
        kBuildMenu,
        kInitMenuButton,
        kClearMenuButton,
        kAddMenuButton,
        kMenuPushDecide,
        kMenuPushDown,
        kMenuPushUp,
        kBuildPlaySetting,
        kPlaySettingSetHeader,
        kPlaySettingSetOKButton,
        kPlaySettingAddSettingContent,
        kPlaySettingAddSettingItem,
        kPlaySettingPushDecide,
        kPlaySettingPushUp,
        kPlaySettingPushDown,
        kPlaySettingPushRight,
        kPlaySettingPushLeft,
        kPlaySettingClear,
        kBuildBGM,
        kBGMSetHeader,
        kBGMSetItemNum,
        kBGMSetSelect,
        kBGMSetCheck,
        kBGMInitList,
        kBGMSetItemData,
        kBGMIsRequestList,
        kBGMGetSelectIndex,
        kBGMPushDecide,
        kBGMPushCancel,
        kBGMPushU,
        kBGMPushD,
        kBGMPushL,
        kBGMPushR,
        kBuildSearch,
        kSearchInitList,
        kSearchIsRequestList,
        kSearchSetSearchText,
        kSearchSetItemData,
        kSearchSetItemNum,
        kSearchSetSelect,
        kSearchSetCheck,
        kSearchSetGroupStatus,
        kSearchGetSelectIndex,
        kSearchGetStartIndex,
        kSearchGetButtonIndex,
        kSearchPushUp,
        kSearchPushDown,
        kSearchPushLeft,
        kSearchPushRight,
        kDetailSearchStart,
        kDetailSearchIsStarted,
        kDetailSearchEnd,
        kDetailSearchIsEnded,
        kDetailSearchInitList,
        kDetailSearchIsRequestList,
        kDetailSearchSetCheck,
        kDetailSearchAddItem,
        kDetailSearchPushDecide,
        kDetailSearchPushDown,
        kDetailSearchPushUp,
        kDetailSearchPushLeft,
        kDetailSearchPushRight,
        kMovieFunctionCount,
    };

    inline void Call(int function);
    int CallBool(int function);  // 0x1404d9ef0
    int CallInt(int function);  // 0x1404d9fa0
    void CallWithText(int function, const wchar_t* text);  // 0x1404da050
    void CallWithInt(int function, long long value);  // 0x1404da100
    void CallWithIntBool(int function, long long value, int flag);  // 0x1404da1b0
    void CallWithIntBoolText(int function, long long value, int flag, const wchar_t* text);  // 0x1404da270
    void CallWithInts(int function, long long first, long long second);  // 0x1404da350

    std::uintptr_t m_members1f0[kMovieFunctionCount];
    ButtonGuide m_guide420;
    CmnDialog* m_dialog630;
};
static_assert(sizeof(DArtOptionUI) == 0x640, "end of the dialog, aligned");
}}}  // namespace XG::Game::Menu
