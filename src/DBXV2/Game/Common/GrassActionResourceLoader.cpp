// XG::Game::Common::GrassActionResourceLoader
#include "XG/Heap.h"
#include "Game/Common/GrassActionResourceLoader.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/Scene.h"

namespace XG {
namespace Game {
namespace Common {

namespace {

inline void ReleaseHandles(Battle::CharacterFileHandle** handles) {
    for (int i = 0; i < 2; ++i) {
        if (handles[i] != nullptr) {
            ReleaseFile(handles[i]);
        }
        handles[i] = nullptr;
    }
}

inline int CheckHandlesLoaded(Battle::CharacterFileHandle* const* handles) {
    int loaded = 1;
    for (int i = 0; i < 2; ++i) {
        if (loaded == 1) {
            loaded = (handles[i] != nullptr) ? handles[i]->IsLoaded() : 0;
        }
    }
    return loaded;
}

}  // namespace

GrassActionResourceLoader::GrassActionResourceLoader() {
    m_handles[0] = nullptr;
    m_handles[1] = nullptr;
}

inline GrassActionResourceLoader::~GrassActionResourceLoader() {
    ReleaseHandles(m_handles);
}

int GrassActionResourceLoader::IsLoaded() const {
    return CheckHandlesLoaded(m_handles);
}

void GrassActionResourceLoader::Load() {
    ReleaseHandles(m_handles);
    const char* paths[2] = {
        "./data/lighting/wind_flat.emb",
        "./data/lighting/wind_noise.emb",
    };
    for (unsigned int i = 0; i < 2; ++i) {
        m_handles[i] = RequestFile(paths[i], 1, 0x80);
    }
}

void GrassActionResourceLoader::Release() {
    ReleaseHandles(m_handles);
}

int GrassActionResourceLoader::SetResource(Scene* scene) {
    if (scene == nullptr || !CheckHandlesLoaded(m_handles)) {
        return 0;
    }
    const void* resources[2];
    for (unsigned int i = 0; i < 2; ++i) {
        resources[i] = m_handles[i]->GetData();
    }
    return scene->SetResourceGrassAction(resources, 2);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
