#pragma once
#include "Eva/EmSprite.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {

// Measures with the performance counter. GUESS: all names.
class AdvertiseTimer {
public:
    void Start();
    void Stop();  // 0x1404dd5a0
    float GetMilliseconds() const;

private:
    long long m_start;
    long long m_end;
    long long m_ticks;
    float m_milliseconds;
};

// Shows the logos at the start of the game, one after the other, each with a fade in and a fade
// out. The class name is from RTTI. GUESS: all other names.
class Advertise : public Job::Helper {
public:
    Advertise();                             // 0x1404dcd00
    ~Advertise();                            // 0x1404dd250
    void Release();                          // 0x1404dd2e0
    void Draw(Eva::EmDrawContext* context);  // 0x1404dd300
    int IsFinished();                        // 0x1404dd600
    void Update();                           // 0x1404dd610

private:
    enum { kLogoNone = -1, kLogoCount = 8, kLogoFinished = 999 };
    enum State { kStateStart, kStateFadeIn, kStateShow, kStateFadeOut };

    void LoadJob(Job::HandlePrefix* job);  // 0x1404dd6c0
    void SelectNext();                     // 0x1404dd8c0
    void StartTimer(float duration);       // 0x1404dd8f0
    void UpdateLogo();                     // 0x1404dd930

    int m_logo18;
    int m_state1c;
    Battle::CharacterFileTable m_files20;
    Sprite::Sprite* m_sprite40;
    Eva::IEmSpriteContainer* m_sprites48;
    Eva::EmTextureContainer* m_textures50;
    float m_show_time58;
    float m_remaining5c;
    float m_elapsed60;
    float m_duration64;
    float m_rate68;  // remaining part of the duration
    AdvertiseTimer m_timer70;
    int m_is_skipped90[kLogoCount];  // depends on the language
    int m_is_fade_drawn_b0;
    Eva::EmColor32 m_fade_color_b4;
};
static_assert(sizeof(Advertise) == 0xb8, "allocation in Logo");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
