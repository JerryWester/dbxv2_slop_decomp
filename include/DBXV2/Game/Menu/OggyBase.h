#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include <list>

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {

namespace Common {

class OggyBase {
public:
    // Both counts are forwarded by menu constructors; names are inferred.
    OggyBase(int file_count, int slot_count);
    virtual ~OggyBase();
    void vf04();

protected:
    std::list<void*> m_list08;               // 0x008..0x017
    unsigned char m_common_oggy_pad[0x198];  // 0x018..0x1af (total base size 0x1b0)
};

}  // namespace Common

namespace Menu {

class OggyBase : public Common::OggyBase {
public:
    // Both counts are forwarded by menu constructors; names are inferred.
    OggyBase(int file_count, int slot_count);
    virtual ~OggyBase();
    void vf11(Eva::EmDrawContext* ctx);

protected:
    bool m_unk1b0;                              // 0x1b0
    int m_unk1b4;                               // 0x1b4
    Battle::CharacterFileTable m_char_files;    // 0x1b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
