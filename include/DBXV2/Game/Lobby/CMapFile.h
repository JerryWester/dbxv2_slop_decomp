#pragma once

#include "XG/MapFile.h"

namespace XG {
namespace Game {
namespace Battle {
class CharacterFileHandle;
}
namespace Lobby {

// The map file of a lobby, read through the file system of the game. All
// queries answer 0 without a file.
// RTTI: XG::Game::Lobby::CMapFile, vtable 0x141089f48. Slot names see XG::MapFile.
class CMapFile : public MapFile {
public:
    explicit CMapFile(const char* path);              // 0x1403fe700
    virtual ~CMapFile();                              // 0x1403fe750 (deleting)
    virtual MapFile* vf01(const char* path) override;  // 0x1403fe8b0, opens another file
    virtual void vf02() override;                     // 0x14019b2f0, folded; not read
    virtual void vf03() override;                     // 0x14019b2f0
    virtual const void* vf04() override;              // 0x1403fe7e0
    virtual const void* vf05() override;              // 0x1403fe7e0 (folded with vf04)
    virtual int vf06() override;                      // 0x1403fe820
    virtual const char* vf07() override;              // 0x1403fe800
    virtual int vf08() override;                      // 0x1403fe840
    virtual int vf09() override;                      // 0x1403fe7b0
    virtual int vf10() override;                      // 0x1403fe890

private:
    Battle::CharacterFileHandle* m_file;  // +0x08
};

static_assert(sizeof(CMapFile) == 0x10, "allocation in vf01");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
