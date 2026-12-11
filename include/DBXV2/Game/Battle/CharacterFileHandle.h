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
    virtual void vf02() = 0;                  // [2]
    virtual void vf03() = 0;                  // [3]
    virtual const void* GetData() const = 0;  // [4]
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
