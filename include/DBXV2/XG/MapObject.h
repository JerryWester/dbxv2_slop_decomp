#pragma once
#include <vector>
#include <cstddef>
#include <stdexcept>
#include "Eva/EmMath.h"
#include "XG/MapCallbackFunctor.h"
#include "XG/MapData.h"
#include "XG/MapMotion.h"
#include "XG/MapNode.h"
#include "XG/MapResource.h"

namespace XG {
struct IMapDrawCallbackFunctor;

class MapObject;
class MapWorld;
class MapShadow;
class MapObjectModel;
struct MapPhysicsWorld;
struct MapDrawColor;

namespace Eva {
class EmCamera;
class EmDrawContext;
class EmMaterialContainer;
class EmTextureContainer;
struct InstancedRenderingParam;
class EmObject;
class Skeleton;
}
namespace GE { class VertexBuffer; }
namespace Game { namespace Common { struct CharaAttachPhysics; } }
namespace Job { struct HandlePrefix; }

// A part of a model that can be drawn or hidden by itself. GUESS: names.
struct MapModelPart {
    int m_flags;                             // +0x00, the low bits hold a group, 0x20000 is no group
    short m_node;                            // +0x04, index of the model node
    short m_bone;                            // +0x06, index in the skeleton
    float m_x, m_y, m_z;                     // +0x08, middle of the part
    float m_half_x, m_half_y, m_half_z;      // +0x14, half of its size
    float m_radius;                          // +0x20
    std::vector<std::vector<short>> m_groups;  // +0x28, model groups by level of detail
};
static_assert(sizeof(MapModelPart) == 0x40, "MapModelPart");

// Parts that change their level of detail together. GUESS: names.
struct MapModelGroup {
    float m_x, m_y, m_z;              // +0x00, middle of the group
    float m_radius;                   // +0x0c
    const char* m_name;               // +0x10, that of the node, not owned
    std::vector<void*> m_unknown18;   // +0x18, the element type is a guess
    std::vector<short> m_parts;       // +0x30, part indices
};
static_assert(sizeof(MapModelGroup) == 0x48, "MapModelGroup");

// What the parts are tested against. The slots are those of MapShadow, which Demo::Stage passes.
class MapModelTest {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int vf06();
    virtual int IsVisible(const Eva::EmVector& center, const float& radius) = 0;  // [7]
    virtual void vf08();
    virtual const Eva::EmMatrix& GetViewMatrix() const;  // [9]
    virtual void vf10();
    virtual const Eva::EmVector& GetCenter() const;  // [11]
    virtual float GetRadius() const;                 // [12]
};

// The record of a model in the map file. The indices are those of the lists of MapWorld.
struct MapModelData {
    const int* GetNodes() const {
        return m_nodes ? reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + m_nodes) : nullptr;
    }
    const int* GetMaterials() const {
        return m_materials ? reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + m_materials) : nullptr;
    }
    const float* GetDistances() const {
        return m_distances ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + m_distances)
                           : nullptr;
    }

    int m_unknown00;
    unsigned int m_flags;  // +0x04
    int m_num;             // +0x08, levels of detail
    unsigned int m_nodes;  // +0x0c, one index, or the offset of more than one
    int m_textures;        // +0x10
    unsigned int m_materials;  // +0x14, like the nodes
    int m_draw_node;       // +0x18
    int m_physics;         // +0x1c
    int m_motions[2];      // +0x20
    float m_speeds[2];     // +0x28
    union {
        unsigned int m_distances;  // +0x30, the offset of more than one
        float m_distance;
    };
};

// One entry of an instance list. GUESS: names.
struct MapModelInstances {
    const Eva::InstancedRenderingParam* m_param;
    int m_node;  // +0x8, the model node, -1 for all
};

// How the materials change while a part is about to go. GUESS: names.
struct MapMaterialState {
    unsigned char m_sort_mask;
    unsigned char m_blend;
    unsigned char m_blend_type;
    unsigned char m_z_write;
    unsigned char m_use_identity;  // +0x4, draw without the place of the object
};

