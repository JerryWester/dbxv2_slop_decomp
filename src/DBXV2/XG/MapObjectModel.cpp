// XG::MapObjectModel: one model of a map object, built of EmObjects or of skeletons.
#include "XG/MapObject.h"

#include <algorithm>

#include "XG/Heap.h"
#include "XG/MapShadow.h"
#include "XG/MapWorld.h"
#include "XG/VectorTransform.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/CharaAttachPhysics.h"
#include "Game/Common/ModelDraw.h"
#include "Game/Common/ModelRenderer.h"

// Last: a Windows macro in it breaks Job/Helper.h.
#include "Eva/EmCamera.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmObject.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmModel.h"
#include "Eva/EmMotion.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/Skeleton.h"
#include "Eva/SkeletonWalk.h"
#include "Game/Common/System/RenderSettings.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
#define MAP_NEW new (nullptr, -1, nullptr)

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

namespace XG {
namespace Game {
namespace Battle {
struct FpfAttachment;
void SetAttachmentMatrix(FpfAttachment* attachment, const Eva::EmMatrix* matrix);  // 0x140354e00
}  // namespace Battle
}  // namespace Game

using Eva::EmMatrix;

// What the renderers of a skeleton take. The three differ in what they use of it.
struct MapSkeletonDraw {
    Eva::EmDrawContext* context;
    const Eva::InstancedRenderingParam* instance;
    EmMatrix matrix;
};
struct MapSkeletonMaterialDraw : MapSkeletonDraw {
    Eva::EmMaterialContainer* materials;  // +0x50, drawn instead of those of the models
};

// The settings of a material before a pass changed them.
struct SavedMaterial {
    unsigned char sort_mask;
    unsigned char blend;
    unsigned char blend_type;
    unsigned char z_write;
    float color[4];
    int no_edge;
    int custom;
};

// Bodies that are not part of this unit; the names carry the address.
void sub_140096320(EmMatrix* out, const EmMatrix* matrix);  // general inverse
int sub_140342b10(int kind);  // the bit of a material flag
int sub_140342b30(Eva::EmDrawContext* context, Eva::EmMaterialContainer* container, int arg3);
void MakeMirror(EmMatrix* out, const Eva::EmVector* plane);  // 0x140318ce0
int sub_14033add0(const Eva::EmVector& center, const Eva::EmVector& arg2, float radius, float arg4);
int sub_14033af40(const Eva::EmVector& center, float radius, float arg3);  // is a sphere out of view. GUESS
int sub_14033b1b0(const MapModelPart& part, float arg2);

static inline void SetPhysicsMatrix(Game::Common::CharaAttachPhysics* physics, const EmMatrix& matrix) {
    Game::Battle::SetAttachmentMatrix(reinterpret_cast<Game::Battle::FpfAttachment*>(physics), &matrix);
}

namespace {

inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}
inline float Length(Eva::EmVector v) {
    Packed q(v);
    return sqrtf(PartX(q) * PartX(q) + PartY(q) * PartY(q) + PartZ(q) * PartZ(q));
}
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) {
    Packed q(a);
    return PartY(q) * b.y + PartX(q) * b.x + PartZ(q) * b.z;
}
inline void Normalize(Eva::EmVector& v) {
    float length = Length(v);
    if (length != 0.0f) v.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v.v);
}

__forceinline void Multiply(EmMatrix& out, const EmMatrix& a, const EmMatrix& b) {
    EmMatrix t = a;
    __m128 b0 = b.r[0], b1 = b.r[1], b2 = b.r[2], b3 = b.r[3];
    for (int i = 0; i < 4; ++i) {
        __m128 x = _mm_set1_ps(t.m[i][0]);
        __m128 y = _mm_set1_ps(t.m[i][1]);
        __m128 z = _mm_set1_ps(t.m[i][2]);
        __m128 w = _mm_set1_ps(t.m[i][3]);
        t.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(w, b3), _mm_mul_ps(z, b2)),
                            _mm_add_ps(_mm_mul_ps(y, b1), _mm_mul_ps(x, b0)));
    }
    out = t;
}

inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix r = a;
    return *Game::Battle::PostMultiplyMatrix(&r, &b);
}

}  // namespace

// The three ways to draw a skeleton.
int DrawWithMaterials(Eva::Skeleton* skeleton, const MapSkeletonMaterialDraw* draw) {
    Game::Common::RendererMaterialSource source = {draw->materials};
    Game::Common::ModelRenderer<Game::Common::RendererMaterialTraits> renderer(
        *draw->context, draw->matrix, skeleton->m_node_count, skeleton->m_global_matrices, skeleton->m_skin_matrices,
        source);
    return Eva::SkeletonWalk::Walk(skeleton, renderer);
}
inline int DrawInstances(Eva::Skeleton* skeleton, const MapSkeletonDraw* draw) {
    Eva::ModelRenderer<Eva::RendererInstancedTraits> renderer(*draw->context, draw->matrix, draw->instance,
                                                              skeleton->m_node_count, skeleton->m_global_matrices,
                                                              skeleton->m_skin_matrices);
    return Eva::SkeletonWalk::Walk(skeleton, renderer);
}
static inline int DrawPlain(Eva::Skeleton* skeleton, const MapSkeletonDraw& draw) {
    Eva::ModelRenderer<Eva::RendererBaseTraits> renderer(*draw.context, draw.matrix, skeleton->m_node_count,
                                                         skeleton->m_global_matrices, skeleton->m_skin_matrices);
    if (!Eva::SkeletonWalk::Walk(skeleton, renderer)) return 0;
    Eva::SkeletonWalk::Finish(skeleton, *draw.context, draw.matrix);
    return 1;
}

// Level of detail 0 and up shows the groups of that level; a negative one hides the part.
void MapObjectModel::SetGroup(const MapModelGroup* parts, int group) {
    const auto end = parts->m_parts.end();
    int flags = 0x20000;
    if (group >= 0) flags = group + 1;
    for (auto it = parts->m_parts.begin(); it != end; ++it) {
        m_model_parts[*it].m_flags = (m_model_parts[*it].m_flags & 0xfffdfff0) | flags;
    }
}
inline void MapObjectModel::SetPartFlag10000() {
    for (MapModelPart& part : m_model_parts) part.m_flags |= 0x10000;
}
inline void MapObjectModel::ClearPartFlag10000() {
    for (MapModelPart& part : m_model_parts) part.m_flags &= ~0x10000;
}

MapObjectModel::MapObjectModel() {
    m_object = nullptr;
    m_nodes.clear();
    m_materials.clear();
    m_node = nullptr;
    m_textures = nullptr;
    m_motions[0] = nullptr;
    m_motions[1] = nullptr;
    m_eva_objects.clear();
    m_skeletons.clear();
    m_draw_object = nullptr;
    m_draw_skeleton = nullptr;
    m_physics_data = nullptr;
    m_physics = nullptr;
    m_channels[0].Init();
    m_channels[1].Init();
    m_unknown1b8 = 0;
    m_node_index = 0;
    m_center = Eva::EmMathConst::vW;
    m_radius = 10.0f;
    m_unknown274 = 1.0f;
    m_local_center = Eva::EmMathConst::vZero;
    m_mirror_flags = 0;
    _mm_storeu_ps(&m_mirror_plane.x, _mm_setzero_ps());
}

MapObjectModel::~MapObjectModel() { Release(); }

static inline bool HasBone(const std::vector<MapObjectModel::NodeBone>& bones, int bone) {
    for (int i = 0; i < static_cast<int>(bones.size()); ++i) {
        if (bones[i].bone == bone) return true;
    }
    return false;
}

