#pragma once
#include "Game/Common/CharaIkBody.h"
#include "Game/Common/CharaIkHolder.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

class IChara;

// Puts the feet of a character on the ground. The class has no RTTI. GUESS:
// all names. Fighters (Battle::MobObj11B8) and the lobby characters own one.
class CharaIk {
public:
    CharaIk();                          // 0x1402a0790
    ~CharaIk();                         // 0x1402a07b0
    void Setup(IChara* chara, int kind);  // 0x1402a0800, kind 1 takes other collision
    void Restart();                     // 0x1402a08c0
    void SetDisabled(int disabled);     // 0x1402a08e0

    int m_unk00;                 // +0x00 1
    int m_unk04;                 // +0x04
    CharaIkHolder* m_holder08;   // +0x08 owned
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
