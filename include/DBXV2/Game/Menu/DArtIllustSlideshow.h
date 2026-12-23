#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBase.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class DArtOptionPlaySetting;
class DArtOptionUI;

// Chosen in the option panel, which writes the indices of the choices.
struct DArtIllustPlaySetting {
    enum PlayTime { kOnce, kEndless = 4 };  // between them an index for minutes
    enum Order { kInOrder, kReversed, kShuffled };
    DArtIllustPlaySetting();   // 0x1404cc650
    ~DArtIllustPlaySetting();  // called by the art book menu, folded with others
    int play_time;
    int order;
    int interval;
};
static_assert(sizeof(DArtIllustPlaySetting) == 12, "three choices");

// Shows pictures of the digital art book one after another: keeps the list, the
// times, the fade and the button guide, while the viewer shows the pictures.
// RTTI names Single<DArtIllustSlideshow> and OggyBase (+0x50) as the parents.
// GUESS: method and member names.
class DArtIllustSlideshow : public Common::Procedure::Single<DArtIllustSlideshow>, public OggyBase {
public:
    // The settings belong to the caller.
    explicit DArtIllustSlideshow(DArtIllustPlaySetting* setting);  // 0x1404caa00
    ~DArtIllustSlideshow() override;                  // 0x1404cabf0, ??_G 0x1404cad30
    int vf07() override;                              // 0x1404cb540
    void vf09(float elapsed) override;                // 0x1404cc570
    void vf11(Eva::EmDrawContext* context) override;  // 0x1404caea0
    void vf12() override;                             // 0x1404caf60

    void CreateGuide();                      // 0x1404cbf00
    void OpenSetting(DArtOptionUI* option);  // 0x1404cc2e0
    int IsSettingStarted();                  // 0x1404cb590
    void Suspend();                          // 0x1404cc3d0
    void Resume();                           // 0x1404cbd20

    // Both return the picture to show now, -1 without one.
    int Start(const std::vector<int>& pictures);  // 0x1404cc040
    int Next();                                   // 0x1404cb070
    int GetPicture() const;                       // 0x1404cb040

    int Stop();                 // 0x1404cbcb0, 0 if it cannot stop now
    void OnPictureLoaded();     // 0x1404cb600, starts the fade to the picture
    int IsActive();             // 0x1404cb580
    int IsNextRequested();      // 0x1404cae40, until Next is called
    int HasStarted();           // 0x1404cae90, the first picture was faded in
    int IsEnding();             // 0x1404cb4c0
    int TakeEndNotice();        // 0x1404cb460, 1 once after the end began

    void StartFade(int is_out);  // 0x1404cbf70
    int FinishFade();            // 0x1404cb4d0, 1 once when the fade is over

    void ShowGuide();        // 0x1404cafc0
    void HideGuide();        // 0x1404caee0
    void ToggleGuide();      // 0x1404cc530
    int IsGuideHidden();     // 0x1404cb5f0
    int IsGuideShown();      // 0x1404cae50, neither hidden nor waiting
    int TakeGuideChange();   // 0x1404cb5b0, 1 once after IsGuideShown changed

private:
    enum {  // for SetStateMask
        kSettingOpen = 1,
        kActive = 2,
        kStopping = 4,
        kNextRequest = 8,
        kFading = 0x10,
        kGuideHidden = 0x20,
        kGuideReady = 0x40,
        kGuideChanged = 0x80,
        kGuideStarted = 0x100,
        kGuideFirst = 0x200,
        kSuspended = 0x400,
        kStarted = 0x800,
        kEnding = 0x1000,
        kEndNotice = 0x2000,
    };

    int CreateSetting();  // 0x1404cb100
    void Shuffle();       // 0x1404cbdd0
    // For kGuideHidden and kGuideReady: notes whether IsGuideShown changed.
    void SetGuideState(int mask, int enabled);  // 0x1404cc470
    void ChangeGuide(int guide);  // expanded in its callers
    int IsLastPicture() const;    // expanded in its caller
    void Close();                 // expanded in its caller

    void StateSettingStart();  // 0x1404cbb00
    void StateSetting();       // 0x1404cbc00
    void StateWait();          // folded: 0x14001f580, does nothing
    void StateFadeIn();        // 0x1404cb840
    void StateShow();          // 0x1404cb650
    void StateFadeOut();       // 0x1404cb9a0
    void StateEnd();           // 0x1404cb700

    struct PlayTimes { float minutes[5]; };
    struct Intervals { float seconds[3]; };

    unsigned char m_unknown228[8];  // not set by the constructor
    DArtIllustPlaySetting* m_play_setting230;
    PlayTimes m_play_times238;
    Intervals m_intervals24c;
    float m_picture_fade_out_time258;  // seconds, as the six below
    float m_picture_fade_in_time25c;
    float m_fade_out_time260;
    float m_fade_in_time264;
    float m_sound_fade_time268;
    float m_guide_first_time26c;
    float m_guide_time270;
    std::vector<int> m_pictures278;
    unsigned int m_index290;
    float m_elapsed294;          // since the start
    float m_picture_elapsed298;  // since the picture is shown
    float m_guide_elapsed29c;
    DArtOptionPlaySetting* m_setting2a0;
    ButtonGuide* m_guide2a8;
    int m_guide_id2b0;
};
static_assert(sizeof(DArtIllustSlideshow) == 0x2c0, "end of the guide");
} } }
