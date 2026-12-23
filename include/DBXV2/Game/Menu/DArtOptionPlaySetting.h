#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class DArtOptionUI;

// Playback settings of the digital art book, shown in the option panel. Each
// setting writes the chosen index straight to a value of the caller. RTTI names
// Single<DArtOptionPlaySetting> and OggyBaseSe (+0x50) as the parents.
// GUESS: method and member names.
class DArtOptionPlaySetting : public Common::Procedure::Single<DArtOptionPlaySetting>, public OggyBaseSe {
public:
    // The option panel belongs to the caller.
    explicit DArtOptionPlaySetting(DArtOptionUI* option);  // 0x1404d91b0
    ~DArtOptionPlaySetting() override;                     // ??_G 0x1404d9320
    void vf09(float elapsed) override;  // folded: 0x1404c8520
    void vf12() override;               // folded: 0x1404c84c0

    int IsStarted();  // 0x1404d93d0
    // Adds a setting with `count` choices; ignored unless `items` has as many.
    void AddSetting(const wchar_t* title, int* value, unsigned int count,
                    const std::vector<const wchar_t*>& items);  // 0x1404d96c0
    void Resume();                         // 0x1404d97a0
    void SetDecideGuide(int guide);        // 0x1404d9840, ignores 0
    void SetSettingGuide(int guide);       // 0x1404d9850, ignores 0
    void SetHeader(const wchar_t* text);   // 0x1404d9860
    void SetOKButton(const wchar_t* text);  // 0x1404d9870
    void Start();                          // 0x1404d9880
    void Suspend();                        // 0x1404d98f0

private:
    enum { kStateActive = 1 };       // for SetStateMask
    enum { kMenuSuspended = 0x20 };  // for SetMenuFlagMask

    void StateStart();   // 0x1404d9610
    void StateSelect();  // 0x1404d93e0
    void StateEnd();     // folded: 0x1404d8f10

    DArtOptionUI* m_option240;
    int m_index248;
    std::vector<int*> m_values250;
    int m_decide_guide268;   // while the cursor is on the button
    int m_setting_guide26c;  // while it is on a setting
};
static_assert(sizeof(DArtOptionPlaySetting) == 0x270, "end of the guides");
} } }
