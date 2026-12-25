#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include <cstring>

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {
// Animated sprite background shared by the menus: two layers of up to five
// sprites. Menu::Main owns one; the versus loading screens, SelectStage and
// SelectCharacter use others. RTTI shows no base class. GUESS: method, member
// and enumerator names.
class CmnBg {
public:
    enum Kind {
        kNone = -1,
        kCommon,       // CMNBG
        kLobby,        // CMNLOBYBG
        kAvatarMake,   // AVATARMAKEBG, AVATARMAKECHARA
        kHeroSelect,   // HEROSELECT_BG
        kTenkaichi,    // TENKAICHI_BG
        kTenkaichi2,   // TENKAICHI_BG2
        kTtlVs,        // TTL_BG_VS
        kOsq,          // OSQ_BG
        kFes,          // FES_BG
        kKindCount
    };
    enum { kLayerCount = 2, kSpriteCount = 5, kFileCount = 4 };

    CmnBg();           // 0x140660ad0
    virtual ~CmnBg();  // expanded in ??_G 0x140660b60

    void Draw(Eva::EmDrawContext* context, const float* position);  // 0x140660bb0
    int IsLayerEnabled(int layer) const;                            // 0x140660d00
    int IsPlaying() const;                                          // 0x140660d20, first layer only
    // Returns the frame of the layer's first sprite whatever `sprite` is.
    float GetFrame(int layer, int sprite) const;       // 0x140660d80
    int GetNode(int layer, int sprite) const;          // 0x140660db0
    int Setup();                                       // 0x140660de0, nonzero once ready
    void Finalize();                                   // 0x140660fb0
    void SetLayerEnabled(int layer, int enabled);      // 0x140661080
    void SetFrame(int layer, float frame, int sprite);  // 0x140661100, other indices set all sprites
    void SetNode(int layer, int sprite, int node);     // 0x140661190
    void Play();                                       // 0x1406611b0
    void Load(int kind);                               // 0x140661250
    void Update(float delta);                          // 0x1406612f0, the time is not used
    int GetKind() const;                               // shares 0x140046ee0

private:
    struct Layer {
        Layer() : container(nullptr), textures(nullptr), enabled(1) {
            std::memset(sprites, 0, sizeof(sprites));
            for (int i = 0; i < kSpriteCount; ++i) {
                nodes[i] = -1;
            }
        }
        Eva::IEmSpriteContainer* container;     // +0x00
        Eva::EmTextureContainer* textures;      // +0x08
        Sprite::Sprite* sprites[kSpriteCount];  // +0x10
        int nodes[kSpriteCount];                // +0x38, node drawn by each sprite, -1 = none
        int enabled;                            // +0x4c
    };

    Battle::CharacterFileTable m_files;  // +0x08, two .ems and two .emb
    int m_kind;                          // +0x28
    Layer m_layers[kLayerCount];         // +0x30
};
static_assert(sizeof(CmnBg) == 0xd0, "observed member range");
}}}  // namespace XG::Game::Menu
