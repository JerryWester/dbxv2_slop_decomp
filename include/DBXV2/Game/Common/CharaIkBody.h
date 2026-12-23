#pragma once

namespace XG {
namespace Game {
namespace Common {

class IChara;

// Keeps the feet of a character on the ground with an XG::IkCharacter. The
// class has no RTTI. GUESS: all names.
class CharaIkBody {
public:
    void UseCollision1E();                // 0x1402a0280, only declared
    void SetFootFree(int foot, int free);  // 0x1402a02a0, only declared

    int m_unk00;
    int m_disabled04;               // +0x004 not 0: the feet are left as they are
    unsigned char m_pad008[0x08];
    int m_free_feet10;              // +0x010 a bit per foot that is not put on the ground
    unsigned char m_pad014[0x240];
    int m_restart254;               // +0x254 set when the character was placed somewhere
};

// Owns a CharaIkBody.
class CharaIkHolder {
public:
    CharaIkHolder();                // 0x14029f090
    ~CharaIkHolder();               // 0x14029f0a0
    void Setup(IChara* chara);      // 0x14029f0f0

    CharaIkBody* m_body00;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
