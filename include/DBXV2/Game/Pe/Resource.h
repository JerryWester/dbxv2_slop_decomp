#pragma once
#include "Game/Battle/CharacterFileHandle.h"

namespace XG {
namespace Game {
namespace Pe {

// GUESS: name. The shared file of the effects and the sampler they draw with.
class Resource {
public:
    Resource();
    ~Resource();
    void Load();
    int IsLoaded() const { return m_file != nullptr ? m_file->IsLoaded() : 1; }

private:
    Battle::CharacterFileHandle* m_file;  // 0x00
    unsigned int m_sampler;               // 0x08
};
static_assert(sizeof(Resource) == 0x10, "Pe::Resource size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
