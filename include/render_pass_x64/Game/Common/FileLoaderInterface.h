#pragma once
// XG::Game::Common::FileLoaderInterface: asynchronous file loads the game
// hands to render_pass. GUESS: method names, from how MassiveParticlesInterface
// uses the slots.

namespace XG {
namespace Game {
namespace Common {

class FileLoaderInterface {
public:
    virtual ~FileLoaderInterface() = default;
    virtual void Request(int index, const char* path, int enable) = 0;  // [1]
    virtual void Execute() = 0;                                         // [2]
    virtual int IsCompleted() = 0;                                      // [3]
    virtual const void* GetData(int index) = 0;                         // [4]
    virtual void ReleaseData(int index) = 0;                            // [5]
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
