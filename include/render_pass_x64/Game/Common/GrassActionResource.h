#pragma once
// XG::Game::Common::GrassActionResource: owns the texture container of the
// grass action (the wind noise and the precomputed action map).
namespace XG {
namespace Eva { class EmTextureContainer; }
namespace Game {
namespace Common {

// The textures of the grass action (the wind noise and the combined map).
class GrassActionResource {
public:
    GrassActionResource();
    ~GrassActionResource();
    void Release();
    int SetResource(const void** resources, unsigned int num);
    Eva::EmTextureContainer* GetTextureContainer();

    Eva::EmTextureContainer* m_container;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