// One model of a map object with its two animations. GUESS: names.
class MapObjectModel {
public:
    struct Channel {
        void Reset() {
            flags = 0;
            speed = 60.0f;
            clip = 0;
            frame = 0.0f;
            base_speed = 60.0f;
            next_clip = 0;
        }
        void Init() {
            flags = 0;
            speed = 60.0f;
            clip = 0;
            frame = 0.0f;
            unknown10 = 0.0f;
            base_speed = 60.0f;
            next_clip = -1;
        }
        void Restart() {
            clip = 0;
            frame = 0.0f;
            unknown10 = 0.0f;
            speed = base_speed;
            next_clip = -1;
        }

        int flags;         // +0x00, 1 for whole frames only, 0x30000 for the motion type of the nodes
        float speed;       // +0x04
        int clip;          // +0x08
        float frame;       // +0x0c
        float unknown10;   // +0x10
        float base_speed;  // +0x14
        int next_clip;     // +0x18
    };

    // Joins a node of the object to a bone of the model that has the same name.
    struct NodeBone {
        short node;  // +0x0, index in the object
        short bone;  // +0x2
        short part;  // +0x4, index of the model part, -1 for none
    };

    MapObjectModel();  // 0x1403185c0

    // The frame to show, rounded down when the channel has whole frames only.
    float GetUnknown190(int channel) const { return m_channels[channel].unknown10; }
    float GetFrame(int channel) const {  // 0x140345af0
        const Channel& source = m_channels[channel];
        float frame = source.frame;
        if (source.flags & 1) return static_cast<float>(static_cast<int>(frame < 0.0f ? frame - 0.99999988f : frame));
        return frame;
    }
    void Setup(MapWorld* world, const MapModelData* data);  // 0x14031c730
    // Takes the resources over and makes the objects, skeletons, parts and groups.
    void Load(const std::vector<MapModelNode*>& nodes, MapTextureResource* textures,
              const std::vector<MapMaterialResource*>& materials, MapModelNode* draw_node, MapMotionResource* motion0,
              MapMotionResource* motion1, MapDataResource* physics, const MapMotionData* motion_data);  // 0x14031b9d0
    void CalcBounds();  // 0x14031efd0, of all parts and groups, when flag 0x1000 asks for it
    int IsUnknownB9a0() const;  // 0x14031b9a0
    int IsUnknownB9b0() const;  // 0x14031b9b0
    int IsUnknownB9c0() const;  // 0x14031b9c0
    // Finds the bones that the nodes of the object move.
    void BindNodes(MapObject* object, int node_num);  // 0x140319440
    void StartPhysics(int arg);                      // 0x140319420
    void CreatePhysics(MapPhysicsWorld* physics);    // 0x140319de0
    void ReleasePhysics(int stop);                   // 0x140319f40
    void StopPhysics(int arg);                       // 0x14031cc70
    // Draws the parts of a pass; the last arguments go through to the two kinds of models.
    void DrawParts(Eva::EmDrawContext* context, int flags, void* arg3, void* arg4, int custom, void* arg6);  // 0x140319fb0
    void DrawObjects(Eva::EmDrawContext* context, int flags, const float* color, const MapMaterialState* state,
                     int custom);  // 0x14031a070
    void DrawSkeletons(Eva::EmDrawContext* context, int flags, const float* color, const MapMaterialState* state,
                       int custom, const MapModelInstances* instances);  // 0x14031a890
    void Draw(Eva::EmDrawContext* context, void* arg2);        // 0x14031b190
    void DrawCustom(Eva::EmDrawContext* context, void* arg2);  // 0x14031b1f0
    void DrawObject(Eva::EmDrawContext* context, int textures);                    // 0x14031b260
    void DrawSkeleton(Eva::EmDrawContext* context, int textures, void* instance);  // 0x14031b310
    int IsFading() const;
    int GetNodeKind() const;   // 0x14031b460
    int GetDrawKind() const;   // 0x14031b490
    int HasAnimation() const;  // 0x14031b4e0
    void ClearPass(int arg);   // 0x14031b520
    void MoveMirrored(MapObject* object);                      // 0x14031b570
    void TestView();                                           // 0x14031cee0
    int TestShadow(MapModelTest* test);                        // 0x14031cfd0
    void SelectParts(MapObject* object, int flags, int limit);  // 0x14031d100
    int SelectGroups(Eva::EmObject* object, int node);         // 0x14031d820
    int SelectGroups(Eva::Skeleton* skeleton, int node);       // 0x14031da00
    void UpdateLod(Eva::EmCamera* camera, float scale);        // 0x14031dbf0
    void UpdateLod(Eva::EmCamera* camera, float scale, int lod);  // 0x14031dfe0
    void Update(MapObject* object);                            // 0x14031e360
    void SetMotionType(int channel, int type, int stop);       // 0x14031ea90
    void SetPartFlag10000();   // 0x14031b970
    void ClearPartFlag10000();  // 0x140320c70
    int FindPart(int node, int bone) const {
        const auto end = m_model_parts.end();
        auto part = m_model_parts.begin();
        int index = 0;
        for (; part != end; ++part, ++index) {
            if (part->m_node == node && part->m_bone == bone) return index;
        }
        return -1;
    }
    void Restart(MapObject* object);              // 0x14031cc90
    void SetMatrix(const Eva::EmMatrix& matrix);  // 0x14031cd10
    void MoveTo(const Eva::EmMatrix& matrix);
    void SetGroup(const MapModelGroup* parts, int group);  // 0x14031ec20
    void Release();                               // 0x14031eca0
    ~MapObjectModel();                            // 0x140318ab0
    int AddToShadow(MapShadow* shadow, float height);  // 0x140319cf0
    Eva::EmMaterialContainer* GetMaterials(int part) const {
        if (part >= m_materials.size() || !m_materials[part]) return nullptr;
        return m_materials[part]->m_materials;
    }
    MapModelNode* GetNode(unsigned int index) const { return index < m_nodes.size() ? m_nodes[index] : nullptr; }