// Joins every node of `object` to the bone of the same name, for each node of
// the model. Flag 0x10 says that there is one, 0x20 that it has node flag 0x100000.
void MapObjectModel::BindNodes(MapObject* object, int node_num) {
    m_object = object;
    m_matrix = object->m_matrix;
    m_unknown1b8 &= ~0x30;
    m_node_bones.clear();
    m_draw_bones.clear();
    size_t num = m_nodes.size();
    if (num == 0) return;
    m_node_bones.reserve(num);
    for (unsigned int i = 0; i < m_nodes.size(); ++i) {
        std::vector<NodeBone> bones;
        m_node_bones.push_back(bones);
    }
    if (node_num > 0) {
        for (int i = 0; i < static_cast<int>(m_nodes.size()); ++i) {
            m_node_bones[i].reserve(node_num);
            m_node_bones[i].clear();
        }
        m_draw_bones.reserve(node_num);
        m_draw_bones.clear();
    }
    for (int i = 0; i < static_cast<int>(m_nodes.size()); ++i) {
        MapModelNode* model = m_nodes[i];
        for (int k = 0; MapNode* node = object->sub_140337380(k); ++k) {
            std::string name;
            name = MapModelNode::StripName(node->m_name->c_str());
            int bone = model->FindNode(name.c_str());
            if (bone != -1) {
                std::vector<NodeBone>& bones = m_node_bones[i];
                if (!HasBone(bones, bone)) {
                    NodeBone entry;
                    entry.node = k;
                    entry.bone = bone;
                    entry.part = FindPart(i, bone);
                    bones.push_back(entry);
                    m_unknown1b8 |= 0x10;
                    if (object->sub_140337380(k)->m_flags & 0x100000) m_unknown1b8 |= 0x20;
                }
            }
        }
        model->SetMatrix(model->m_object, m_matrix);
        if (MapModelNode* draw_node = m_node) {
            for (int k = 0; MapNode* node = object->sub_140337380(k); ++k) {
                std::string name;
                name = MapModelNode::StripName(node->m_name->c_str());
                int bone = draw_node->FindNode(name.c_str());
                if (bone != -1 && !HasBone(m_draw_bones, bone)) {
                    NodeBone entry;
                    entry.node = k;
                    entry.bone = bone;
                    entry.part = FindPart(i, bone);
                    m_draw_bones.push_back(entry);
                    m_unknown1b8 |= 0x10;
                    if (object->sub_140337380(k)->m_flags & 0x100000) m_unknown1b8 |= 0x20;
                }
            }
            draw_node->SetMatrix(draw_node->m_object, m_matrix);
        }
    }
}

void MapObjectModel::StartPhysics(int arg) {
    if (m_physics) m_physics->Start(arg);
}

// Adds the shown parts of the model to the shadow map.
int MapObjectModel::AddToShadow(MapShadow* shadow, float height) {
    m_unknown1b8 &= ~0x200;
    if (m_nodes.size() == 0) return 0;
    if (m_nodes[0]->m_object) return shadow->addObject(m_eva_objects[0], 2.5f, height);
    return shadow->addObject(m_skeletons[0], m_matrix, 2.5f, height);
}


// Makes the bodies of the first skeleton, when the model has data for them.
void MapObjectModel::CreatePhysics(MapPhysicsWorld* physics) {
    if (m_physics) {
        delete m_physics;
        m_physics = nullptr;
    }
    if (physics && m_physics_data && m_skeletons.size() && m_skeletons[0]) {
        m_physics = MAP_NEW Game::Common::CharaAttachPhysics(
            reinterpret_cast<Game::Common::CharaWorld778*>(physics), m_skeletons[0], 0, 0, 0);
        m_physics->Setup(m_physics_data->m_content, 1.0f, 0);
        SetPhysicsMatrix(m_physics, m_matrix);
    }
}

void MapObjectModel::ReleasePhysics(int stop) {
    if (m_physics) {
        if (stop) m_physics->Stop(stop);
        delete m_physics;
        m_physics = nullptr;
    }
}

// Whether a part of the object is about to go: broken off, with time left. GUESS.
__forceinline int MapObjectModel::IsFading() const {
    int fading = 0;
    int index = 0;
    for (MapNode* node = m_object->sub_140337380(0); node && !fading; node = m_object->sub_140337380(++index)) {
        if ((node->m_flags & 0x20000000) && node->m_break_body.IsValid()) {
            fading = node->m_breakable == 0 && node->GetBreakTime() > 0.0f;
        }
    }
    return fading;
}

