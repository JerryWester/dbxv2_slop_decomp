// XG::Game::Common::GrassActionResource (render_pass_x64.dll).
#include "Game/Common/GrassActionResource.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

GrassActionResource::GrassActionResource() : m_container(nullptr) {}

GrassActionResource::~GrassActionResource() {
    if (m_container) {
        m_container->Uninstantiate();
        m_container = nullptr;
    }
}

void GrassActionResource::Release() {
    if (m_container) {
        m_container->Uninstantiate();
        m_container = nullptr;
    }
}

int GrassActionResource::SetResource(const void** resources, unsigned int num) {
    if (resources && !m_container) {
        m_container = EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        for (unsigned int i = 0; i < num; ++i) m_container->CreateAdd(resources[i], 0, 0);
        return 1;
    }
    return 0;
}

EmTextureContainer* GrassActionResource::GetTextureContainer() { return m_container; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
