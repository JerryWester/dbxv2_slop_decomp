#pragma once
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

class ScrFade : public Singleton<ScrFade> {
public:
    struct Color {
        Color() {}
        explicit Color(unsigned int c);

        union {
            unsigned int rgba;
            struct {
                unsigned char r, g, b, a;
            };
        };
    };

    ScrFade();

    unsigned int GetAlpha() const;
    float GetDuration() const;
    int IsDrawable() const;
    int IsFadeInFinished() const;
    int IsFadeOutFinished() const;
    void Render();
    void SetAlpha(unsigned int alpha);
    void SetColor(const Color& color);
    void SetSubScene(unsigned int sub_scene);  // ICF 0x14017ab20 (+0x14 setter); GUESS: name
    unsigned int GetSubScene() const;          // ICF 0x1400431e0; GUESS: name
    void SetPriorityUser(unsigned int user);   // ICF 0x14017ab80; GUESS: name
    unsigned int GetPriorityUser() const;      // ICF 0x14017aae0; GUESS: name
    void SetEnable(int enable);                // ICF 0x14007d760; GUESS: name
    int GetEnable() const;                     // ICF 0x140043140; GUESS: name
    int GetMode() const;                       // ICF 0x1401131a0; GUESS: name
    int GetState() const;                      // ICF 0x1402a6bb0; GUESS: name
    void SetDuration(float duration);
    void SetAlphaFloat(float alpha);
    void StartFadeIn();
    void StartFadeOut();
    void Stop();
    void Update();

    int m_enable;                  // 0x08
    Color m_color;                 // 0x0c
    unsigned int m_draw_color;     // 0x10
    unsigned int m_sub_scene;      // 0x14
    unsigned int m_priority_user;  // 0x18
    int m_mode;                    // 0x1c
    int m_state;                   // 0x20
    float m_elapsed;               // 0x24
    float m_duration;              // 0x28
    int m_pad2c;                   // 0x2c
};

static_assert(sizeof(ScrFade) == 0x30, "ScrFade size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
