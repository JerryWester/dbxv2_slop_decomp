#pragma once
#include <deque>
#include <string>
#include "Game/Battle/HudMessageObserver.h"
#include "Game/Battle/HudText.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Sprite {
class Sprite;
}
namespace Battle {

// Message lines of the battle display, shown one after the other. The class
// name comes from the RTTI. GUESS: member and method names.
class HudMessage : public HudMessageListener {
public:
    enum { SPRITE_NUM = 2 };

    HudMessage();                                   // 0x1401d8150
    ~HudMessage() override;                         // 0x1401d8320
    void OnRequest(HudMessageRequest& request) override;  // 0x1401d8570

    void DrawMessage(Eva::EmDrawContext* context);  // 0x1401d8480
    void DrawSprites();                          // 0x1401d8490
    void Clear();                                // 0x1401d8600
    void Add(const wchar_t* text);               // 0x1401d8690
    void Bind(void* provider, void* auxiliary);  // 0x1401d8870
    void Update(float frames);                   // 0x1401d8940

private:
    void UpdateMessage(float frames);  // 0x1401d8bd0
    void Release();

    Sprite::Sprite* m_sprites[SPRITE_NUM];  // +0x20, frame and text
    int m_nodes[SPRITE_NUM];                // +0x30
    std::deque<std::wstring> m_messages;    // +0x38
    HudText m_text;                         // +0x60
    float m_time;                           // +0xd0, since the message was opened
    Monitor m_monitor;                      // +0xd8
};
static_assert(sizeof(HudMessage) == 0x100, "HudMessage");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