    void SetClip(int channel, int clip) {
        if (clip >= 0 && clip < m_clips[channel].GetNum()) {
            m_channels[channel].frame = 0.0f;
            m_channels[channel].clip = clip;
        }
    }
    void SetFrame(int channel, float frame) {
        Channel* target = &m_channels[channel];
        target->frame = frame;
    }
    void SetUnknown0c(int channel, float value) { m_channels[channel].unknown10 = value; }
    void SetRate(int channel, float rate) { m_channels[channel].speed = m_channels[channel].base_speed * rate; }
    void SetNextClip(int channel, int clip) {
        if (clip < m_clips[channel].GetNum()) {
            m_channels[channel].next_clip = clip;
        }
    }

    MapObject* m_object;                           // +0x000, the object it was made for
    std::vector<MapModelNode*> m_nodes;            // +0x008
    std::vector<MapMaterialResource*> m_materials; // +0x020
    MapTextureResource* m_textures;              // +0x038
    MapModelNode* m_node;  // +0x040, drawn instead of the single nodes in the second pass
    MapMotionResource* m_motions[2];               // +0x048, by channel. GUESS: type
    std::vector<Eva::EmObject*> m_eva_objects;     // +0x058
    std::vector<Eva::Skeleton*> m_skeletons;       // +0x070
    MapDataResource* m_physics_data;               // +0x088. GUESS: type
    Game::Common::CharaAttachPhysics* m_physics;   // +0x090
    Eva::EmObject* m_draw_object;                  // +0x098, drawn as a whole
    Eva::Skeleton* m_draw_skeleton;                // +0x0a0, drawn as a whole
    Eva::EmMatrix m_matrix;                        // +0x0b0
    Eva::EmMatrix m_inverse;                       // +0x0f0
    MapMotion m_clips[2];                          // +0x130, by channel
    Channel m_channels[2];  // +0x180
    unsigned int m_unknown1b8;      // +0x1b8, flags
    std::vector<std::vector<NodeBone>> m_node_bones;  // +0x1c0, by model node
    std::vector<std::vector<short>> m_motion_nodes;   // +0x1d8, the bones that the data of the first channel moves, by model node
    std::vector<NodeBone> m_draw_bones;               // +0x1f0, of m_node
    int m_node_index;             // +0x208, level of detail; -1 for none, -2 if the parts have their own
    std::vector<float> m_lod_distances;  // +0x210
    std::vector<MapModelGroup> m_lod_groups;      // +0x228
    std::vector<MapModelPart> m_model_parts;      // +0x240
    unsigned char m_unknown258[8];
    Eva::EmVector m_center;       // +0x260
    float m_radius;               // +0x270
    float m_unknown274;           // +0x274
    unsigned char m_unknown278[8];
    Eva::EmVector m_half_size;    // +0x280
    Eva::EmVector m_local_center;  // +0x290, the middle in the space of the model
    unsigned int m_mirror_flags;  // +0x2a0, 1 for a mirror image, 6 for the mode
    unsigned char m_unknown2a4[0xc];
    Eva::EmVector m_mirror_plane;  // +0x2b0
};
static_assert(sizeof(MapObjectModel) == 0x2c0, "MapObjectModel");

