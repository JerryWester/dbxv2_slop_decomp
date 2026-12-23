#pragma once
// The walk over the models of a skeleton. No export has this code: DBXV2.exe holds it expanded in
// each place that draws a skeleton with a renderer of its own or with ModelRenderer, whose Visit
// functions are private. So it stood in a header. GUESS: names, and that it was one template.
#include "Eva/MaterialManager.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/ModelRenderer.h"
#include "Eva/Skeleton.h"

namespace XG {
namespace Eva {

struct SkeletonWalk {
    // 0 when the renderer refuses a model.
    template <class Renderer>
    static int Walk(const Skeleton* skeleton, Renderer& renderer) {
        const auto end = skeleton->m_models.end();
        for (auto it = skeleton->m_models.begin(); end != it; ++it) {
            const Model* model = it->second.model;
            if (!renderer.Visit(model)) return 0;
            size_t group_num = model->m_group_count;
            for (size_t i = 0; i < group_num; ++i) {
                const ModelGeometryGroup* group = model->m_groups[i];
                if (!group) continue;
                int index = renderer.Visit(group);
                if (index < 0) continue;
                const ModelGeometry* geometry = group->m_geometries[index];
                if (!geometry) continue;
                renderer.Visit(geometry);
                size_t mesh_num = geometry->mesh_group_count;
                for (size_t k = 0; k < mesh_num; ++k) {
                    const ModelMeshGroup* mesh = geometry->mesh_groups[k];
                    if (mesh) renderer.Visit(mesh);
                }
            }
        }
        return 1;
    }
    // For a renderer that is told the slot of each model (Game/Common/ModelDraw).
    template <class Renderer>
    static int WalkSlots(const Skeleton* skeleton, Renderer& renderer) {
        const auto end = skeleton->m_models.end();
        for (auto it = skeleton->m_models.begin(); end != it; ++it) {
            const Model* model = it->second.model;
            renderer.SetPart(it->first);
            if (!renderer.Visit(model)) return 0;
            for (size_t i = 0, group_num = model->m_group_count; i < group_num; ++i) {
                const ModelGeometryGroup* group = model->m_groups[i];
                if (!group) continue;
                int index = renderer.Visit(group);
                if (index < 0) continue;
                const ModelGeometry* geometry = group->m_geometries[index];
                if (!geometry) continue;
                renderer.Visit(geometry);
                for (size_t k = 0, mesh_num = geometry->mesh_group_count; k < mesh_num; ++k) {
                    const ModelMeshGroup* mesh = geometry->mesh_groups[k];
                    if (mesh) renderer.Visit(mesh);
                }
            }
            renderer.ClearPart();
        }
        return 1;
    }
    // For visitors that change the parts: all geometries, not one of each group.
    template <class Visitor>
    static int WalkAll(Skeleton* skeleton, Visitor& visitor) {
        if (!visitor.Visit(skeleton)) return 0;
        const auto end = skeleton->m_models.end();
        for (auto it = skeleton->m_models.begin(); end != it; ++it) {
            Model* model = it->second.model;
            if (!visitor.Visit(model)) return 0;
            for (size_t i = 0, group_num = model->m_group_count; i < group_num; ++i) {
                ModelGeometryGroup* group = model->m_groups[i];
                if (!group) continue;
                if (!visitor.Visit(group)) return 0;
                for (size_t j = 0, geometry_num = group->m_geometry_count; j < geometry_num; ++j) {
                    ModelGeometry* geometry = group->m_geometries[j];
                    if (!geometry) continue;
                    if (!visitor.Visit(geometry)) return 0;
                    size_t mesh_num = geometry->mesh_group_count;
                    for (size_t k = 0; k < mesh_num; ++k) {
                        ModelMeshGroup* mesh = geometry->mesh_groups[k];
                        if (!mesh) continue;
                        if (!visitor.Visit(mesh)) return 0;
                        size_t part_num = mesh->mesh_count;
                        for (size_t n = 0; n < part_num; ++n) {
                            ModelMesh* part = mesh->meshes[n];
                            if (part && !visitor.Visit(part)) return 0;
                        }
                    }
                }
            }
        }
        return 1;
    }
    template <class Visitor>
    static int WalkMaterials(MaterialManager* manager, Visitor& visitor);
    static void Finish(Skeleton* skeleton, EmDrawContext& context, const EmMatrix& matrix) {
        skeleton->renderPost(context, matrix);
    }
};

template <class Visitor>
int SkeletonWalk::WalkMaterials(MaterialManager* manager, Visitor& visitor) {
    if (!visitor.Visit(manager)) return 0;
    unsigned int num = manager->material_count;
    for (unsigned int i = 0; i < num; ++i) {
        if (!visitor.Visit(&manager->materials[i])) return 0;
    }
    return 1;
}

}  // namespace Eva
}  // namespace XG