// Draws the EmObjects of the level of detail, or all when each part has its own.
void MapObjectModel::DrawObjects(Eva::EmDrawContext* context, int flags, const float* color,
                                 const MapMaterialState* state, int custom) {
    int node = 0;
    int end = static_cast<int>(m_eva_objects.size());
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    if (!(m_object->m_flags & 4) && m_node_index >= 0) {
        node = m_node_index;
        end = node + 1;
    }
    for (; node < end; ++node) {
        if (!SelectGroups(m_eva_objects[node], node)) continue;
        std::vector<SavedMaterial> saved;
        if (flags & 0x8100) {
            int masked = sub_140342b30(context, m_materials[node]->m_materials, 1) && m_textures;
            if (masked && !custom) continue;
            if (custom) {
                context->SetMaterialEnable(0);
                context->SetTextureContainer(m_textures->GetTextures());
                context->SetTextureEnable(1);
                context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
            } else {
                context->SetTextureEnable(0);
                context->SetMaterialEnable(0);
            }
        } else {
            if (m_textures) {
                context->SetTextureContainer(m_textures->m_textures);
                context->SetTextureEnable(1);
            } else {
                context->SetTextureEnable(0);
            }
            if (m_materials.size() > 0) {
                Eva::EmMaterialContainer* container = m_materials[node]->m_materials;
                context->SetMaterialContainer(container);
                context->SetMaterialEnable(1);
                if (!(flags & 0x10000) && sub_140342b30(context, container, 0)) continue;
                if (flags & 0x800) {
                    if (IsFading()) {
                        int num = container->GetSize();
                        for (int i = 0; i < num; ++i) {
                            Eva::EmMaterial* material = container->GetMaterial(i);
                            Eva::EmContextParameter* parameter = material->GetContextParameter();
                            SavedMaterial old;
                            old.sort_mask = parameter->IsAlphaSortMask();
                            old.blend = parameter->IsAlphaBlend();
                            old.blend_type = parameter->GetAlphaBlendType();
                            old.no_edge = parameter->IsNoEdge();
                            old.custom = parameter->IsCustomFlag(sub_140342b10(2));
                            material->GetParameter(static_cast<Eva::EmShaderParamId>(0x6b), old.color, 4);
                            parameter->SetAlphaSortMaskEnable(state->m_sort_mask == 0);
                            parameter->SetAlphaBlendEnable(state->m_blend);
                            parameter->SetAlphaBlendType(state->m_blend_type);
                            float mixed[4] = {old.color[0] * color[0], old.color[1] * color[1],
                                              old.color[2] * color[2], old.color[3] * color[3]};
                            material->SetParameter(static_cast<Eva::EmShaderParamId>(0x6b), mixed, 4);
                            saved.push_back(old);
                        }
                    } else {
                        int num = container->GetSize();
                        for (int i = 0; i < num; ++i) {
                            Eva::EmMaterial* material = container->GetMaterial(i);
                            Eva::EmContextParameter* parameter = material->GetContextParameter();
                            SavedMaterial old;
                            old.sort_mask = parameter->IsAlphaSortMask();
                            old.blend = parameter->IsAlphaBlend();
                            old.blend_type = parameter->GetAlphaBlendType();
                            old.z_write = parameter->IsZWriteMask();
                            old.no_edge = parameter->IsNoEdge();
                            old.custom = parameter->IsCustomFlag(sub_140342b10(2));
                            material->GetParameter(static_cast<Eva::EmShaderParamId>(0x6b), old.color, 4);
                            parameter->SetAlphaSortMaskEnable(state->m_sort_mask == 0);
                            parameter->SetAlphaBlendEnable(state->m_blend);
                            parameter->SetAlphaBlendType(state->m_blend_type);
                            parameter->SetZWriteMaskEnable(state->m_z_write);
                            float mixed[4] = {old.color[0] * color[0], old.color[1] * color[1],
                                              old.color[2] * color[2], old.color[3] * color[3]};
                            material->SetParameter(static_cast<Eva::EmShaderParamId>(0x6b), mixed, 4);
                            saved.push_back(old);
                        }
                    }
                }
            } else {
                context->SetMaterialEnable(0);
            }
        }
        if (state && state->m_use_identity) {
            EmMatrix matrix;
            m_eva_objects[node]->GetBaseMatrix(matrix);
            m_eva_objects[node]->SetBaseMatrix(Eva::EmMathConst::mIdentity);
            m_eva_objects[node]->Draw(context, static_cast<Eva::EmObjectConfig::DrawMode>(0));
            m_eva_objects[node]->SetBaseMatrix(matrix);
        } else {
            m_eva_objects[node]->Draw(context, static_cast<Eva::EmObjectConfig::DrawMode>(0));
        }
        if (saved.size()) {
            Eva::EmMaterialContainer* container = m_materials[node]->m_materials;
            int num = static_cast<int>(saved.size());
            for (int i = 0; i < num; ++i) {
                const SavedMaterial& old = saved[i];
                Eva::EmMaterial* material = container->GetMaterial(i);
                Eva::EmContextParameter* parameter = material->GetContextParameter();
                parameter->SetAlphaSortMaskEnable(old.sort_mask);
                parameter->SetAlphaBlendEnable(old.blend);
                parameter->SetAlphaBlendType(old.blend_type);
                parameter->SetZWriteMaskEnable(old.z_write);
                parameter->SetNoEdgeEnable(old.no_edge);
                parameter->SetCustomFlagEnable(sub_140342b10(2), old.custom);
                material->SetParameter(static_cast<Eva::EmShaderParamId>(0x6b), old.color, 4);
            }
        }
    }
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

// Draws the skeletons of the level of detail, with changed copies of the materials for pass 0x800.
void MapObjectModel::DrawSkeletons(Eva::EmDrawContext* context, int flags, const float* color,
                                   const MapMaterialState* state, int custom, const MapModelInstances* instances) {
    int node = 0;
    int end = static_cast<int>(m_skeletons.size());
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    if (instances) {
        int index = instances->m_node;
        node = index < 0 ? 0 : index;
        end = index < 0 ? end : index + 1;
    } else if (!(m_object->m_flags & 4) && m_node_index >= 0) {
        node = m_node_index;
        end = node + 1;
    }
    for (; node < end; ++node) {
        if (!instances && !SelectGroups(m_skeletons[node], node) && !(m_object->m_flags & 0xc000)) continue;
        Eva::EmMaterialContainer* copy = nullptr;
        if (flags & 0x8100) {
            int masked = sub_140342b30(context, m_materials[node]->m_materials, 1) && m_textures;
            if (masked && !custom) continue;
            if (custom) {
                context->SetMaterialEnable(0);
                context->SetTextureContainer(m_textures->GetTextures());
                context->SetTextureEnable(1);
                context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
            } else {
                context->SetTextureEnable(0);
                context->SetMaterialEnable(0);
            }
        } else {
            if (m_textures) {
                context->SetTextureContainer(m_textures->m_textures);
                context->SetTextureEnable(1);
            } else {
                context->SetTextureEnable(0);
            }
            if (m_materials.size() > 0) {
                Eva::EmMaterialContainer* container = m_materials[node]->m_materials;
                context->SetMaterialContainer(container);
                context->SetMaterialEnable(1);
                if (!(flags & 0x10000) && sub_140342b30(context, container, 0)) continue;
                if (flags & 0x800) {
                    int fading = IsFading();
                    int num = container->GetSize();
                    copy = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
                    for (int i = 0; i < num; ++i) {
                        Eva::EmMaterial* source = container->GetMaterial(i);
                        source->GetContextParameter();
                        const char* technique = source->GetTechName();
                        copy->CreateAddMaterial(source->GetMaterialName(), technique);
                        copy->CopyMaterial(source);
                        Eva::EmMaterial* material = copy->GetMaterial(i);
                        Eva::EmContextParameter* parameter = material->GetContextParameter();
                        if (!fading) {
                            if (m_object->m_flags & 0x80000) {
                                parameter->SetNoEdgeEnable(parameter->IsNoEdge());
                                parameter->SetCustomFlagEnable(sub_140342b10(2), 0);
                            } else {
                                parameter->SetNoEdgeEnable(0);
                                parameter->SetCustomFlagEnable(sub_140342b10(2), 1);
                            }
                        } else {
                            parameter->SetAlphaSortMaskEnable(state->m_sort_mask == 0);
                            parameter->SetAlphaBlendEnable(state->m_blend);
                            parameter->SetAlphaBlendType(parameter->GetAlphaBlendType());
                            float mixed[4];
                            material->GetParameter(static_cast<Eva::EmShaderParamId>(0x6b), mixed, 4);
                            _mm_storeu_ps(mixed, _mm_mul_ps(_mm_loadu_ps(mixed), _mm_loadu_ps(color)));
                            material->SetParameter(static_cast<Eva::EmShaderParamId>(0x6b), mixed, 4);
                        }
                    }
                }
            } else {
                context->SetMaterialEnable(0);
            }
        }
        if (!instances) {
            if (!copy) {
                MapSkeletonDraw draw;
                const EmMatrix& matrix = state && state->m_use_identity ? Eva::EmMathConst::mIdentity : m_matrix;
                draw.context = context;
                draw.matrix = matrix;
                DrawPlain(m_skeletons[node], draw);
            } else {
                MapSkeletonMaterialDraw draw;
                const EmMatrix& matrix = state && state->m_use_identity ? Eva::EmMathConst::mIdentity : m_matrix;
                draw.context = context;
                draw.matrix = matrix;
                draw.materials = copy;
                DrawWithMaterials(m_skeletons[node], &draw);
            }
        } else {
            MapSkeletonDraw draw;
            draw.context = context;
            draw.instance = instances->m_param;
            draw.matrix = Eva::EmMathConst::mIdentity;
            DrawInstances(m_skeletons[node], &draw);
        }
        if (copy) copy->Uninstantiate();
    }
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

// Collects the resources that the record names from the lists of the map.
void MapObjectModel::Setup(MapWorld* world, const MapModelData* data) {
    std::vector<MapModelNode*> nodes;
    std::vector<MapMaterialResource*> materials;
    int num = data->m_num;
    if (num > 1) {
        for (int i = 0; i < num; ++i) {
            MapModelNode* node = MapWorld::GetItem(world->m_nodes, data->GetNodes()[i]);
            nodes.push_back(node);
            MapMaterialResource* material = MapWorld::GetItem(world->m_materials, data->GetMaterials()[i]);
            materials.push_back(material);
        }
    } else {
        MapModelNode* node = MapWorld::GetItem(world->m_nodes, data->m_nodes);
        MapMaterialResource* material = MapWorld::GetItem(world->m_materials, data->m_materials);
        if (node) nodes.push_back(node);
        if (material) materials.push_back(material);
    }
    const MapMotionData* record = nullptr;
    if (data->m_flags & 0x40) {
        record = static_cast<const MapMotionData*>(world->m_data->GetMotion(data->m_motions[0]));
    }
    MapMotionResource* motion = record ? nullptr : MapWorld::GetItem(world->m_motions, data->m_motions[0]);
    Load(nodes, MapWorld::GetItem(world->m_textures, data->m_textures), materials,
                  MapWorld::GetItem(world->m_nodes, data->m_draw_node), motion,
                  MapWorld::GetItem(world->m_motions, data->m_motions[1]),
                  MapWorld::GetItem(world->m_physics_data, data->m_physics), record);
    if (num > 1) {
        for (int i = 0; i < num; ++i) m_lod_distances.push_back(data->GetDistances()[i]);
    } else if (data->m_distances) {
        m_lod_distances.push_back(data->m_distance);
    } else {
        m_lod_distances.push_back(10000.0f);
    }
    m_unknown1b8 = 0;
    if (data->m_flags & 1) m_unknown1b8 |= 1;
    if ((data->m_flags & 2) && m_textures) m_unknown1b8 |= 2;
    if (data->m_flags & 4) m_unknown1b8 |= 4;
    m_channels[0].flags = (data->m_flags >> 4) & 1;
    m_channels[0].speed = data->m_speeds[0];
    m_channels[0].clip = 0;
    m_channels[0].frame = 0.0f;
    m_channels[0].unknown10 = 0.0f;
    m_channels[0].base_speed = data->m_speeds[0];
    m_channels[0].next_clip = -1;
    m_channels[1].flags = (data->m_flags >> 5) & 1;
    m_channels[1].speed = data->m_speeds[1];
    m_channels[1].clip = 0;
    m_channels[1].frame = 0.0f;
    m_channels[1].unknown10 = 0.0f;
    m_channels[1].base_speed = data->m_speeds[1];
    m_channels[1].next_clip = -1;
}

void MapObjectModel::DrawParts(Eva::EmDrawContext* context, int flags, void* arg3, void* arg4, int custom,
                               void* arg6) {
    if (m_nodes.size() == 0 || (m_unknown1b8 & 0x400)) return;
    context->SetFrustumCullingEnable(m_unknown1b8 & 0x800, nullptr, nullptr);
    if (m_nodes[0]->m_object) {
        DrawObjects(context, flags, static_cast<const float*>(arg3), static_cast<const MapMaterialState*>(arg4), custom);
    } else {
        DrawSkeletons(context, flags, static_cast<const float*>(arg3), static_cast<const MapMaterialState*>(arg4), custom,
                      static_cast<const MapModelInstances*>(arg6));
    }
}

void MapObjectModel::Draw(Eva::EmDrawContext* context, void* arg2) {
    if (m_draw_object) {
        DrawObject(context, 0);
    } else if (m_draw_skeleton) {
        DrawSkeleton(context, 0, arg2);
    } else {
        DrawParts(context, 0x171, nullptr, nullptr, 0, arg2);
    }
}

void MapObjectModel::DrawCustom(Eva::EmDrawContext* context, void* arg2) {
    if (m_draw_object) {
        DrawObject(context, 1);
    } else if (m_draw_skeleton) {
        DrawSkeleton(context, 1, arg2);
    } else {
        DrawParts(context, 0x171, nullptr, nullptr, 1, arg2);
    }
}

// Draws the whole object without materials. A mirror image chooses the side to cull.
void MapObjectModel::DrawObject(Eva::EmDrawContext* context, int textures) {
    Eva::EmObject* object = m_draw_object;
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    context->SetMaterialEnable(0);
    context->SetTextureEnable(textures);
    object->Draw(context, static_cast<Eva::EmObjectConfig::DrawMode>(0));
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void MapObjectModel::DrawSkeleton(Eva::EmDrawContext* context, int textures, void* instance) {
    Eva::Skeleton* skeleton = m_draw_skeleton;
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    context->SetMaterialEnable(0);
    context->SetTextureEnable(textures);
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
    if (instance) {
        MapSkeletonDraw draw;
        draw.context = context;
        draw.instance = static_cast<const MapModelInstances*>(instance)->m_param;
        draw.matrix = Eva::EmMathConst::mIdentity;
        DrawInstances(skeleton, &draw);
    } else {
        Game::Common::DrawModelShadow(skeleton, Game::Common::ModelShadowParam(context, m_matrix));
    }
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

// 0 for a model of EmObjects, 1 for one of skeletons, -1 for an empty one.
int MapObjectModel::GetNodeKind() const {
    if (m_nodes.size() == 0) return -1;
    return m_nodes[0]->m_object == nullptr;
}

int MapObjectModel::GetDrawKind() const {
    if (m_draw_object) return 0;
    if (m_draw_skeleton) return 1;
    if (m_nodes.size() == 0) return -1;
    return m_nodes[0]->m_object == nullptr;
}

int MapObjectModel::HasAnimation() const { return m_clips[0].GetNum() || m_clips[1].GetNum(); }

void MapObjectModel::ClearPass(int arg) {
    m_unknown1b8 &= ~0xf00;
    if (arg) m_unknown1b8 |= 0x800;
    for (MapModelPart& part : m_model_parts) part.m_flags &= ~0x40000;
}

int MapObjectModel::IsUnknownB9a0() const { return m_unknown1b8 & 0x400; }

int MapObjectModel::IsUnknownB9b0() const { return m_unknown1b8 & 0x200; }

int MapObjectModel::IsUnknownB9c0() const { return m_unknown1b8 & 0x100; }

void MapObjectModel::StopPhysics(int arg) {
    if (m_physics) m_physics->Stop(arg);
}

// Starts both animations again.
void MapObjectModel::Restart(MapObject*) {
    if (m_motions[0]) m_channels[0].Restart();
    if (m_motions[1]) m_channels[1].Restart();
    if (Game::Common::CharaAttachPhysics* physics = m_physics) {
        physics->m_rate_changed = 1;
        physics->m_rate110 = 0.0f;
        physics->m_rate114 = 0.0f;
    }
}

// Moves the model. Flag 0x1000 says that the place has changed. The game has this
// written into Update as well.
__forceinline void MapObjectModel::MoveTo(const EmMatrix& matrix) {
    if (!(m_matrix.m[0][0] == matrix.m[0][0] && m_matrix.m[0][1] == matrix.m[0][1] &&
          m_matrix.m[0][2] == matrix.m[0][2] && m_matrix.m[0][3] == matrix.m[0][3] &&
          m_matrix.m[1][0] == matrix.m[1][0] && m_matrix.m[1][1] == matrix.m[1][1] &&
          m_matrix.m[1][2] == matrix.m[1][2] && m_matrix.m[1][3] == matrix.m[1][3] &&
          m_matrix.m[2][0] == matrix.m[2][0] && m_matrix.m[2][1] == matrix.m[2][1] &&
          m_matrix.m[2][2] == matrix.m[2][2] && m_matrix.m[2][3] == matrix.m[2][3] &&
          m_matrix.m[3][0] == matrix.m[3][0] && m_matrix.m[3][1] == matrix.m[3][1] &&
          m_matrix.m[3][2] == matrix.m[3][2] && m_matrix.m[3][3] == matrix.m[3][3])) {
        m_unknown1b8 |= 0x1000;
    }
    m_matrix = matrix;
    sub_140096320(&m_inverse, &matrix);
    for (unsigned int i = 0; i < m_eva_objects.size(); ++i) m_eva_objects[i]->SetBaseMatrix(matrix);
    if (m_draw_object) m_draw_object->SetBaseMatrix(matrix);
    if (m_physics) SetPhysicsMatrix(m_physics, matrix);
}

void MapObjectModel::SetMatrix(const EmMatrix& matrix) { MoveTo(matrix); }

// Takes the place of the object, or its mirror image, and moves the bones with the nodes.
void MapObjectModel::Update(MapObject* object) {
    if (m_nodes.size() == 0) return;
    EmMatrix matrix = object->m_matrix;
    EmMatrix mirror;
    if (m_mirror_flags & 1) {
        MakeMirror(&mirror, &m_mirror_plane);
        Multiply(matrix, object->m_matrix, mirror);
        object = m_object;
    } else {
        mirror = Eva::EmMathConst::mIdentity;
    }
    MoveTo(matrix);
    int num = static_cast<int>(m_nodes.size());
    for (int i = 0; i < num; ++i) {
        const std::vector<NodeBone>& bones = m_node_bones[i];
        int bone_num = static_cast<int>(bones.size());
        for (int k = 0; k < bone_num; ++k) {
            MapNode* node = object->sub_140337380(bones[k].node);
            EmMatrix world;
            Multiply(world, node->m_matrix, mirror);
            int bone = bones[k].bone;
            if (m_eva_objects.size()) {
                EmMatrix local = Multiply(world, m_inverse);
                m_eva_objects[i]->SetLocalMatrix(local, bone);
            } else {
                EmMatrix local = Multiply(world, m_inverse);
                m_skeletons[i]->GetNodeGlobalMatrices()[bone] = local;
            }
        }
    }
}

// The same for the image at the plane; the bones keep the places they have in the object.
void MapObjectModel::MoveMirrored(MapObject* object) {
    if (m_nodes.size() == 0) return;
    EmMatrix matrix = object->m_matrix;
    if (m_mirror_flags & 1) {
        EmMatrix mirror;
        MakeMirror(&mirror, &m_mirror_plane);
        Multiply(matrix, object->m_matrix, mirror);
        object = m_object;
    }
    void* is_object = m_nodes[0]->m_object;
    int num = static_cast<int>(m_node_bones.size());
    if (is_object) {
        for (int i = 0; i < num; ++i) {
            m_eva_objects[i]->SetBaseMatrix(matrix);
            const std::vector<NodeBone>& bones = m_node_bones[i];
            int bone_num = static_cast<int>(bones.size());
            for (int k = 0; k < bone_num; ++k) {
                const NodeBone& bone = bones[k];
                MapNode* node = object->sub_140337380(bone.node);
                m_eva_objects[i]->SetLocalMatrix(node->m_unknown190, bone.bone);
            }
        }
    } else {
        for (int i = 0; i < num; ++i) {
            m_skeletons[i]->ResetNodeLocalTransforms();
            m_skeletons[i]->CalcNodeGlobalTransforms();
            m_skeletons[i]->CalcNodeGlobalMatrices();
            m_skeletons[i]->CalcNodeSkinMatrices(0);
        }
    }
}

// Hides what is out of view: flag 0x400 for the model, 0x40000 for a part.
void MapObjectModel::TestView() {
    m_unknown1b8 &= ~0xf00;
    if (m_object->m_flags & 4) {
        if (!sub_14033af40(m_center, m_radius, 0.0f)) {
            if (m_model_parts.size() > 0) {
                m_unknown1b8 |= 0x700;
                const auto last = m_model_parts.end();
                for (auto p = m_model_parts.begin(); p != last; ++p) {
                    MapModelPart& part = *p;
                    if (part.m_flags & 0xfffa0000) continue;
                    if (sub_14033b1b0(part, 0.0f)) {
                        part.m_flags |= 0x40000;
                    } else {
                        part.m_flags &= ~0x40000;
                        m_unknown1b8 &= ~0x700;
                    }
                }
            }
            return;
        }
    } else if (!sub_14033add0(m_center, m_half_size, m_radius, 0.0f)) {
        return;
    }
    m_unknown1b8 |= 0x700;
}

// 0 if the model casts no shadow into the volume.
int MapObjectModel::TestShadow(MapShadow* shadow) {
    m_unknown1b8 &= ~0x200;
    if (m_object->m_flags & 0x8000) return 1;
    if (m_object->m_flags & 4) {
        const auto last = m_model_parts.end();
        for (auto p = m_model_parts.begin(); p != last; ++p) {
            MapModelPart& part = *p;
            if (part.m_flags & 0xfffa0000) continue;
            if (!shadow->isCullingShadow(Eva::EmVector(part.m_middle.x, part.m_middle.y, part.m_middle.z, 1.0f), part.m_radius)) {
                part.m_flags &= ~0x40000;
            }
        }
    } else if (shadow->isCullingShadow(m_center, m_radius)) {
        m_unknown1b8 |= 0x200;
    }
    if (~(m_unknown1b8 >> 9) & 1) m_unknown1b8 &= ~0xd00;
    return ~(m_unknown1b8 >> 9) & 1;
}

// Hides the parts that a pass does not want, by the state of the nodes that move them.
void MapObjectModel::SelectParts(MapObject* object, int flags, int limit) {
    int mode = flags & 0xc00;
    if (mode) {
        m_unknown1b8 |= 0x400;
    } else {
        m_unknown1b8 &= ~0x400;
    }
    if (!(m_object->m_flags & 4)) {
        if (flags & 0x100) {
            ClearPartFlag10000();
            return;
        }
        if (m_unknown1b8 & 0x100) {
            m_unknown1b8 |= 0x400;
            return;
        }
        switch (mode) {
        case 0xc00: SetPartFlag10000(); break;
        case 0x800: SetPartFlag10000(); break;
        case 0x400: SetPartFlag10000(); break;
        case 0: ClearPartFlag10000(); break;
        }
        return;
    }
    int num = static_cast<int>(m_nodes.size());
    if (flags & 0x8100) {
        ClearPartFlag10000();
        if (m_draw_object || m_draw_skeleton) {
            int bone_num = static_cast<int>(m_draw_bones.size());
            for (int k = 0; k < bone_num; ++k) {
                int part = m_draw_bones[k].part;
                if (part == -1) continue;
                MapNode* node = object->sub_140337380(m_draw_bones[k].node);
                if (!node->IsShown() || (node->m_flags & 0x40000000)) m_model_parts[part].m_flags |= 0x10000;
            }
        } else {
            for (int i = 0; i < num; ++i) {
                const std::vector<NodeBone>& bones = m_node_bones[i];
                int bone_num = static_cast<int>(bones.size());
                for (int k = 0; k < bone_num; ++k) {
                    const NodeBone& bone = bones[k];
                    int part = bone.part;
                    if (part == -1) continue;
                    MapNode* node = object->sub_140337380(bone.node);
                    if (!node->IsShown() || (node->m_flags & 0x40000000)) m_model_parts[part].m_flags |= 0x10000;
                }
            }
        }
        return;
    }
    if (m_unknown1b8 & 0x100) {
        m_unknown1b8 |= 0x400;
        return;
    }
    switch (mode) {
    case 0xc00:
        SetPartFlag10000();
        for (int i = 0; i < num; ++i) {
            const std::vector<NodeBone>& bones = m_node_bones[i];
            int bone_num = static_cast<int>(bones.size());
            for (int k = 0; k < bone_num; ++k) {
                const NodeBone& bone = bones[k];
                int part = bone.part;
                if (part == -1) continue;
                MapNode* node = object->sub_140337380(bone.node);
                if (node->IsShown() && (node->m_flags & 0x40000000)) {
                    m_model_parts[part].m_flags &= ~0x10000;
                    m_unknown1b8 &= ~0x400;
                }
            }
        }
        break;
    case 0x800:
        SetPartFlag10000();
        for (int i = 0; i < num; ++i) {
            const std::vector<NodeBone>& bones = m_node_bones[i];
            int bone_num = static_cast<int>(bones.size());
            for (int k = 0; k < bone_num; ++k) {
                const NodeBone& bone = bones[k];
                int part = bone.part;
                if (part == -1) continue;
                MapNode* node = object->sub_140337380(bone.node);
                if (node->IsShown() && !(node->m_flags & 0x40000000) && (node->m_flags & 0x20000000) &&
                    node->m_limit == limit) {
                    m_model_parts[part].m_flags &= ~0x10000;
                    m_unknown1b8 &= ~0x400;
                }
            }
        }
        break;
    case 0x400:
        SetPartFlag10000();
        for (int i = 0; i < num; ++i) {
            const std::vector<NodeBone>& bones = m_node_bones[i];
            int bone_num = static_cast<int>(bones.size());
            for (int k = 0; k < bone_num; ++k) {
                const NodeBone& bone = bones[k];
                int part = bone.part;
                if (part == -1) continue;
                MapNode* node = object->sub_140337380(bone.node);
                if (node->IsShown() && (node->m_flags & 0x40000000) && !(node->m_flags & 0x20000000)) {
                    m_model_parts[part].m_flags &= ~0x10000;
                    m_unknown1b8 &= ~0x400;
                }
            }
        }
        break;
    case 0:
        ClearPartFlag10000();
        for (int i = 0; i < num; ++i) {
            const std::vector<NodeBone>& bones = m_node_bones[i];
            int bone_num = static_cast<int>(bones.size());
            for (int k = 0; k < bone_num; ++k) {
                const NodeBone& bone = bones[k];
                int part = bone.part;
                if (part == -1) continue;
                MapNode* node = object->sub_140337380(bone.node);
                if (!node->IsShown() || (node->m_flags & 0x60000000)) m_model_parts[part].m_flags |= 0x10000;
            }
        }
        break;
    }
}

// Shows the groups of the level that each part has, and hides the others: a
// hidden group has its model index stored as -1 - index. 0 if nothing is shown.
int MapObjectModel::SelectGroups(Eva::EmObject* object, int node) {
    if (m_node_index == -1) return 0;
    if (!(m_object->m_flags & 4)) return node == m_node_index;
    if (m_model_parts.size() == 0) return 1;
    int result = 0;
    const auto last = m_model_parts.end();
    for (auto p = m_model_parts.begin(); p != last; ++p) {
        const MapModelPart& part = *p;
        const std::vector<short>& groups = part.m_groups[node];
        const auto end = groups.end();
        if ((part.m_flags & 0xf) == node + 1 && !(part.m_flags & 0xffff0000)) {
            for (auto it = groups.begin(); it != end; ++it) {
                int group = *it;
                int id = object->GetModelId(group);
                if (id < 0) object->SetModelId(group, -1 - id);
            }
            result = 1;
        } else {
            for (auto it = groups.begin(); it != end; ++it) {
                int group = *it;
                int id = object->GetModelId(group);
                if (id >= 0) object->SetModelId(group, -1 - id);
            }
        }
    }
    return result;
}

int MapObjectModel::SelectGroups(Eva::Skeleton* skeleton, int node) {
    if (m_node_index == -1) return 0;
    if (!(m_object->m_flags & 4)) return node == m_node_index;
    if (m_model_parts.size() == 0) return 1;
    int result = 0;
    Eva::Model* model = skeleton->GetModel(0);
    const auto last = m_model_parts.end();
    for (auto p = m_model_parts.begin(); p != last; ++p) {
        const MapModelPart& part = *p;
        const std::vector<short>& groups = part.m_groups[node];
        const auto end = groups.end();
        if ((part.m_flags & 0xf) == node + 1 && !(part.m_flags & 0xffff0000)) {
            for (auto it = groups.begin(); it != end; ++it) {
                int i = *it;
                Eva::ModelGeometryGroup* group = model->GetGeometryGroup(i);
                if (!group) continue;
                int id = group->GetGeometryIndex();
                if (id < 0) group->SetGeometryIndex(-1 - id);
            }
            result = 1;
        } else {
            for (auto it = groups.begin(); it != end; ++it) {
                int i = *it;
                Eva::ModelGeometryGroup* group = model->GetGeometryGroup(i);
                if (!group) continue;
                int id = group->GetGeometryIndex();
                if (id >= 0) group->SetGeometryIndex(-1 - id);
            }
        }
    }
    return result;
}

// Chooses the level of detail by the depth in the view, for each group or for the whole model.
void MapObjectModel::UpdateLod(Eva::EmCamera* camera, float scale) {
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    Eva::EmVector position = camera->GetPosition();
    Eva::EmVector direction = Sub(camera->GetInterest(), position);
    Normalize(direction);
    if (m_lod_groups.size() && (m_object->m_flags & 4)) {
        m_unknown1b8 |= 0x500;
        m_node_index = -2;
        for (auto last = m_lod_groups.end(), it_group = m_lod_groups.begin(); it_group != last; ++it_group) {
            const MapModelGroup& group = *it_group;
            float radius = group.m_radius;
            float depth = Dot(Sub(Eva::EmVector(group.m_middle.x, group.m_middle.y, group.m_middle.z, 0.0f), position), direction);
            if (depth + radius < 0.0f) {
                for (auto end = group.m_parts.end(), it = group.m_parts.begin(); it != end; ++it) {
                    m_model_parts[*it].m_flags = (m_model_parts[*it].m_flags & 0xfffffff0) | 0x20000;
                }
            } else {
                int lod = -1;
                depth = (depth - radius) * scale;
                for (int i = 0; i < static_cast<int>(m_lod_distances.size()); ++i) {
                    if (depth < m_lod_distances[i]) {
                        lod = i;
                        break;
                    }
                }
                const auto end = group.m_parts.end();
                int flags = lod < 0 ? 0x20000 : lod + 1;
                for (auto it = group.m_parts.begin(); it != end; ++it) {
                    m_model_parts[*it].m_flags = (m_model_parts[*it].m_flags & 0xfffdfff0) | flags;
                }
                m_unknown1b8 &= ~0x500;
            }
        }
    } else {
        int lod = -1;
        m_unknown1b8 &= ~0x500;
        float depth = Dot(Sub(m_center, position), direction);
        if (m_radius + depth < 0.0f) {
            m_unknown1b8 |= 0x500;
        } else {
            depth = (depth - m_radius) * scale;
            for (int i = 0; i < static_cast<int>(m_lod_distances.size()); ++i) {
                if (depth < m_lod_distances[i] * desc.GetMapLODMul()) {
                    lod = i;
                    break;
                }
            }
        }
        m_node_index = lod;
    }
}

// The same with a level given by the caller; a negative one is chosen by depth.
void MapObjectModel::UpdateLod(Eva::EmCamera* camera, float scale, int lod) {
    if (lod < 0) {
        if (camera) {
            UpdateLod(camera, scale);
            return;
        }
        lod = 0;
    }
    int num = static_cast<int>(m_lod_distances.size());
    lod = lod < num ? lod : num - 1;
    if (camera) {
        Eva::EmVector position = camera->GetPosition();
        Eva::EmVector direction = Sub(camera->GetInterest(), position);
        Normalize(direction);
        if (m_lod_groups.size() && (m_object->m_flags & 4)) {
            m_unknown1b8 |= 0x500;
            m_node_index = -1;
            for (auto last = m_lod_groups.end(), it_group = m_lod_groups.begin(); it_group != last; ++it_group) {
                const MapModelGroup& group = *it_group;
                float depth = Dot(Sub(Eva::EmVector(group.m_middle.x, group.m_middle.y, group.m_middle.z, 0.0f), position), direction);
                if (depth + group.m_radius < 0.0f) {
                    for (auto end = group.m_parts.end(), it = group.m_parts.begin(); it != end; ++it) {
                        m_model_parts[*it].m_flags = (m_model_parts[*it].m_flags & 0xfffffff0) | 0x20000;
                    }
                } else {
                    SetGroup(&group, lod);
                    m_unknown1b8 &= ~0x500;
                    m_node_index = lod;
                }
            }
        } else {
            m_unknown1b8 &= ~0x500;
            if (Dot(Sub(m_center, position), direction) + m_radius < 0.0f) {
                m_unknown1b8 |= 0x500;
                m_node_index = -1;
            } else {
                m_node_index = lod;
            }
        }
    } else {
        m_unknown1b8 &= ~0x500;
        if (m_lod_groups.size() && (m_object->m_flags & 4)) {
            m_node_index = -2;
            for (const MapModelGroup& group : m_lod_groups) SetGroup(&group, lod);
        } else {
            m_node_index = lod;
        }
    }
}

// Chooses who moves the nodes of the first model node, the animation or the bodies.
void MapObjectModel::SetMotionType(int channel, int type, int stop) {
    int old = m_channels[channel].flags & 0x30000;
    m_channels[channel].flags = (m_channels[channel].flags & ~0x30000) | ((type << 16) & 0x30000);
    if (m_clips[channel].GetKind()) return;
    if (old == 0x20000) {
        if (type < 2) {
            const std::vector<NodeBone>& bones = m_node_bones[0];
            int num = static_cast<int>(bones.size());
            for (int i = 0; i < num; ++i) {
                MapNode* node = m_object->sub_140337380(bones[i].node);
                node->SetMotionType(1, 0);
                if (stop) node->SetVelocities(&Eva::EmMathConst::vW, &Eva::EmMathConst::vW, 0);
            }
        }
    } else if (type == 2) {
        const std::vector<NodeBone>& bones = m_node_bones[0];
        int num = static_cast<int>(bones.size());
        for (int i = 0; i < num; ++i) {
            MapNode* node = m_object->sub_140337380(bones[i].node);
            node->SetMotionType(2, 0);
            if (stop) node->SetVelocities(&Eva::EmMathConst::vW, &Eva::EmMathConst::vW, 0);
        }
    }
}

// Gives back all resources and sets the animations to their start values.
void MapObjectModel::Release() {
    delete m_physics;
    for (unsigned int i = 0; i < m_eva_objects.size(); ++i) m_eva_objects[i]->Uninstantiate();
    for (unsigned int i = 0; i < m_skeletons.size(); ++i) delete m_skeletons[i];
    if (m_draw_object) m_draw_object->Uninstantiate();
    delete m_draw_skeleton;
    for (unsigned int i = 0; i < m_nodes.size(); ++i) m_nodes[i]->RemoveRef();
    if (m_node) m_node->RemoveRef();
    for (unsigned int i = 0; i < m_materials.size(); ++i) m_materials[i]->RemoveRef();
    if (m_textures) m_textures->RemoveRef();
    if (m_motions[0]) m_motions[0]->RemoveRef();
    if (m_motions[1]) m_motions[1]->RemoveRef();
    if (m_physics_data) m_physics_data->RemoveRef();
    m_nodes.clear();
    m_eva_objects.clear();
    m_skeletons.clear();
    m_draw_object = nullptr;
    m_draw_skeleton = nullptr;
    m_clips[0].Clear();
    m_clips[1].Clear();
    m_materials.clear();
    m_node = nullptr;
    m_textures = nullptr;
    m_motions[0] = nullptr;
    m_motions[1] = nullptr;
    m_physics_data = nullptr;
    m_physics = nullptr;
    m_node_bones.clear();
    m_draw_bones.clear();
    m_lod_groups.clear();
    m_model_parts.clear();
    m_lod_distances.clear();
    m_unknown1b8 &= 0xf;
    m_channels[0].Reset();
    m_channels[1].Reset();
}


// The mirror image at a plane with a normal of length 1.
void MakeMirror(EmMatrix* out, const Eva::EmVector* plane) {
    const float x = plane->x, y = plane->y, z = plane->z, w = plane->w;
    const float x2 = x * -2.0f;
    const float y2 = y * -2.0f;
    const float z2 = z * -2.0f;
    out->m[0][0] = 1.0f - 2.0f * x * x;
    out->m[0][1] = x * y2;
    out->m[0][2] = x * z2;
    out->m[0][3] = 0.0f;
    out->m[1][0] = y * x2;
    out->m[1][1] = 1.0f - 2.0f * y * y;
    out->m[1][2] = y * z2;
    out->m[1][3] = 0.0f;
    out->m[2][0] = z * x2;
    out->m[2][1] = z * y2;
    out->m[2][2] = 1.0f - 2.0f * z * z;
    out->m[2][3] = 0.0f;
    out->m[3][0] = w * x2;
    out->m[3][1] = w * y2;
    out->m[3][2] = w * z2;
    out->m[3][3] = 1.0f;
}

// Collects the parts of a model while it is loaded: geometry under nodes of one name belongs together.
struct MapModelPartList {
    struct Name {
        std::string m_name;
        int m_part;
    };

    MapModelPartList(std::vector<MapModelPart>* parts, int node_num) : m_parts(parts), m_node_num(node_num) {}

    int Add(const char* name, int node, int bone, int group) {
        for (auto it = m_names.begin(); it != m_names.end(); ++it) {
            if (it->m_name != name) continue;
            int index = it->m_part;
            std::vector<short>& groups = (*m_parts)[index].m_groups[node];
            for (short known : groups) {
                if (known == static_cast<short>(group)) return index;
            }
            groups.push_back(static_cast<short>(group));
            return index;
        }
        int index = static_cast<int>(m_parts->size());
        Name entry;
        entry.m_part = index;
        entry.m_name = name;
        m_names.push_back(entry);
        MapModelPart part;
        part.m_flags = 0;
        part.m_node = static_cast<short>(node);
        part.m_bone = static_cast<short>(bone);
        part.m_groups.resize(m_node_num);
        part.m_groups[node].push_back(static_cast<short>(group));
        m_parts->push_back(part);
        return index;
    }

    std::vector<MapModelPart>* m_parts;
    std::vector<Name> m_names;
    int m_node_num;
};

void MapObjectModel::Load(const std::vector<MapModelNode*>& nodes, MapTextureResource* textures,
                          const std::vector<MapMaterialResource*>& materials, MapModelNode* draw_node,
                          MapMotionResource* motion0, MapMotionResource* motion1, MapDataResource* physics,
                          const MapMotionData* motion_data) {
    Release();
    MapModelPartList list(&m_model_parts, static_cast<int>(nodes.size()));
    m_nodes = nodes;
    for (unsigned int i = 0; i < m_nodes.size(); ++i) {
        if (!m_nodes[i]) continue;
        ++m_nodes[i]->m_ref_num;
        if (m_nodes[i]->m_object) {
            m_eva_objects.push_back(m_nodes[i]->CreateObject());
        } else {
            m_skeletons.push_back(m_nodes[i]->CreateSkeleton());
        }
        const auto last = m_nodes[i]->m_parts.end();
        for (auto part = m_nodes[i]->m_parts.begin(); part != last; ++part) {
            const MapModelNode::Part& source = *part;
            const auto end = m_lod_groups.end();
            auto group = m_lod_groups.begin();
            for (; group != end; ++group) {
                if (source.m_name != group->m_name) continue;
                for (unsigned int k = 0; k < source.m_geometry.size(); ++k) {
                    int geometry = source.m_geometry[k].m_group;
                    int node = source.m_geometry[k].m_node;
                    int index = list.Add(MapModelNode::StripName(m_nodes[i]->GetNodeName(node)).c_str(), i, node, geometry);
                    group->m_parts.push_back(static_cast<short>(index));
                }
                break;
            }
            if (i == 0 && group == end) {
                MapModelGroup added;
                added.m_name = source.m_name.c_str();
                for (unsigned int k = 0; k < source.m_geometry.size(); ++k) {
                    int geometry = source.m_geometry[k].m_group;
                    int node = source.m_geometry[k].m_node;
                    int index = list.Add(MapModelNode::StripName(m_nodes[0]->GetNodeName(node)).c_str(), 0, node, geometry);
                    added.m_parts.push_back(static_cast<short>(index));
                }
                m_lod_groups.push_back(added);
            }
        }
    }
    m_textures = textures;
    if (textures) ++textures->m_ref_num;
    m_materials = materials;
    for (unsigned int i = 0; i < m_materials.size(); ++i) {
        if (!m_materials[i]) continue;
        ++m_materials[i]->m_ref_num;
        if (m_nodes[i]->m_object) {
            if (m_eva_objects[i]) m_eva_objects[i]->AssignMaterial(m_materials[i]->m_materials);
        } else if (m_skeletons[i]) {
            m_skeletons[i]->GetModel(0)->AssignMaterial(m_materials[i]->m_materials, 0);
            if (m_textures) m_skeletons[i]->GetModel(0)->AssignTexture(m_textures->m_textures, 0);
        }
    }
    m_node = draw_node;
    if (draw_node) {
        ++draw_node->m_ref_num;
        if (m_node->m_object) {
            m_draw_object = m_node->CreateObject();
        } else {
            m_draw_skeleton = m_node->CreateSkeleton();
        }
    }
    m_motion_nodes.resize(m_nodes.size());
    m_motions[0] = motion0;
    m_motions[1] = motion1;
    for (int i = 0; i < 2; ++i) {
        if (m_motions[i]) {
            ++m_motions[i]->m_ref_num;
            Eva::EmMotion* motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
            motion->Create(static_cast<const Eva::EMA_HEADER*>(m_motions[i]->m_data));
            m_clips[i].SetMotion(motion);
            if (motion->GetType() == 3 && m_skeletons.size() > 0) {
                for (unsigned int k = 0; k < m_materials.size(); ++k) {
                    if (m_materials[k] && m_skeletons[k]) {
                        Eva::EmMaterialContainer* container =
                            Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
                        container->Create(static_cast<const Eva::EMM_HEADER*>(m_materials[k]->m_data),
                                          m_materials[k]->GetPath());
                        m_skeletons[k]->GetModel(0)->AssignMaterial(container, 1);
                    }
                }
            }
        } else if (i == 0 && motion_data) {
            m_clips[0].SetData(motion_data);
            for (unsigned int k = 0; k < m_nodes.size(); ++k) {
                if (!m_nodes[k]) continue;
                if (m_nodes[k]->m_object) {
                    m_clips[0].BindNodes(m_eva_objects[k], m_motion_nodes[k]);
                } else {
                    m_clips[0].BindNodes(m_skeletons[k], m_motion_nodes[k]);
                }
            }
        }
    }
    if (physics) {
        ++physics->m_ref_num;
        m_physics_data = physics;
    }
}

// Moves both animations on. Returns 1 and 2 for a channel that has come to its end, 4 when nodes have moved.
int sub_1403205e0(MapObjectModel* model, MapObject* object, float dt, int deferred) {
    int events = 0;
    for (int i = 0; i < 2; ++i) {
        MapMotion& clip = model->m_clips[i];
        MapObjectModel::Channel& channel = model->m_channels[i];
        const int bit = 1 << i;
        int kind = clip.GetKind();
        if (kind == -1) continue;
        float weight = 0.0f;
        if (dt > 0.0f && !(channel.flags & 0x30000)) {
            float last = clip.GetFrameCount(channel.clip) - 1.0f;
            float frame = dt * channel.speed + channel.frame;
            if (frame >= last) {
                if (channel.next_clip == -1) {
                    frame = last > 0.0f ? frame - floorf(frame / last) * last : 0.0f;
                } else if (channel.next_clip < -1) {
                    frame = last;
                    channel.flags &= ~0x20000;
                    channel.flags |= 0x10000;
                    events |= bit;
                } else {
                    channel.clip = channel.next_clip;
                    channel.next_clip = -1;
                    frame = 0.0f;
                }
            } else if (frame <= 0.0f) {
                if (channel.next_clip == -1) {
                    frame = last > 0.0f ? frame + ceilf(fabsf(frame) / last) * last : 0.0f;
                } else if (channel.next_clip < -1) {
                    frame = 0.0f;
                    channel.flags &= ~0x20000;
                    channel.flags |= 0x10000;
                    events |= bit;
                } else {
                    channel.clip = channel.next_clip;
                    channel.next_clip = -1;
                    frame = 0.0f;
                }
            }
            channel.frame = frame;
            if (channel.unknown10 > 0.0f) {
                if (channel.unknown10 <= dt) {
                    channel.unknown10 = 0.0f;
                    weight = 1.0f;
                } else {
                    weight = dt / channel.unknown10;
                    channel.unknown10 -= dt;
                }
            } else {
                weight = 1.0f;
            }
        }
        if ((channel.flags & 0x30000) == 0x20000) continue;
        int moved = 0;
        const float frame = model->GetFrame(i);
        if (channel.clip != model->m_clips[i].GetId()) {
            clip.SetId(channel.clip);
            clip.SetFrame(frame);
            moved = 4;
        } else if (frame != model->m_clips[i].GetFrame()) {
            clip.SetFrame(frame);
            moved = 4;
        }
        clip.Calculate(weight);
        int num = static_cast<int>(model->m_nodes.size());
        if (model->m_eva_objects.size() > 0) {
            if (kind != 0) {
                for (int k = 0; k < num; ++k) clip.ApplyMaterial(model->m_eva_objects[k]);
            } else {
                for (int k = 0; k < num; ++k) model->m_eva_objects[k]->SetBaseMatrix(object->m_matrix);
                clip.Apply(model->m_eva_objects, model->m_motion_nodes);
                const std::vector<MapObjectModel::NodeBone>& bones = model->m_node_bones[0];
                int bone_num = static_cast<int>(bones.size());
                for (int k = 0; k < bone_num; ++k) {
                    if (MapNode* node = object->sub_140337380(bones[k].node)) {
                        EmMatrix matrix;
                        const int bone = bones[k].bone;
                        model->m_eva_objects[0]->GetGlobalMatrix(matrix, bone);
                        node->MoveBodies(&matrix, dt, deferred);
                    }
                }
                events |= moved;
            }
        } else {
            if (kind != 0) {
                for (int k = 0; k < num; ++k) clip.ApplyMaterial(model->m_skeletons[k]);
            } else {
                clip.Apply(model->m_skeletons, model->m_motion_nodes);
                for (int k = 0; k < num; ++k) model->m_skeletons[k]->CalcNodeSkinMatrices(0);
                const std::vector<MapObjectModel::NodeBone>& bones = model->m_node_bones[0];
                int bone_num = static_cast<int>(bones.size());
                for (int k = 0; k < bone_num; ++k) {
                    if (MapNode* node = object->sub_140337380(bones[k].node)) {
                        EmMatrix matrix =
                            Multiply(model->m_skeletons[0]->GetNodeGlobalMatrices()[bones[k].bone], object->m_matrix);
                        node->MoveBodies(&matrix, dt, deferred);
                    }
                }
                events |= moved;
            }
        }
    }
    return events;
}

// Lets the bones of the physics model follow and moves it by the time of a frame.
void sub_140320c10(MapObjectModel* model, float dt, int follow, int deferred) {
    if (Game::Common::CharaAttachPhysics* physics = model->m_physics) {
        float rate = dt > 0.0f ? 1.0f / dt : 0.0f;
        physics->UpdateNodes(follow);
        physics->Update(rate, deferred);
    }
}

// Which of the floats of a box make up each of its corners.
static const signed char s_box_corners[8 * 3] = {0, 1, 2, 0, 1, 6, 0, 5, 2, 0, 5, 6, 4, 1, 2, 4, 1, 6, 4, 5, 2, 4, 5, 6};

// An offset of 0 is an empty slot.
template <class T>
static inline const T* FromOffset(const void* base, unsigned int offset) {
    return offset ? reinterpret_cast<const T*>(static_cast<const char*>(base) + offset) : nullptr;
}

// A box that grows with what is put into it.
struct MapModelBounds {
    MapModelBounds() {
        m_low.v = _mm_setr_ps(100000.0f, 100000.0f, 100000.0f, 0.0f);
        m_high.v = _mm_setr_ps(-100000.0f, -100000.0f, -100000.0f, 0.0f);
    }
    void Add(__m128 low, __m128 high) {
        m_low.v = _mm_min_ps(m_low.v, low);
        m_high.v = _mm_max_ps(m_high.v, high);
    }
    // The eight corners of a box in the space of a node: low x, y, z and high x, y, z with one float between.
    void AddBox(const float* box, const EmMatrix& matrix) {
        const signed char* corner = s_box_corners;
        for (int i = 0; i < 8; ++i, corner += 3) {
            const __m128 v = _mm_setr_ps(box[corner[0]], box[corner[1]], box[corner[2]], 0.0f);
            __m128 place = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.m128_f32[0]), matrix.r[0]),
                                                            _mm_mul_ps(_mm_set1_ps(v.m128_f32[1]), matrix.r[1])),
                                                 _mm_mul_ps(_mm_set1_ps(v.m128_f32[2]), matrix.r[2])),
                                      matrix.r[3]);
            Add(place, place);
        }
    }
    void AddPart(const MapModelPart& part) {
        __m128 center = _mm_setr_ps(part.m_middle.x, part.m_middle.y, part.m_middle.z, 0.0f);
        __m128 half = _mm_setr_ps(part.m_half.x, part.m_half.y, part.m_half.z, 0.0f);
        Add(_mm_sub_ps(center, half), _mm_add_ps(center, half));
    }
    Eva::EmVector GetCenter() const {
        Eva::EmVector result;
        result.v = _mm_mul_ps(_mm_set1_ps(0.5f), _mm_add_ps(m_high.v, m_low.v));
        return result;
    }
    Eva::EmVector GetHalf() const {
        Eva::EmVector result;
        result.v = _mm_mul_ps(_mm_set1_ps(0.5f), _mm_sub_ps(m_high.v, m_low.v));
        return result;
    }

    Eva::EmVector m_low;
    Eva::EmVector m_high;
};

