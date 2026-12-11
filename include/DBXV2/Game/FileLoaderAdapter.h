#pragma once
// XG::Game::FileLoaderAdapter: the game's implementation of the render_pass
// FileLoaderInterface. Every slot forwards to the Battle::CharacterFileTable
// it owns, so render_pass loads its files through the game's file table.

#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/FileLoaderInterface.h"

namespace XG {
namespace Game {

class FileLoaderAdapter : public Common::FileLoaderInterface {
public:
    explicit FileLoaderAdapter(int count);                          // 0x1402cf500
    virtual ~FileLoaderAdapter() = default;                         // deleting: 0x1402cf530
    virtual void Request(int index, const char* path, int enable);  // [1] 0x1402cf570
    // [2]-[5] are "add rcx, 8; jmp" thunks that the linker folded with other
    // classes' identical copies (0x14029ab40, 0x14029ab30, 0x140113d60, 0x140114cb0).
    virtual void Execute();                                         // [2]
    virtual int IsCompleted();                                      // [3]
    virtual const void* GetData(int index);                         // [4]
    virtual void ReleaseData(int index);                            // [5]

    Battle::CharacterFileTable m_files;  // +0x08 (0x20)
};

}  // namespace Game
}  // namespace XG
