#pragma once

namespace XG {
namespace Game {
namespace Battle {

// Handle returned by Common::RequestFile. Only the slots used by callers are
// named (GUESS names); the implementation lives in the file system. Some older
// units call these slots through a local callHandle<Result, slot> helper.
// RoomSearchBg::Create (0x14067fda0) needs a real virtual call here: the
// function-pointer form schedules the following Create arguments differently.
class CharacterFileHandle {
public:
    virtual int IsFailed() const = 0;         // [0]
    virtual int IsLoaded() const = 0;         // [1]
    virtual int vf02() = 0;                   // [2] int result observed in Sound callers
    virtual void vf03() = 0;                  // [3]
    virtual const void* GetData() const = 0;  // [4]
    virtual const char* GetPathBuffer() const = 0;  // [5] GUESS name, inferred path query
    virtual void vf06() = 0;                  // [6] reserved, contract unknown
    virtual unsigned int GetSize() const = 0;  // [7]
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
