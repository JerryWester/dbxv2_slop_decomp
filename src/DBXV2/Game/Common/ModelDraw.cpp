#include "Game/Common/ModelDraw.h"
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
#include "Game/Common/ModelRenderer.h"
#include "Game/Common/ModelPartSet.h"

namespace XG {
namespace Game {
namespace Common {

int DrawModel(Eva::Skeleton* skeleton, const ModelDrawParam& param) {
    RendererMotionParam source(param.previous, param.groups, param.pass);
    ModelRenderer<RendererMotionTraits> renderer(*param.context, param.world, skeleton->m_node_count,
                                                 skeleton->m_global_matrices, skeleton->m_skin_matrices, source);
    return Eva::SkeletonWalk::WalkSlots(skeleton, renderer);
}

int CharaResourceBase::AddColorFade(Eva::IEmColorFadeEngine* const& engine) {
    for (std::pair<const int, ModelPartSet*> entry : m_part_sets) {
        ModelPartSet* set = entry.second;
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

int CharaResourceBase::RemoveColorFade(Eva::IEmColorFadeEngine* const& engine) {
    for (std::pair<const int, ModelPartSet*> entry : m_part_sets) {
        ModelPartSet* set = entry.second;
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
