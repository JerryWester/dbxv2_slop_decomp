#pragma once

#include <cstring>
#include <unordered_map>
#include <vector>

#include "Eva/EmDrawContext.h"
#include "Eva/EmModel.h"
#include "Game/Common/ModelDraw.h"

namespace XG {
namespace Eva {
class EmMaterial;
class EmMaterialContainer;
class MaterialManager;
class Model;
class ModelGeometry;
class ModelGeometryGroup;
class ModelMeshGroup;
class ModelMeshGroupCore;
}  // namespace Eva

namespace Game {
namespace Common {

// The game's own copy of Eva::ModelRenderer, in two kinds. The layout up to +0x140 is that of the
// xgcore class. GUESS: all names, and that one template made both kinds: their equal functions are
// folded in the game, and the material functions get an empty tag as last argument, as in xgcore.
struct RendererMotionTag {};    // the matrices of the last frame, and hidden materials
struct RendererMaterialTag {};  // the materials of another container

struct RendererMotionTraits {
    typedef RendererMotionTag Tag;
};
struct RendererMaterialTraits {
    typedef RendererMaterialTag Tag;
};

// What the first kind reads at +0x140.
struct RendererMotionParam {
    typedef std::unordered_map<int, int> MaterialGroups;  // material -> group bits

    RendererMotionParam(const ModelDrawParam::Previous& previous, const std::vector<MaterialGroups>* groups_,
                        int group_mask_)
        : prev_world(previous.world), prev_global(previous.global), prev_skin(previous.skin), groups(groups_),
          part_groups(nullptr), group_mask(group_mask_), unk70(Eva::EmMathConst::mIdentity),
          prev_local_world(Eva::EmMathConst::mIdentity), unkf0(nullptr) {}

    Eva::EmMatrix prev_world;                   // +0x00
    const Eva::EmMatrix* prev_global;           // +0x40
    const Eva::EmMatrix* prev_skin;             // +0x48
    const std::vector<MaterialGroups>* groups;  // +0x50  one per body part
    const MaterialGroups* part_groups;          // +0x58  of the part that is drawn
    int group_mask;                             // +0x60
    Eva::EmMatrix unk70;                        // the renderer does not use it
    Eva::EmMatrix prev_local_world;             // +0xb0
    const void* unkf0;                          // the renderer does not use it
};
static_assert(offsetof(RendererMotionParam, prev_local_world) == 0xb0, "RendererMotionParam layout");

struct RendererMaterialSource {
    Eva::EmMaterialContainer* materials;
};

template <class Traits>
class ModelRenderer {
public:
    typedef typename Traits::Tag Tag;

    // For the first kind.
    ModelRenderer(Eva::EmDrawContext& context, const Eva::EmMatrix& world, int node_count,
                  const Eva::EmMatrix* node_matrices, const Eva::EmMatrix* palette, RendererMotionParam& motion)
        : m_context(context), m_shader_context(*context.GetShaderContext()),
          m_ge_device_context(*context.GetGeDeviceContext()), m_world(world), m_node_count(node_count),
          m_node_matrices(node_matrices), m_palette(palette), m_local_world(Eva::EmMathConst::mIdentity),
          m_culling_view(Eva::EmMathConst::mIdentity), m_culling_frustum(), m_culling_enable(0),
          m_palette_enable(0) {
        m_material_enable = m_context.GetMaterialEnable();
        m_texture_enable = m_context.GetTextureEnable();
        m_motion = &motion;
        m_materials = nullptr;
        m_source = nullptr;
        memset(&m_culling_frustum, 0, sizeof(m_culling_frustum));
    }
    // For the second kind.
    ModelRenderer(Eva::EmDrawContext& context, const Eva::EmMatrix& world, int node_count,
                  const Eva::EmMatrix* node_matrices, const Eva::EmMatrix* palette, const RendererMaterialSource& source)
        : m_context(context), m_shader_context(*context.GetShaderContext()),
          m_ge_device_context(*context.GetGeDeviceContext()), m_world(world), m_node_count(node_count),
          m_node_matrices(node_matrices), m_palette(palette), m_local_world(Eva::EmMathConst::mIdentity),
          m_culling_view(Eva::EmMathConst::mIdentity), m_culling_frustum(), m_culling_enable(0),
          m_palette_enable(0) {
        m_material_enable = m_context.GetMaterialEnable();
        m_texture_enable = m_context.GetTextureEnable();
        m_source = &source;
        m_materials = nullptr;
        m_motion = nullptr;
        memset(&m_culling_frustum, 0, sizeof(m_culling_frustum));
    }

    // The part whose material groups count from here on.
    void ClearPart();
    void SetPart(unsigned int part);

    int Visit(const Eva::Model* model);
    int Visit(const Eva::ModelGeometryGroup* group);  // the geometry to draw, negative for none
    void Visit(const Eva::ModelGeometry* geometry);
    int Visit(const Eva::ModelMeshGroup* group);  // 0 when nothing was drawn

private:
    // 0 when the group is not drawn.
    int SetMaterial(const Eva::ModelMeshGroup* group, const Eva::ModelMeshGroupCore* core, Eva::EmMaterial*& material,
                    unsigned int& result);
    int SetMaterialImpl(const Eva::ModelMeshGroup* group, const Eva::ModelMeshGroupCore* core,
                        Eva::EmMaterial*& material, unsigned int& result, RendererMotionTag);
    int SetMaterialImpl(const Eva::ModelMeshGroup* group, const Eva::ModelMeshGroupCore* core,
                        Eva::EmMaterial*& material, unsigned int& result, RendererMaterialTag);
    void SetTexture(const Eva::ModelMeshGroup* group, const Eva::EmMaterial* material);
    void DrawMeshGroup(const Eva::ModelMeshGroup* group, const Eva::ModelMeshGroupCore* core,
                       const unsigned int& result, const Eva::EmCullMode& cull, const Eva::EmCullMode& back_cull);

    Eva::EmDrawContext& m_context;                // 0x000
    Eva::EmShaderContext& m_shader_context;       // 0x008
    Eva::EmGeDeviceContext& m_ge_device_context;  // 0x010
    Eva::EmMatrix m_world;                        // 0x020
    int m_node_count;                             // 0x060
    const Eva::EmMatrix* m_node_matrices;         // 0x068
    const Eva::EmMatrix* m_palette;               // 0x070
    Eva::EmMatrix m_local_world;                  // 0x080
    Eva::EmMatrix m_culling_view;                 // 0x0c0
    Eva::EmFrustum m_culling_frustum;             // 0x100
    int m_culling_enable;                         // 0x128
    int m_palette_enable;                         // 0x12c
    int m_material_enable;                        // 0x130
    int m_texture_enable;                         // 0x134
    const Eva::MaterialManager* m_materials;      // 0x138
    RendererMotionParam* m_motion;                // 0x140  null in the second kind
    const RendererMaterialSource* m_source;       // 0x148  only read in the second kind
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
