#pragma once
#include <stdexcept>  // std::string; <string> itself changes what cl expands in Request

namespace XG {
namespace Eva {
class EmTextureContainer;
}  // namespace Eva

namespace Game {
namespace Battle {
class CharacterFileHandle;
}  // namespace Battle

namespace Common {

// Texture file resource wrapper (0x48 bytes).
// Methods: ctor 0x1402cfcd0, dtor 0x1402cfda0, Release 0x1402cfdd0,
// Update 0x1402cfeb0, Request 0x1402d0070.
class TextureResource {
public:
    TextureResource();
    virtual ~TextureResource();

    void Release();
    void Update();
    void Request(const char* path, int a, int b);

    std::string m_path;                 // 0x08..0x28
    unsigned int m_unk28;               // 0x28
    unsigned int m_pad2c;               // 0x2c
    Battle::CharacterFileHandle* m_file; // 0x30
    Eva::EmTextureContainer* m_texture; // 0x38
    int m_state;                        // 0x40
    int m_pad44;                        // 0x44
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