// Index of a child shape; 0x7fff is no child.
struct MapShapeId {
    MapShapeId() {}
    explicit MapShapeId(unsigned int index) : value(static_cast<short>(index)) {}
    bool IsValid() const { return value != 0x7fff; }

    short value;
};

// What an object was made from. Opaque but for the way to its text.
struct MapObjectSource {
    struct Text {
        const char* GetText() const {
            return m_text_offset ? reinterpret_cast<const char*>(this) + m_text_offset : nullptr;
        }

        int m_unknown0;
        unsigned int m_text_offset;  // +0x4, from the start of the record
    };
    struct Entry {
        const Text* GetText() const {
            return m_offset ? reinterpret_cast<const Text*>(reinterpret_cast<const char*>(this) + m_offset) : nullptr;
        }

        int m_kind;             // +0x0
        unsigned int m_offset;  // +0x4, from the start of the record
    };
    struct Resource {
        const Entry* GetEntryAt(int index) const { return m_entries[index]; }
        const Entry* GetEntry() const { return m_num == 1 ? GetEntryAt(1) : nullptr; }

        unsigned char m_unknown00[0x38];
        int m_num;                // +0x38
        const Entry** m_entries;  // +0x40
    };

    unsigned char m_unknown00[0x28];
    int m_kind;                  // +0x28
    const Resource* m_resource;  // +0x30
};

// The running jobs of an object, by kind. GUESS: names.
struct MapObjectJobs {
    MapObjectJobs() {
        for (Job::HandlePrefix*& handle : m_handles) handle = nullptr;
    }

    void Clear();                                 // 0x140331450
    void Clear(int kind);                         // 0x1403314a0
    int Has(int kind) const;                      // 0x1403314d0
    void Set(int kind, Job::HandlePrefix* job);   // 0x140331ae0

    Job::HandlePrefix* m_handles[8];
};

// An object placed on a map: its models, its collision bodies and the
// callbacks of the game. The name comes from the RTTI of
// Job::Functor<MapObject> and HavokCommandCallbackFunctor<MapObject>.
// GUESS: member names. Havok objects stay opaque.
class MapObject {
public:
    MapObject();   // 0x140330b00
    ~MapObject();  // 0x140330ec0

    MapObjectModel* GetShownModel(int index) const;  // 0x140335a60
    MapNode* sub_1403373b0(const char* name) const;  // finds a node
    MapNode* sub_140337380(int index) const;         // a node by its place
    void sub_140337650(int woken, int slept, int deferred);
    void sub_140337fd0(int channel, int clip, float frame, float rate, int next_clip, float arg6);
    void* GetUnknown7490() const;  // 0x140337490

