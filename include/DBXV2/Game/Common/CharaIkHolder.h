#pragma once

namespace XG {
namespace Game {
namespace Common {

class IChara;
class CharaIkBody;

// Owns a CharaIkBody. The class has no RTTI. GUESS: all names.
class CharaIkHolder {
public:
    CharaIkHolder();                // 0x14029f090
    ~CharaIkHolder();               // 0x14029f0a0
    void Setup(IChara* chara);      // 0x14029f0f0
    void Update(void* unused);      // 0x14029f1a0

    CharaIkBody* m_body00;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
