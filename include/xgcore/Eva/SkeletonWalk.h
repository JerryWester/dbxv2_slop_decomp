#pragma once
// The walk over the models of a skeleton. No export has this code: DBXV2.exe holds it expanded in
// each place that draws a skeleton with a renderer of its own or with ModelRenderer, whose Visit
// functions are private. So it stood in a header. GUESS: names, and that it was one template.
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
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
    static void Finish(Skeleton* skeleton, EmDrawContext& context, const EmMatrix& matrix) {
        skeleton->renderPost(context, matrix);
    }
};

}  // namespace Eva
}  // namespace XG
