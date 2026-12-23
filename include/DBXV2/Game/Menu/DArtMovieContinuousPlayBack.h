#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBase.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class DArtOptionPlaySetting;
class DArtOptionUI;

// Chosen in the option panel, which writes the indices of the choices.
struct DArtMoviePlaySetting {
    enum Order { kInOrder, kReversed, kShuffled };
    int is_looped;
    int order;
};
static_assert(sizeof(DArtMoviePlaySetting) == 8, "two choices");

// Plays movies of the digital art book one after another: keeps the list, the
// fade and the button guide, while the viewer plays the movies. RTTI names
// Single<DArtMovieContinuousPlayBack> and OggyBase (+0x50) as the parents.
// GUESS: method and member names.
class DArtMovieContinuousPlayBack : public Common::Procedure::Single<DArtMovieContinuousPlayBack>, public OggyBase {
public:
    // The settings belong to the caller.
    explicit DArtMovieContinuousPlayBack(DArtMoviePlaySetting* setting);  // 0x1404d07f0
    ~DArtMovieContinuousPlayBack() override;         // 0x1404d0970, ??_G 0x1404d0ab0
    int vf07() override;                             // 0x1404d1340
    void vf09(float elapsed) override;               // 0x1404d1ee0
    void vf11(Eva::EmDrawContext* context) override;  // 0x1404d0bc0
    void vf12() override;                            // 0x1404d0e00

    void CreateGuide();                     // 0x1404d1b00
    void OpenSetting(DArtOptionUI* option);  // 0x1404d1db0

    // Both return the movie to play now, -1 without one.
    int Start(const std::vector<int>& movies);  // 0x1404d1b60
    int Next();                                 // 0x1404d0f00
    int GetMovie() const;                       // 0x1404d0ed0

    int Stop();             // 0x1404d18f0, 0 if it cannot stop now
    void OnMovieLoad();     // 0x1404d14d0
    void OnMovieStart();    // 0x1404d1540
    void OnMovieEnd();      // 0x1404d1400
    int IsActive();         // 0x1404d13f0
    int IsLastMovie();      // 0x1404d12a0, 0 if it is not active

    void RequestFade(int is_out);  // 0x1404d1990
    int IsFading();                // 0x1404d1290
    int FinishFade();              // 0x1404d1210, 1 once when the fade is over

    void ClearGuide();   // 0x1404d0cc0
    void ShowGuide();    // 0x1404d0e60
    void HideGuide();    // 0x1404d0d90
    void ToggleGuide();  // 0x1404d1ea0
    // Folded with functions of the slide show. GUESS: the meaning is open; the
    // viewer takes no input while the first is not 0.
    int sub_1404cb5f0();
    int sub_1404cae90();

private:
    enum {  // for SetStateMask
        kActive = 1,
        kStopping = 2,
        kFadeOutRequest = 4,
        kFadeInRequest = 8,
        kFading = 0x10,
        kGuideHidden = 0x20,
        kUnknown40 = 0x40,
        kUnknown80 = 0x80,
        kGuideStarted = 0x100,
        kGuideFirst = 0x200,
        kMovieStarted = 0x400,
        kEnding = 0x800,
    };

    int CreateSetting();     // 0x1404d0f90
    void Close();            // 0x1404d0d00
    void Shuffle();          // 0x1404d19d0
    int IsEndReached();      // 0x1404d1380
    // GUESS: changes a state bit and moves the button guide.
    void sub_1404cc470(int mask, int enabled);  // folded

    void StateSettingStart();  // 0x1404d1770
    void StateSetting();       // 0x1404d1850
    void StateWaitLoad();      // 0x1404d15e0
    void StatePlay();          // 0x1404d1710
    void StateEnd();           // 0x1404d1680

    unsigned char m_unknown228[8];  // not set by the constructor
    DArtMoviePlaySetting* m_play_setting230;
    float m_fade_out_time238;   // seconds, as the four below
    float m_fade_in_time23c;
    float m_sound_fade_time240;
    float m_guide_first_time244;
    float m_guide_time248;
    std::vector<int> m_movies250;
    unsigned int m_index268;
    float m_guide_elapsed26c;
    DArtOptionPlaySetting* m_setting270;
    ButtonGuide* m_guide278;
};
static_assert(sizeof(DArtMovieContinuousPlayBack) == 0x280, "end of the guide");
} } }