    void AttachModels(void* context, void* arg2, void* arg3, void* arg4);  // 0x140331bb0
    void LinkDrawAfter(MapObject* previous);    // 0x140332060
    void LinkUpdateAfter(MapObject* previous);  // 0x140332080
    int AddToShadow(MapShadow* shadow, float height);  // 0x1403320a0
    void CreateModelPhysics(MapPhysicsWorld* physics);  // 0x1403338f0
    void ReleaseModelPhysics(int deferred);             // 0x140333ae0
    void Collect(Eva::EmDrawContext* context, int flags, const MapDrawColor* color);  // 0x140333b40
    // Draws the shown model alone; `custom` picks objects with or without the material flag.
    void Draw(Eva::EmDrawContext* context, int custom, void* arg3);          // 0x140334d10
    void DrawSingle(Eva::EmDrawContext* context, int custom);                // 0x140335670
    void DrawInstanced(Eva::EmDrawContext* context, int custom, void* arg3);  // 0x140335700
    void DrawAlways(Eva::EmDrawContext* context);                            // 0x1403357b0
    float GetUnknown5950() const;                              // 0x140335950
    const char* GetSourceText() const;                         // 0x140335980
    Eva::EmMaterialContainer* GetMaterials(int index) const;   // 0x1403359e0
    Eva::EmObject* GetEvaObject(int index) const;              // 0x140335a30
    Eva::EmTextureContainer* GetTextures(int index) const;         // 0x140335a90
    int GetInstance(const MapShapeId& shape, void** instance) const;   // 0x140336d20
    int GetInstance(unsigned int key, void** instance) const;          // 0x140336db0
    int GetInstanceMatrix(int index, Eva::EmMatrix& matrix) const;     // 0x140336e80
    float GetFrame(int channel) const;    // 0x1403372f0
    int GetClip(int channel) const;       // 0x140337350
    int HasAnimation() const;             // 0x1403374a0
    int HasUnknown7510() const;           // 0x140337510
    int HasMaterialFlag(unsigned int flag) const;  // 0x140337540
    void UpdateInstanceBuffer(void* context, GE::VertexBuffer** result, unsigned int count, const void* data,
                              int index);  // 0x140339440

