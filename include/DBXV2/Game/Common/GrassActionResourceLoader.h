#pragma once

namespace XG {
namespace Game {

namespace Battle {
class CharacterFileHandle;
}

namespace Common {

class Scene;

class GrassActionResourceLoader {
public:
    GrassActionResourceLoader();
    virtual ~GrassActionResourceLoader();

    int IsLoaded() const;
    void Load();
    void Release();
    int SetResource(Scene* scene);

    Battle::CharacterFileHandle* m_handles[2];  // 0x08..0x18
};

static_assert(sizeof(GrassActionResourceLoader) == 0x18, "GrassActionResourceLoader size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
