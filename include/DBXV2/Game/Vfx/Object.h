#pragma once
#include "Game/Vfx/Effect.h"

namespace XG {
namespace Eva {
class EmMaterialContainer;
class EmMotion;
class EmObject;
class EmTextureContainer;
}  // namespace Eva

namespace Game {
namespace Vfx {

// Creation descriptor passed to Object::Create (0x140959760), 0xb0 bytes.
struct alignas(16) ObjectDesc {
    ObjectDesc()
        : m_vec50(Eva::EmMathConst::vOne),
          m_unk64(0),
          m_param6c(0) {
        m_motions[0] = nullptr;
        m_motions[1] = nullptr;
    }

    unsigned int m_unk00;                 // 0x00
    unsigned int m_pad04;                 // 0x04
    const SpawnEntry* m_entry;            // 0x08
    void* m_unk10;                        // 0x10
    float m_unk18;                        // 0x18
    unsigned int m_pad1c;                 // 0x1c
    Eva::EmVector m_position;             // 0x20
    Eva::EmVector m_vec30;                // 0x30
    Eva::EmVector m_vec40;                // 0x40
    Eva::EmVector m_vec50;                // 0x50
    unsigned short m_flags;               // 0x60
    unsigned short m_pad62;               // 0x62
    unsigned int m_unk64;                 // 0x64
    int m_unk68;                          // 0x68
    unsigned int m_param6c;               // 0x6c
    void* m_unk70;                        // 0x70
    void* m_pad78;                        // 0x78
    Eva::EmObject* m_object;              // 0x80
    Eva::EmMaterialContainer* m_material; // 0x88
    Eva::EmTextureContainer* m_texture;   // 0x90
    Eva::EmMotion* m_motions[2];          // 0x98..0xa8
    void* m_padA8;                        // 0xa8..0xb0
};

class Object : public Effect {
public:
    Object();
    virtual ~Object();

    void Create(const ObjectDesc* desc);
    void InitPool(int max_nodes, int max_groups, int max_materials);

    unsigned char m_pad190[0xa0];  // 0x190..0x230
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
