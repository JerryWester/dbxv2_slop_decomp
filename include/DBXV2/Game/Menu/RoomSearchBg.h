#pragma once
#include "Job/Helper.h"

namespace XG {
class Monitor;
namespace Eva {
class EmTextureContainer;
class IEmSpriteNode;
class IEmSpriteBatch;
}  // namespace Eva
namespace Game {
namespace Battle {
class CharacterFileHandle;
}
namespace Menu {

// RTTI 0x1410e5598: RoomSearchBg with the nonpolymorphic Job::Helper base at
// +0x08; the vtable has only the deleting destructor. The room-search menu
// (0x140432d50, 0x140432e20, 0x1404338d0, 0x14043d370) constructs it and calls
// Load; 0x14043dc8d drives the rest. Animated SEARCHBG sprite with a locked
// fade state. Size 0x68 (GUESS from the last member).
class RoomSearchBg : public Job::Helper {
public:
    RoomSearchBg();
    virtual ~RoomSearchBg();

    void Create(int priority);      // 0x14067fda0
    int IsCreated();                // 0x14067ff30
    void Destroy();                 // 0x14067ff40
    void FadeOut(float duration);   // 0x14067ffe0
    int IsLoaded();                 // 0x140680080
    void Load();                    // 0x1406800d0
    int IsFadeOutDone();            // 0x140680140
    int IsFadingOut();              // 0x1406801b0
    int IsFadeInDone();             // 0x140680220
    int IsFadingIn();               // 0x140680290
    void FadeIn(float duration);    // 0x140680530

private:
    void Draw(Job::HandlePrefix* job);    // 0x140680300, job queue 0x17
    void Update(Job::HandlePrefix* job);  // 0x1406803e0, job queue 0x13

    // Shared tail of the constructor, destructor and Load.
    void Release();

    Battle::CharacterFileHandle* m_ems20;   // +0x20: SEARCHBG.ems
    Battle::CharacterFileHandle* m_emb28;   // +0x28: SEARCHBG.emb
    Eva::EmTextureContainer* m_textures30;  // +0x30
    Eva::IEmSpriteNode* m_node38;           // +0x38
    Eva::IEmSpriteBatch* m_batch40;         // +0x40
    int m_priority48;                       // +0x48: draw priority user value
    int m_fade_in4c;                        // +0x4c: 0 fades out, 1 fades in
    float m_duration50;                     // +0x50
    float m_time54;                         // +0x54
    int m_visible58;                        // +0x58: set by Update when alpha > 0
    Monitor* m_monitor60;                   // +0x60: guards the fade state
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