    static MapObject* Create(MapWorld* world, const MapData* map, int index);  // 0x1403328b0
    MapObject* Clone(const char* name, int arg);                                    // 0x1403322e0
    void DrawPass(Eva::EmDrawContext* context, int flags, const MapDrawColor* color, void* instances);  // 0x140334a20
    void DrawList(Eva::EmDrawContext* context, int flags, const MapDrawColor* color, int lod);  // 0x140333db0
    void DrawShadowList(Eva::EmDrawContext* context, int custom, const MapDrawColor* color, int lod);  // 0x140334e10
    void DrawModel(Eva::EmDrawContext* context, int custom, void* arg3);  // inline only
    GE::VertexBuffer* UpdateDrawBuffer(Eva::EmDrawContext* context, unsigned int count, const void* data,
                                       int index);  // inline only
    // Whether the pass draws objects of its kind.
    int IsKindInPass(int flags) const {
        switch (m_unknown048) {
        case 0:
            if (flags & 0x10) break;
            return 0;
        case 1:
            if (flags & 0x20) break;
            return 0;
        default:
            if (flags & 0x40) break;
            return 0;
        }
        return 1;
    }
    int GetIndex() const;                               // 0x140337480, in the list of its map
    void SetMatrix(const Eva::EmMatrix& matrix, int deferred);      // 0x140338ac0
    void SetPosition(const Eva::EmVector& position, int deferred);  // 0x140339010
    void MarkInstances(const MapDataCell* cell, std::vector<unsigned int>& bits, const Eva::EmVector& point,
                       float radius);                                                 // 0x140336840
    void FindInstances(std::vector<unsigned int>& bits, const Eva::EmVector& point, float radius);  // 0x140335ac0
    void CollectShadowInstances(std::vector<std::vector<void*>>& draws, std::vector<unsigned int>& bits,
                                MapModelTest* test);                                  // 0x140336f10
    void CollectInstances(std::vector<std::vector<void*>>& draws, std::vector<unsigned int>& bits,
                          Eva::EmCamera* camera, int lod, float rate);                // 0x140335cc0
    void UpdateView(Eva::EmCamera* camera, float rate, int lod, int only_test, int clear);  // 0x140339090
    void TestShadow(MapModelTest* test, float rate, int arg3, int arg4, int arg5);     // 0x140339550
    void UpdateStep(float dt, unsigned int timer_flags, int moved, int arg4);          // 0x140339650
    void OnStepJob(Job::HandlePrefix* job);             // 0x1403397a0
    void UpdateSteps();                                 // 0x140339940
    void UpdateModelMatrix();                           // 0x140339ae0
    void Wake(int force, int deferred);          // 0x140331c90
    void ReleasePhysics(int deferred);           // 0x140333950
    int GetDrawNum390(int node) const;           // 0x140336cd0
    int GetDrawNum3a0(int node) const;           // 0x1403372a0
    void Update(float dt, int arg);              // 0x140339f50
    void Reset(int deferred);                    // 0x1403377c0
    void OnResetCommand(void* arg);              // 0x1403379a0
    void Notify(int arg);                        // 0x1403379b0
    void ClearFlag10000000(int with_parts);      // 0x140337a10
    void ForwardToParts7a70(const void* arg1, int arg2);  // 0x140337a70
    void SetBreakCheckCallback(MapBreakCheckCallbackFunctor<void>::Callback callback);    // 0x140337af0
    void SetBreakOffCallback(MapBreakOffCallbackFunctor<void>::Callback callback);        // 0x140337bd0
    void SetBreakPartsCallback(MapBreakPartsCallbackFunctor<void>::Callback callback);    // 0x140337cb0
    void SetContactPointCallback(MapContactPointCallbackFunctor<void>::Callback callback);  // 0x140337d90
    void ForwardToParts7df0(int arg1, int arg2);  // 0x140337df0
    void SetFlag10000(int with_parts);            // 0x140337e60
    void ForwardToParts7ec0(void* arg1, void* arg2, int arg3);  // 0x140337ec0
    void ForwardToParts7f50(void* arg1, int arg2);              // 0x140337f50
    void SetAnimation(int clip, float frame, float rate, int next_clip, float arg5);  // 0x1403382a0
    void SetAnimationArgs(int arg1, int arg2);                  // 0x140338450
    void SetAnimationArgs(int channel, int arg1, int arg2);     // 0x1403384d0
    void SetPhantomEnterCallback(MapPhantomCallbackFunctor<void>::Callback callback);  // 0x1403385b0
    void SetPhantomEnterFunctor(IMapPhantomCallbackFunctor* functor);                  // 0x140338660
    void SetPhantomLeaveCallback(MapPhantomCallbackFunctor<void>::Callback callback);  // 0x140338700
    void SetPhantomLeaveFunctor(IMapPhantomCallbackFunctor* functor);                  // 0x1403387b0
    void SetFlag20000(int enable);            // 0x140338850
    void ClearFlag20000000(int with_parts);   // 0x140338870
    void SetFlag20000000(int with_parts);     // 0x1403388d0
    void SetFlag200000();                     // 0x140338930
    void SetUpdateCallback(MapUpdateCallbackFunctor<void>::Callback callback);  // 0x140338980
    void ClearFlag10000(int with_parts);      // 0x140338a60

    void OnCollectJob(Job::HandlePrefix* job);      // 0x140333c60
    void OnCollectListJob(Job::HandlePrefix* job);  // 0x140334900
    void OnFirstAnimationJob(Job::HandlePrefix* job);  // 0x140339380
    void OnAnimationJob(Job::HandlePrefix* job);  // 0x1403392c0
    void sub_1403397a0(Job::HandlePrefix* job);   // called only
    void sub_140339940(Job::HandlePrefix* job);   // called only
    void OnUpdateJob(Job::HandlePrefix* job);     // 0x14033a090
    void OnFirstUpdateJob(Job::HandlePrefix* job);  // 0x14033a200, called only

    MapNode* GetPart(int index) const { return &m_parts[index]; }
    int IsShown() const { return ~(m_flags >> 16) & 1; }
    int HasShownModel() const { return m_shown_model >= 0 && m_shown_model < m_model_num; }
    // The bodies of 0x140335a60 and 0x1403359e0; the game also has them written into other members.
    MapObjectModel* FindModel(int index) const {
        return index >= 0 && index < m_model_num ? GetModel(index) : nullptr;
    }
    Eva::EmMaterialContainer* FindMaterials(int index) const {
        return index >= 0 && index < m_model_num ? GetModel(index)->GetMaterials(0) : nullptr;
    }
    MapObjectModel* GetModel(int index) const { return &m_models[index]; }

