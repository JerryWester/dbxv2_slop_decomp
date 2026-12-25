#pragma once
#include <array>
#include <list>
#include <unordered_map>
#include <vector>
#include "Game/Vfx/Effect.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmObject.h"
#include "XG/Singleton.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmMaterialContainer;
class EmMotion;
class EmObject;
struct EmObjectCompiled;
class EmTextureContainer;
}  // namespace Eva

namespace Game {
namespace Vfx {

// Creation descriptor passed to Object::Create (0x140959760), 0xb0 bytes.
struct alignas(16) ObjectDesc {
    ObjectDesc()
        : m_vec50(Eva::EmMathConst::vOne),
          m_unk64(0),
          m_param6c(0),
          m_motions() {}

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

class VfxObjectMaterialColorMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    VfxObjectMaterialColorMCbFunctor() {
        for (size_t i = 0; i < m_color.size(); ++i) {
            m_color[i] = 1.0f;
        }
    }
    void SetColor(float r, float g, float b, float a) {
        m_color[3] = a;
        m_color[0] = r;
        m_color[1] = g;
        m_color[2] = b;
    }
    int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) override;

    std::array<float, 4> m_color;  // 0x08..0x18
};

class ObjectBoundingTraverser : public Eva::IEmObjectTraverser {
public:
    explicit ObjectBoundingTraverser(Eva::EmDrawContext* context) : m_context(context) {}
    void VisitMeshGroup(Eva::EmMeshGroup* mesh_group, const Eva::EmObjectCompiledPair* pair) override;
    void VisitModel(Eva::EmModel* model, const Eva::EmObjectCompiledPair* pair) override;
    void VisitModelGroup(Eva::EmModelGroup* model_group, const Eva::EmObjectCompiledPair* pair) override;

    Eva::EmDrawContext* m_context;  // 0x08
};

class ObjectCompiledManager : public Singleton<ObjectCompiledManager> {
public:
    ObjectCompiledManager();
    virtual ~ObjectCompiledManager() {
        m_free_indices.clear();
        m_pending_release.clear();
        for (Eva::EmObjectCompiled*& buf : m_buffers) {
            if (buf != nullptr) {
                buf->Uninstantiate();
                buf = nullptr;
            }
        }
    }

    unsigned int Alloc(unsigned int max_nodes, unsigned int max_groups, unsigned int max_materials);
    void ReleaseHandle(const unsigned int& handle);
    void Flush();
    Eva::EmObjectCompiled* Get(const unsigned int& handle) const;

    static Eva::EmObjectCompiled* GetBuffer(const unsigned int& handle) {
        if (ObjectCompiledManager* mgr = GetInstancePtr()) {
            return mgr->Get(handle);
        }
        return nullptr;
    }

    std::vector<Eva::EmObjectCompiled*> m_buffers;  // 0x08
    std::list<unsigned int> m_pending_release;      // 0x20
    std::list<unsigned int> m_free_indices;         // 0x30
};

class Object : public Effect {
public:
    Object();
    virtual ~Object();

    void vf00() override;
    void Update() override;
    void vf02(void* arg) override;
    void DebugDraw(Eva::EmDrawContext* context) override;
    EffectSfix32 vf11(void* owner, int id) override;
    EffectSfix32 vf12(void* owner, int id) override;
    int IsActive() const override { return m_object != nullptr; }
    void vf20(void* a, void* b) override {
        Clear();
        Effect::vf20(a, b);
        IsActive();
    }
    void vf21(const Eva::EmMatrix& matrix, int flag) override;
    void Release() override;
    void vf27(float alpha) override;
    void SetMotion(unsigned int id, const EffectSfix32& frame) override;

    void Create(const ObjectDesc* desc);
    void InitPool(int max_nodes, int max_groups, int max_materials);
    Eva::EmObject* GetEmObject() const;

    void DestroySelf() {
        if (m_color_cb != nullptr) {
            delete m_color_cb;
            m_color_cb = nullptr;
        }
        Release();
        Effect::vf00();
        Clear();
    }

    Eva::EmObject* m_object;                      // 0x190
    Eva::EmMaterialContainer* m_material;         // 0x198
    Eva::EmTextureContainer* m_texture;           // 0x1a0
    std::array<Eva::EmMotion*, 2> m_motions;      // 0x1a8
    std::array<unsigned int, 2> m_compiled_handles;  // 0x1b8
    int m_compiled_index;                         // 0x1c0
    unsigned int m_motion_id;                     // 0x1c4
    EffectSfix32 m_fix_frame;                     // 0x1c8
    EffectSfix32 m_max_frame;                     // 0x1cc
    VfxObjectMaterialColorMCbFunctor* m_color_cb; // 0x1d0
    int m_decal_id;                               // 0x1d8
    std::unordered_map<int, int> m_unk1e0;        // 0x1e0..0x220
    float m_alpha;                                // 0x220
    unsigned char m_pad224[0x0c];                 // 0x224..0x230
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
