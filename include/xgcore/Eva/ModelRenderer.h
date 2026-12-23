#pragma once

#include "Eva/EmDrawContext.h"
#include "Eva/EmModel.h"

namespace XG {
namespace GE {
class VertexBuffer;
}

namespace Eva {

class EmMaterial;
class MaterialManager;
class Model;
class ModelGeometry;
class ModelGeometryGroup;
class ModelMeshGroup;
class ModelMeshGroupCore;

// GUESS: field names. One per-instance vertex stream for a whole model.
struct InstancedRenderingParam {
    GE::VertexBuffer* buffer;    // 0x00
    unsigned int instance_count;  // 0x08
    int declaration;              // 0x0c  instanced variant of the vertex declaration, -1 the plain one
};

struct RendererBaseTag {};
struct RendererInstancedTag {};

struct RendererBaseTraits {
    typedef RendererBaseTag Tag;
};
struct RendererInstancedTraits {
    typedef RendererInstancedTag Tag;
};

// Walks a model and draws it into one context. The context's texture and
// material switches are saved on construction and restored on destruction.
// Field names are GUESSES. Both instantiations share the same layout.
template <class Traits>
class XGCORE_API ModelRenderer {
public:
    typedef typename Traits::Tag Tag;

    // node_matrices: model-space matrix per node, for rigid geometry.
    // palette: skinning matrices; with them the node matrices stay unused.
    ModelRenderer(EmDrawContext& context, const EmMatrix& world, int node_count, const EmMatrix* node_matrices,
                  const EmMatrix* palette);
    ModelRenderer(EmDrawContext& context, const EmMatrix& world, const InstancedRenderingParam* instancing,
                  int node_count, const EmMatrix* node_matrices, const EmMatrix* palette);
    ~ModelRenderer();

    int Visit(const Model* model);

private:
    friend struct SkeletonWalk;
    int Visit(const ModelGeometryGroup* group);
    void Visit(const ModelGeometry* geometry);
    void Visit(const ModelMeshGroup* group);

    int TestFrustumCulling(const ModelMeshGroupCore* core, EmVector& out);
    void SetMaterial(const ModelMeshGroup* group, const ModelMeshGroupCore* core, EmMaterial*& material,
                     unsigned int& result);
    void SetTexture(const ModelMeshGroup* group, const EmMaterial* material);
    void SetVertexDeclaration(const ModelMeshGroupCore* core);
    void SetVertexDeclarationImpl(const ModelMeshGroupCore* core, RendererBaseTag);
    void SetVertexDeclarationImpl(const ModelMeshGroupCore* core, RendererInstancedTag);
    void DrawMeshGroup(const ModelMeshGroup* group, const ModelMeshGroupCore* core, const unsigned int& result,
                       const EmCullMode& cull, const EmCullMode& back_cull);
    void DrawMesh(const EmPrimitiveType& type, const unsigned int& vertex_count, const unsigned int& primitive_count,
                  const unsigned int& result, const EmCullMode& cull, const EmCullMode& back_cull);
    void DrawMeshImpl(const EmPrimitiveType& type, const unsigned int& vertex_count,
                      const unsigned int& primitive_count, const unsigned int& result, const EmCullMode& cull,
                      const EmCullMode& back_cull, RendererBaseTag);
    void DrawMeshImpl(const EmPrimitiveType& type, const unsigned int& vertex_count,
                      const unsigned int& primitive_count, const unsigned int& result, const EmCullMode& cull,
                      const EmCullMode& back_cull, RendererInstancedTag);

    EmDrawContext& m_context;                   // 0x000
    EmShaderContext& m_shader_context;          // 0x008
    EmGeDeviceContext& m_ge_device_context;     // 0x010
    EmMatrix m_world;                           // 0x020
    int m_node_count;                           // 0x060
    const EmMatrix* m_node_matrices;            // 0x068
    const EmMatrix* m_palette;                  // 0x070
    EmMatrix m_local_world;                     // 0x080
    EmMatrix m_culling_view;                    // 0x0c0
    EmFrustum m_culling_frustum;                // 0x100
    int m_culling_enable;                       // 0x128
    int m_palette_enable;                       // 0x12c
    int m_material_enable;                      // 0x130
    int m_texture_enable;                       // 0x134
    const MaterialManager* m_materials;         // 0x138
    const InstancedRenderingParam* m_instancing;  // 0x140
};

}  // namespace Eva
}  // namespace XG