    const MapDataObject* m_data;  // +0x000
    MapWorld* m_world;            // +0x008
    const MapObjectSource* m_source;  // +0x010
    MapPhysicsWorld* m_physics;  // +0x018
    int m_unknown020;            // +0x020
    int m_unknown024;
    std::string m_name;  // +0x028
    short m_unknown048;                  // +0x048, how it is drawn
    unsigned short m_unknown04a;  // +0x04a
    short m_shown_model;          // +0x04c, index of the model that is drawn
    unsigned short m_unknown04e;
    unsigned int m_flags;  // +0x050
    short m_unknown054;     // +0x054, -1
    unsigned char m_unknown056[0xa];
    Eva::EmMatrix m_local;  // +0x060
    Eva::EmMatrix m_matrix;  // +0x0a0
    Eva::EmMatrix m_unknown0e0;  // +0x0e0
    std::vector<Eva::EmMatrix> m_instances;  // +0x120, places of the same shape
    std::vector<std::vector<void*>> m_draws390;  // +0x138, by model node
    std::vector<std::vector<void*>> m_draws3a0;  // +0x150, by model node
    std::vector<unsigned int> m_unknown168;  // +0x168, one bit for each instance near the camera
    std::vector<unsigned int> m_unknown180;  // +0x180, the same for the shadow map
    MapShapeId m_first_shape;         // +0x198, child of the first instance
    std::vector<void*> m_unknown1a0;  // +0x1a0, by child shape
    unsigned int m_unknown1b8;        // +0x1b8, child shapes for each instance
    int m_unknown1bc;
    MapShape* m_shape;  // +0x1c0, of an object that is one trigger volume
    MapBodyId m_body;  // +0x1c8, of an object that is one trigger volume
    unsigned char m_unknown1cc[4];
    GE::VertexBuffer* m_draw_buffers[4];      // +0x1d0, by level of detail
    GE::VertexBuffer* m_instance_buffers[4];  // +0x1f0
    IMapUpdateCallbackFunctor* m_update;  // +0x210
    IMapDrawCallbackFunctor* m_unknown218;  // +0x218, the draw callback; Demo/Stage.cpp sets it
    int m_has_unknown228;  // +0x220
    int m_unknown224;
    void* m_unknown228;                            // +0x228
    IMapPhantomCallbackFunctor* m_phantom_enter;   // +0x230
    IMapPhantomCallbackFunctor* m_phantom_leave;   // +0x238
    int m_part_num;                                // +0x240
    MapNode* m_parts;                              // +0x248
    int m_unknown250;                              // +0x250
    int m_model_num;                               // +0x254
    MapObjectModel* m_models;                      // +0x258
    MapObject* m_next_update;                      // +0x260, updated by the same job
    MapObject* m_next_draw;                        // +0x268, drawn by the same job
    int m_in_draw_list390;                         // +0x270
    int m_in_draw_list3a0;                         // +0x274
    MapObjectJobs m_jobs;                          // +0x278
};
static_assert(offsetof(MapObject, m_matrix) == 0xa0, "MapObject::m_matrix");
static_assert(offsetof(MapObject, m_has_unknown228) == 0x220, "MapObject::m_has_unknown228");
static_assert(offsetof(MapObject, m_name) == 0x28, "MapObject::m_name");
static_assert(offsetof(MapObject, m_jobs) == 0x278, "MapObject::m_jobs");
static_assert(offsetof(MapObject, m_models) == 0x258, "MapObject::m_models");

// The phantom callback of an object the game gave none. 0x140326520, in MapEvent.
void DefaultPhantomCallback(MapObject* object, int arg2, void* arg3, int arg4);

// Declared in MapNode.h; needs the object.
inline void MapNode::RemoveUnbroken(int siblings) {
    if (!m_attachments && !m_breakable) {
        if (m_event && (m_flags & 0x80000) && IsPresent()) {
            sub_140326590(m_object->m_world, m_event, 8, m_object, this, nullptr, -1);
        }
        m_flags |= 0x40000;
        if (m_child) m_child->RemoveUnbroken(1);
    }
    if (m_next && siblings) m_next->RemoveUnbroken(1);
}

}  // namespace XG
