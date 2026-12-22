#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Eva { class EmDrawContext; }

namespace Game {
namespace Menu { class ButtonGuide; }

namespace ContontoTV {

// Full screen view of the running programme: fades the game out and the
// programme in, shows the button guide on demand and fades back when closed.
// RTTI: Screen : Procedure::Single<Screen> : SingleBase. GUESS: member names.
class Screen : public Common::Procedure::Single<Screen> {
public:
    enum Phase {
        kPhase_Open = 0,
        kPhase_Close = 1,
        kPhase_Idle = 2,
    };

    Screen();             // 0x1402fd010
    ~Screen() override;  // 0x1402fd0a0, inline in the .cpp

    void Draw(Eva::EmDrawContext* ctx);  // 0x1402fd1b0
    void Close();                        // 0x1402fd410
    void Reset();                        // 0x1402fd470
    int GetCurrentStep() const;          // 0x1402fd510
    int IsClosed() const;                // 0x1402fd520
    int IsCovering() const;              // 0x1402fd550
    void SetPhase(int phase);            // 0x1402fd590
    void Open();                         // 0x1402fd630
    void Update(float elapsed);          // 0x1402fd730

private:
    void StateClose();     // 0x1402fd780
    void UpdateFadeIn();   // 0x1402fd880
    void UpdateFadeOut();  // 0x1402fd930
    void StateOpen();      // 0x1402fd9f0

    void ChangePhase(int phase);
    void DeleteGuide();
    void ShowGuide(int page);

    Menu::ButtonGuide* m_guide;       // +0x48
    float m_guide_time;               // +0x50, time left before the guide hides
    int m_phase;                      // +0x54
    unsigned int m_fade_sub_scene;    // +0x58, the fade's own priority while this one is set
    unsigned int m_fade_user;         // +0x5c
};
static_assert(sizeof(Screen) == 0x60, "Screen size");

}  // namespace ContontoTV
}  // namespace Game
}  // namespace XG
