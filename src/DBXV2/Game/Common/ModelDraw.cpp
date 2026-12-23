#include "Game/Common/ModelDraw.h"
#include <cstring>
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/IEmColorFadeEngine.h"
#include "Eva/Model.h"
#include "Eva/ModelRenderer.h"
#include "Eva/Skeleton.h"
#include "Eva/SkeletonMotioner.h"
#include "Eva/SkeletonWalk.h"
#include "Game/Common/AttachResource.h"
#include "Game/Common/Chara.h"
#include "Game/Common/ModelPartResource.h"

namespace XG {
namespace Game {
namespace Common {

// The renderer of the characters: ModelRenderer that skips the materials of other passes and
// also has the matrices of the previous frame. The layout is that of ModelRenderer up to
// +0x140. GUESS: names; the functions belong to another unit.
struct CharaModelRenderer {
    struct Source {
        Source(const ModelDrawParam::Previous& previous_, const ModelDrawParam::MaterialGroups* groups_, int pass_)
            : previous_world(previous_.world), previous_global(previous_.global), previous_skin(previous_.skin),
              groups(groups_), current(nullptr), pass(pass_),
              m_unk70(Eva::EmMathConst::mIdentity), m_unkb0(Eva::EmMathConst::mIdentity), m_unkf0(nullptr) {}

        Eva::EmMatrix previous_world;
        const Eva::EmMatrix* previous_global;
        const Eva::EmMatrix* previous_skin;
        const ModelDrawParam::MaterialGroups* groups;  // +0x50
        const std::unordered_map<int, int>* current;   // +0x58 of the model that is drawn
        int pass;                                      // +0x60
        Eva::EmMatrix m_unk70;
        Eva::EmMatrix m_unkb0;
        const void* m_unkf0;
    };

    CharaModelRenderer(Eva::EmDrawContext& context, const Eva::EmMatrix& world, int node_num,
                       const Eva::EmMatrix* node_matrices, const Eva::EmMatrix* palette, Source& source)
        : m_context(context), m_shader_context(*context.GetShaderContext()),
          m_ge_device_context(*context.GetGeDeviceContext()), m_world(world), m_node_num(node_num),
          m_node_matrices(node_matrices), m_palette(palette), m_local_world(Eva::EmMathConst::mIdentity),
          m_culling_view(Eva::EmMathConst::mIdentity), m_culling_frustum(), m_culling_enable(0),
          m_palette_enable(0) {
        m_material_enable = m_context.GetMaterialEnable();
        m_texture_enable = m_context.GetTextureEnable();
        m_source = &source;
        m_materials = nullptr;
        m_unk148 = nullptr;
        memset(&m_culling_frustum, 0, sizeof(m_culling_frustum));
    }
    void Begin(unsigned int slot);                     // 0x1402a7aa0
    void End();                                        // 0x1402a7a90
    int Visit(const Eva::Model* model);                // 0x1402a7fd0
    int Visit(const Eva::ModelGeometryGroup* group);   // 0x1402a80c0
    void Visit(const Eva::ModelGeometry* geometry);    // 0x1402a8460
    void Visit(const Eva::ModelMeshGroup* group);      // 0x1402a8140

