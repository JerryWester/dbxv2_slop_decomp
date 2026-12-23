#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

class IChara;

// Puts the feet of a character on the ground (XG::IkCharacter). The class has
// no RTTI. GUESS: all names. Fighters (Battle::MobObj11B8) and the lobby
// characters (LobbyCharaUnk600) own one.
class CharaIk {
public:
    // The part around the IkCharacter that is known from here.
    struct State {
        int m_unk00;
        int m_enable04;                 // +0x004
        unsigned char m_pad008[0x24c];
        int m_restart254;               // +0x254, set when the character was placed somewhere
    };
    struct Holder {
        Holder();                       // 0x14029f090
        ~Holder();                      // 0x14029f0a0
        void Setup(IChara* chara);      // 0x14029f0f0

        State* m_state00;
    };

    CharaIk();                          // 0x1402a0790
    ~CharaIk();                         // 0x1402a07b0
    void Setup(IChara* chara, int kind);  // 0x1402a0800, kind 1 changes the state
    void Restart();                     // 0x1402a08c0
    void SetEnable(int enable);         // 0x1402a08e0

private:
    int m_unk00;       // +0x00 1
    int m_unk04;       // +0x04
    Holder* m_holder08;  // +0x08 owned
};

void ChangeIkState(CharaIk::State* state);  // 0x1402a0280, only declared (GUESS: name)

}  // namespace Common
}  // namespace Game
}  // namespace XG