static inline void SetBounds(MapModelPart& part, const MapModelBounds& bounds) {
    Eva::EmVector center = bounds.GetCenter();
    Eva::EmVector half = bounds.GetHalf();
    part.m_middle.x = center.x;
    part.m_middle.y = center.y;
    part.m_middle.z = center.z;
    part.m_half.x = half.x;
    part.m_half.y = half.y;
    part.m_half.z = half.z;
    part.m_radius = sqrtf(half.y * half.y + half.x * half.x + half.z * half.z);
}

static inline Eva::EmVector ToLocal(const Eva::EmVector& point, const EmMatrix& matrix) {
    Eva::EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1]),
                                                _mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0])),
                                     _mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2])),
                          matrix.r[3]);
    return result;
}

void MapObjectModel::CalcBounds() {
    if (!(m_unknown1b8 & 0x1000)) return;
    const auto last = m_model_parts.end();
    if (m_eva_objects.size() > 0) {
        for (auto it = m_model_parts.begin(); it != last; ++it) {
            MapModelPart& part = *it;
            Eva::EmObject* object = m_eva_objects[part.m_node];
            const Eva::EMO_HEADER* header = object->GetResource();
            const Eva::EMO_MODEL_GROUP_HEAD* groups = reinterpret_cast<const Eva::EMO_MODEL_GROUP_HEAD*>(
                reinterpret_cast<const char*>(header) + header->model_group_offset);
            const Eva::EMO_MODEL_GROUP* group = groups->GetGroup(object->GetNodeList()[part.m_bone].unk06);
            MapModelBounds bounds;
            int model_num = group->model_count;
            EmMatrix matrix;
            if (!m_nodes[part.m_node]->m_has_bones) {
                object->GetGlobalMatrix(matrix, part.m_bone);
                for (int i = 0; i < model_num; ++i) {
                    const Eva::EMG_HEADER* model = FromOffset<Eva::EMG_HEADER>(group, group->model_offset[i]);
                    int mesh_group_num = model->mesh_group_count;
                    for (int j = 0; j < mesh_group_num; ++j) bounds.AddBox(&model->GetMeshGroup(j)->info.min_x, matrix);
                }
            } else {
                for (int i = 0; i < model_num; ++i) {
                    const Eva::EMG_HEADER* model = FromOffset<Eva::EMG_HEADER>(group, group->model_offset[i]);
                    int mesh_group_num = model->mesh_group_count;
                    for (int j = 0; j < mesh_group_num; ++j) {
                        const Eva::EMG_MESH_GROUP* mesh_group = model->GetMeshGroup(j);
                        int no_bones = 1;
                        for (int k = 0, mesh_num = mesh_group->mesh_count; k < mesh_num; ++k) {
                            const Eva::EMG_MESH* mesh = mesh_group->GetMesh(k, nullptr);
                            int bone_num = mesh->bone_count;
                            for (int b = 0; b < bone_num; ++b) {
                                no_bones = 0;
                                object->GetGlobalMatrix(matrix, mesh->GetBones()[b]);
                                bounds.AddBox(&mesh_group->info.min_x, matrix);
                            }
                        }
                        if (no_bones) {
                            object->GetGlobalMatrix(matrix, part.m_bone);
                            bounds.AddBox(&mesh_group->info.min_x, matrix);
                        }
                    }
                }
            }
            SetBounds(part, bounds);
        }
    } else if (m_skeletons.size() > 0) {
        for (auto it = m_model_parts.begin(); it != last; ++it) {
            MapModelPart& part = *it;
            const Eva::Skeleton* skeleton = m_skeletons[part.m_node];
            const Eva::Model* model = skeleton->GetModel(0);
            MapModelBounds bounds;
            EmMatrix matrix = Multiply(skeleton->GetNodeGlobalMatrices()[part.m_bone], m_matrix);
            for (short index : part.m_groups[part.m_node]) {
                const Eva::ModelGeometryGroup* group = model->GetGeometryGroup(index);
                if (!group) continue;
                int geometry_num = group->GetGeometryNum();
                for (int i = 0; i < geometry_num; ++i) {
                    const Eva::ModelGeometry* geometry = group->GetGeometry(i);
                    const float* core = reinterpret_cast<const float*>(geometry->GetCore());
                    if (!m_nodes[part.m_node]->m_has_bones) {
                        bounds.AddBox(core + 4, matrix);
                        continue;
                    }
                    int no_bones = 1;
                    int mesh_group_num = geometry->GetMeshGroupNum();
                    for (int j = 0; j < mesh_group_num; ++j) {
                        const Eva::ModelMeshGroup* mesh_group = geometry->GetMeshGroup(j);
                        int mesh_num = mesh_group->GetMeshNum();
                        for (int k = 0; k < mesh_num; ++k) {
                            const Eva::ModelMesh* mesh = mesh_group->GetMesh(k);
                            int bone_num = mesh->GetNodeNum();
                            for (int b = 0; b < bone_num; ++b) {
                                no_bones = 0;
                                int bone = mesh->GetNodeIndex(b);
                                matrix = Multiply(skeleton->GetNodeGlobalMatrices()[bone], m_matrix);
                                bounds.AddBox(core + 4, matrix);
                            }
                        }
                        if (no_bones) {
                            matrix = Multiply(skeleton->GetNodeGlobalMatrices()[part.m_bone], m_matrix);
                            bounds.AddBox(core + 4, matrix);
                        }
                    }
                }
            }
            SetBounds(part, bounds);
        }
    }
    for (MapModelGroup& group : m_lod_groups) {
        MapModelBounds bounds;
        for (auto it = group.m_parts.begin(); it != group.m_parts.end(); ++it) bounds.AddPart(m_model_parts[*it]);
        Eva::EmVector center = bounds.GetCenter();
        Eva::EmVector half = bounds.GetHalf();
        group.m_middle.x = center.x;
        group.m_middle.y = center.y;
        group.m_middle.z = center.z;
        group.m_radius = sqrtf(half.y * half.y + half.x * half.x + half.z * half.z);
    }
    if (m_model_parts.size() > 0) {
        MapModelBounds bounds;
        for (const MapModelPart& part : m_model_parts) bounds.AddPart(part);
        Eva::EmVector center = bounds.GetCenter();
        Eva::EmVector half = bounds.GetHalf();
        m_center = center;
        m_half_size = half;
        m_radius = sqrtf(half.y * half.y + half.x * half.x + half.z * half.z);
        m_local_center = ToLocal(m_center, m_inverse);
    } else {
        m_center.v = m_matrix.r[3];
        m_half_size.v = _mm_setr_ps(m_radius, m_radius, m_radius, 0.0f);
        m_local_center = Eva::EmMathConst::vZero;
    }
    m_unknown1b8 &= ~0x1000;
}

}  // namespace XG
