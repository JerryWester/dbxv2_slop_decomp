#pragma once
#include "Eva/EmMath.h"
#include "Game/Lobby/CSingleton.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmTextureContainer;
class IEmSpriteNode;
}

namespace Game {
namespace Lobby {

// The marks above the players of a lobby who are busy: a sprite at a place in
// the world for each. The class name is from RTTI (vtable 0x141097918); member
// and method names are guesses.
class CIconPlayerWorking : public CSingleton<CIconPlayerWorking> {
public:
    enum { ICON_COUNT = 20 };

    CIconPlayerWorking();                                          // 0x1404475f0
    inline ~CIconPlayerWorking() override;                         // expanded in ??_G 0x1404477d0
    void SetKind(const int& icon, const int& kind);                // 0x1404478c0
    void Setup();                                                  // 0x1404479d0
    int Add(int kind);                                             // 0x140447ac0, -1: all are in use
    void SetPosition(const int& icon, const Eva::EmVector& position);  // 0x140447c20
    void Remove(const int& icon);                                  // 0x140447c50
    void Update(const float* elapsed);                             // 0x140447c70, also hands the sprites on for drawing

private:
    enum Flag {
        FLAG_UPDATED = 1,
        FLAG_PLACED = 2
    };

    inline void ResetIcon(unsigned int icon);

    Eva::EmTextureContainer* m_textures08;       // +0x008
    Eva::IEmSpriteNode* m_nodes10[ICON_COUNT];   // +0x010
    Eva::EmVector m_positions_b0[ICON_COUNT];    // +0x0b0
    int m_is_used1f0[ICON_COUNT];                // +0x1f0
    unsigned char m_flags240[ICON_COUNT];        // +0x240 Flag
    int m_kinds254[ICON_COUNT];                  // +0x254 -1: none yet
    int m_is_drawn2a4;                           // +0x2a4
    int m_is_updated2a8;                         // +0x2a8
    Monitor m_monitor2b0;                        // +0x2b0 for m_is_used1f0
};
static_assert(sizeof(CIconPlayerWorking) == 0x2e0, "CIconPlayerWorking size, by its members");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
