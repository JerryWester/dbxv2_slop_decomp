#pragma once
#include <list>
#include <unordered_map>
#include <utility>
#include <vector>
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {
class AnimationSequencer;
class EmDrawContext;
class EmMaterial;
class EmMaterialContainer;
class IEmMaterialCallbackFunctor;
class Skeleton;
enum EmShaderParamId : int;
}  // namespace Eva

namespace Game {
namespace Common {

class AttachResource;
class CharaSub370;
struct CharaAttachPhysics;
struct CharaPartModel;
struct CharaWorld778;
struct ToonFlags;

// Interface of a layout fixer (vtable 0x140f9c580, only a destructor).
class CharaAttachLayoutFixer {
public:
    virtual ~CharaAttachLayoutFixer() {}
};

// A model attached to a node of a character: accessories, wigs, tails and the
// like (vtable 0x140f9c590). It follows the parent skeleton, plays its own
// animation, may own a physics model and draws itself in the passes of the
// toon renderer. GUESS: all names besides the class.
class CharaAttach : public CharaAttachLayoutFixer {
public:
    // Values of the animation Play starts.
    struct Animation {
        unsigned int id;
        float frame;
        float end;          // 0 or less: the length of the animation
        float loop_length;  // taken off when a looped animation passes the end
        int loop;
    };
    struct NodeLink {
        int node;         // of m_skeleton
        int parent_node;  // of m_parent
    };
    struct BodyLink {
        int body;   // index in the physics model
        int value;  // the filter value of the body when it was made
    };
    struct MaterialCallback {
        int material;
        int id;
        Eva::IEmMaterialCallbackFunctor* functor;
    };
    typedef std::unordered_map<int, int> MaterialGroups;  // material -> DrawGroup bits

    // Which materials a pass draws.
    enum DrawGroup {
        GROUP_DEPTH = 0x01,
        GROUP_DEPTH_AFRO = 0x02,
        GROUP_COLOR = 0x04,
        GROUP_SUB_COLOR = 0x10,
        GROUP_SUB_DEPTH = 0x20,
        GROUP_SUB_DEPTH_AFRO = 0x40,
    };

    CharaAttach();
    virtual ~CharaAttach();

    void BeginToon();                                                 // 0x14028c440
    void SetSubBuffer(int type, const int* index);                    // 0x14028c4f0
    void SetCustomColors(const char* material, const float (*colors)[4], int enable);  // 0x14028c5b0
    void SetLight(int light);                                         // 0x14028cb50
    void StopAnimation();                                             // 0x14028cb60
    void SetMainCluster(int cluster);                                 // 0x14028cb70
    void SetBlendCluster(int cluster);                                // 0x14028cbb0
    void SetMainClusterOr(int cluster, int fallback);                 // 0x14028cbf0
    void SetNode(int node);                                           // 0x14028cc70
    void CreatePhysics(CharaWorld778* world);                         // 0x14028cc80
    void DrawColor(Eva::EmDrawContext* context);                      // 0x14028cf10
    void DrawDepthAfro(Eva::EmDrawContext* context);                  // 0x14028d030
    void DrawDepth(Eva::EmDrawContext* context);                      // 0x14028d180
    void DrawShadow(Eva::EmDrawContext* context);                     // 0x14028d2c0
    void DrawSubColor(Eva::EmDrawContext* context);                   // 0x14028d3c0
    void DrawSubDepthAfro(Eva::EmDrawContext* context);               // 0x14028d4e0
    void DrawSubDepth(Eva::EmDrawContext* context);                   // 0x14028d630
    void DrawVelocity(Eva::EmDrawContext* context);                   // 0x14028d770
    CharaPartModel* GetPhysics();                                     // 0x14028d990
    void EndToon();                                                   // 0x14028d9a0
    void ReleasePhysics();                                            // 0x14028da20
    void OnReleasePhysics(void* world, int index, CharaPartModel* physics);  // 0x14028db90
    void ResetVelocity();                                             // 0x14028dbc0
    void ResetClusters();                                             // 0x14028dbd0
    void ResetSubBuffer();                                            // 0x14028dc40
    void Release();                                                   // 0x14028dd50
    void SetPhysicsRate(float rate);                                  // 0x14028dde0
    void RestoreBodyValues();                                         // 0x14028de00
    void Play(const Animation& animation);                            // 0x14028de90
    void SetMaterialParameter(int material, Eva::EmShaderParamId id, float value);  // 0x14028df20
    void SetBlendRatio(float ratio);                                  // 0x14028df60
    void SetWind(const Eva::EmVector& wind, float attenuation);       // 0x14028dfa0
    void Create(AttachResource* resource, CharaWorld778* world);      // 0x14028dfc0
    void SetPhysicsEnable(int enable);                                // 0x14028e650
    void SetBodyValues(unsigned int value);                           // 0x14028e670
    void SetParent(const Eva::Skeleton* parent);                      // 0x14028e700
    void SetSubBufferValue(int value);                                // 0x14028e740
    void RefreshMaterialGroups();                                     // 0x14028e780
    void Update(float dt, const Eva::EmMatrix& world, int arg);       // 0x14028e790
    void Animate(float dt);                                           // 0x14028ec20