    Eva::EmDrawContext& m_context;                // +0x000
    Eva::EmShaderContext& m_shader_context;       // +0x008
    Eva::EmGeDeviceContext& m_ge_device_context;  // +0x010
    Eva::EmMatrix m_world;                        // +0x020
    int m_node_num;                               // +0x060
    const Eva::EmMatrix* m_node_matrices;         // +0x068
    const Eva::EmMatrix* m_palette;               // +0x070
    Eva::EmMatrix m_local_world;                  // +0x080
    Eva::EmMatrix m_culling_view;                 // +0x0c0
    Eva::EmFrustum m_culling_frustum;             // +0x100
    int m_culling_enable;                         // +0x128
    int m_palette_enable;                         // +0x12c
    int m_material_enable;                        // +0x130
    int m_texture_enable;                         // +0x134
    const Eva::MaterialManager* m_materials;      // +0x138
    Source* m_source;                             // +0x140
    const void* m_unk148;                         // +0x148
};

int DrawModel(Eva::Skeleton* skeleton, const ModelDrawParam& param) {
    CharaModelRenderer::Source source(param.previous, param.groups, param.pass);
    CharaModelRenderer renderer(*param.context, param.world, skeleton->m_node_count, skeleton->m_global_matrices,
                                skeleton->m_skin_matrices, source);
    return Eva::SkeletonWalk::WalkSlots(skeleton, renderer);
}

int CharaUnk30::AddColorFade(Eva::IEmColorFadeEngine* const& engine) {
    for (std::pair<const int, CharaPartSet*> entry : m_part_sets) {
        CharaPartSet* set = entry.second;
        if (set == nullptr) continue;
        for (int i = 0; i < 10; ++i) {
            if (set->m_parts[i] == nullptr) continue;
            ModelPartResource* part = set->m_parts[i];
            if (Eva::Model* model = reinterpret_cast<CharaSub370*>(part)->GetModel()) {
                if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                    engine->RegisterMaterialCallbacks(materials, 0);
                }
            }
            for (AttachResource* attachment : part->m_attachments) {
                if (attachment == nullptr) continue;
                if (Eva::Skeleton* skeleton = attachment->GetSkeleton()) {
                    if (Eva::Model* model = skeleton->GetModel(0)) {
                        if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                            engine->RegisterMaterialCallbacks(materials, 0);
                        }
                    }
                }
            }
        }
        for (AttachResource* attachment : set->m_attachments) {
            if (attachment == nullptr) continue;
            if (Eva::Skeleton* skeleton = attachment->GetSkeleton()) {
                if (Eva::Model* model = skeleton->GetModel(0)) {
                    if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                        engine->RegisterMaterialCallbacks(materials, 0);
                    }
                }
            }
        }
    }
    return 1;
}

int CharaUnk30::RemoveColorFade(Eva::IEmColorFadeEngine* const& engine) {
    for (std::pair<const int, CharaPartSet*> entry : m_part_sets) {
        CharaPartSet* set = entry.second;
        if (set == nullptr) continue;
        for (int i = 0; i < 10; ++i) {
            if (set->m_parts[i] == nullptr) continue;
            ModelPartResource* part = set->m_parts[i];
            if (Eva::Model* model = reinterpret_cast<CharaSub370*>(part)->GetModel()) {
                if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                    engine->UnregisterMaterialCallbacks(materials);
                }
            }
            for (AttachResource* attachment : part->m_attachments) {
                if (attachment == nullptr) continue;
                if (Eva::Skeleton* skeleton = attachment->GetSkeleton()) {
                    if (Eva::Model* model = skeleton->GetModel(0)) {
                        if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                            engine->UnregisterMaterialCallbacks(materials);
                        }
                    }
                }
            }
        }
        for (AttachResource* attachment : set->m_attachments) {
            if (attachment == nullptr) continue;
            if (Eva::Skeleton* skeleton = attachment->GetSkeleton()) {
                if (Eva::Model* model = skeleton->GetModel(0)) {
                    if (Eva::EmMaterialContainer* materials = model->GetMaterial()) {
                        engine->UnregisterMaterialCallbacks(materials);
                    }
                }
            }
        }
    }
    return 1;
}

int DrawModelShadow(Eva::Skeleton* skeleton, const ModelShadowParam& param) {
    Eva::ModelRenderer<Eva::RendererBaseTraits> renderer(*param.context, param.world, skeleton->m_node_count,
                                                         skeleton->m_global_matrices, skeleton->m_skin_matrices);
    if (!Eva::SkeletonWalk::Walk(skeleton, renderer)) return 0;
    Eva::SkeletonWalk::Finish(skeleton, *param.context, param.world);
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
