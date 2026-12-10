#pragma once
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {

namespace Common {

class OggyBase {
public:
    OggyBase();
    virtual ~OggyBase();

protected:
    unsigned char m_common_oggy_pad[0x1a8];  // 0x008..0x1af (total base size 0x1b0)
};

}  // namespace Common

namespace Menu {

class OggyBase : public Common::OggyBase {
public:
    OggyBase();
    virtual ~OggyBase();

protected:
    bool m_unk1b0;                              // 0x1b0
    int m_unk1b4;                               // 0x1b4
    Battle::CharacterFileTable m_char_files;    // 0x1b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