    // The names Chara.cpp uses, by address.
    void FuncE700(Eva::Skeleton* skeleton) { SetParent(skeleton); }
    void FuncCB50(int value) { SetLight(value); }
    void FuncDBC0() { ResetVelocity(); }
    void FuncDA20() { ReleasePhysics(); }
    void FuncDFC0(void* arg, CharaWorld778* world) { Create(static_cast<AttachResource*>(arg), world); }
    void FuncC440() { BeginToon(); }
    void FuncD9A0() { EndToon(); }
    void FuncDD50() { Release(); }
    void FuncCC70(int node) { SetNode(node); }
    CharaPartModel* FuncD990() { return GetPhysics(); }
    void FuncCB60() { StopAnimation(); }
    void FuncDFA0(void* arg, float value) { SetWind(*static_cast<const Eva::EmVector*>(arg), value); }
    void FuncDDE0(float value) { SetPhysicsRate(value); }
    void FuncE650(int value) { SetPhysicsEnable(value); }
    void FuncE670(int value) { SetBodyValues(value); }
    void FuncDE00() { RestoreBodyValues(); }
    void FuncCB70(int cluster) { SetMainCluster(cluster); }
    void FuncCBB0(int cluster) { SetBlendCluster(cluster); }
    void FuncCBF0(int cluster, int fallback) { SetMainClusterOr(cluster, fallback); }
    void FuncDF60(float ratio) { SetBlendRatio(ratio); }
    void FuncDBD0() { ResetClusters(); }
    void FuncE780() { RefreshMaterialGroups(); }
    CharaSub370* GetModel();                                          // 0x140098f00 (folded), m_resource
    Eva::EmMaterialContainer* GetMaterials() { return m_materials; }
    Eva::Skeleton* GetSkeleton() { return m_skeleton; }
    int GetNode() const { return m_node; }
    CharaSub370* GetResource() const { return reinterpret_cast<CharaSub370*>(m_resource); }

private:
    void RegisterBallCallbacks(Eva::EmMaterial* material, int index);   // 0x14028ee00
    void UpdateClusterParameter();                                      // 0x14028f3b0
    void ApplySubBufferFlags(ToonFlags* flags, int type);               // 0x14028f4f0
    void ApplySubBufferDrawType(int type, const int* index);            // 0x14028f5c0
    void UpdateToonLight(Eva::EmDrawContext* context, const Eva::EmMatrix* world);  // 0x14028f700
    void BuildMaterialGroups();                                         // 0x14028f7f0
    void UnregisterCallbacks();                                         // 0x14028fb70
    void UpdateLinkedNodes();                                           // 0x14028fc10

    enum {
        FLAG_PHYSICS = 0x01,
        FLAG_ANIMATION = 0x02,
        FLAG_UPDATED = 0x04,
        FLAG_KEEP_POSE = 0x10000,
        FLAG_PHYSICS_RATE = 0x20000,
    };

    AttachResource* m_resource;                      // +0x008
    Eva::Skeleton* m_skeleton;                       // +0x010
    Eva::AnimationSequencer* m_sequencer;            // +0x018
    Eva::EmMaterialContainer* m_materials;           // +0x020
    const Eva::Skeleton* m_parent;                   // +0x028
    int m_node;                                      // +0x030 of the parent
    int m_light;                                     // +0x034
    Eva::EmMatrix m_world;                           // +0x040
    Eva::EmMatrix m_prev_world;                      // +0x080
    int m_reset_velocity;                            // +0x0c0
    Eva::EmMatrix* m_prev_global;                    // +0x0c8 per node, of the last velocity pass
    Eva::EmMatrix* m_prev_skin;                      // +0x0d0
    float m_frame;                                   // +0x0d8
    float m_end_frame;                               // +0x0dc
    float m_loop_length;                             // +0x0e0
    CharaAttachPhysics* m_physics;                       // +0x0e8
    CharaWorld778* m_physics_world;                  // +0x0f0
    int m_physics_started;                           // +0x0f8
    Eva::EmVector m_wind;                            // +0x100
    float m_wind_rate;                               // +0x110
    float m_wind_attenuation;                        // +0x114
    std::list<BodyLink> m_bodies;                    // +0x118
    unsigned int m_flags;                            // +0x128
public:
    union {
        int m_toon;                                  // +0x12c
        int m_unk12c;                                // the name Chara.cpp uses
    };

private:
    std::vector<NodeLink> m_node_links;              // +0x130
    std::vector<int> m_cluster_techniques;           // +0x148
    std::vector<MaterialGroups> m_material_groups;   // +0x160
    int m_has_afro;                                  // +0x178
    int m_has_sub_buffer;                            // +0x17c
    int m_sub_buffer_type;                           // +0x180
    float m_physics_rate;                            // +0x184
    std::vector<MaterialCallback> m_callbacks;       // +0x188
    int m_has_dragon_ball;                           // +0x1a0 the model has an SCD_DBall_ node
};
static_assert(sizeof(CharaAttach) == 0x1b0, "allocation size");

typedef CharaAttach CharaPolyObj;  // the name Chara.h and Chara.cpp use

}  // namespace Common
}  // namespace Game
}  // namespace XG
