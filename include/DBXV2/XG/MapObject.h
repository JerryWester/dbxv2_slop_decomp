#pragma once
#include <vector>
#include <cstddef>
#include <string>
#include "Eva/EmMath.h"
#include "XG/MapCallbackFunctor.h"
#include "XG/MapNode.h"

namespace XG {

class MapWorld;

// What is drawn once for all objects that share it.
class MapModelNode;

// One model of a map object with its two animations. GUESS: names.
class MapObjectModel {
public:
    // The animations a channel can play.
    struct Clips {
        int GetNum() const;  // 0x140329320

        unsigned char m_unknown00[0x28];
    };

    struct Channel {
        int flags;         // +0x00, 1 for whole frames only
        float speed;       // +0x04
        int clip;          // +0x08
        float frame;       // +0x0c
        float unknown10;   // +0x10
        float base_speed;  // +0x14
        int next_clip;     // +0x18
    };

    // The frame to show, rounded down when the channel has whole frames only.
    float GetFrame(int channel) const {  // 0x140345af0
        const Channel& source = m_channels[channel];
        float frame = source.frame;
        if (source.flags & 1) return static_cast<float>(static_cast<int>(frame < 0.0f ? frame - 0.99999988f : frame));
        return frame;
    }
    int IsUnknownB9a0() const;  // 0x14031b9a0, called only
    int IsUnknownB9b0() const;  // 0x14031b9b0, called only
    int IsUnknownB9c0() const;  // 0x14031b9c0, called only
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

    void* m_unknown000;
    std::vector<MapModelNode*> m_nodes;  // +0x008
    unsigned char m_unknown020[0x20];
    MapModelNode* m_node;  // +0x040, drawn instead of the single nodes in the second pass
    unsigned char m_unknown048[0xe8];
    Clips m_clips[2];  // +0x130
    Channel m_channels[2];  // +0x180
    unsigned char m_unknown1b8[0x50];
    int m_node_index;             // +0x208
    std::vector<int> m_node_ids;  // +0x210
    unsigned char m_unknown228[0x78];
    unsigned int m_mirror_flags;  // +0x2a0, 1 for a mirror image, 6 for the mode
    unsigned char m_unknown2a4[0xc];
    Eva::EmVector m_mirror_plane;  // +0x2b0
};
static_assert(sizeof(MapObjectModel) == 0x2c0, "MapObjectModel");

// Head of an object's record in the map file.
struct MapObjectData {
    const void* GetUnknown10() const {
        return m_offset10 ? reinterpret_cast<const char*>(this) + m_offset10 : nullptr;
    }

    unsigned char m_unknown00[0x10];
    unsigned int m_offset10;  // +0x10, from the start of the record
};

namespace Job { struct HandlePrefix; }

// The running jobs of an object, by kind. GUESS: names. Called only.
struct MapObjectJobs {
    unsigned char m_unknown00[8];
};

// An object placed on a map: its models, its collision bodies and the
// callbacks of the game. The name comes from the RTTI of
// Job::Functor<MapObject> and HavokCommandCallbackFunctor<MapObject>.
// GUESS: member names. Havok objects stay opaque.
class MapObject {
public:
    ~MapObject();  // 0x140330ec0, called only

    MapObjectModel* GetShownModel(int index) const;  // 0x140335a60, called only
    MapNode* sub_1403373b0(const char* name) const;  // finds a node
    MapNode* sub_140337380(int index) const;         // a node by its place
    void sub_140337650(int arg1, int force, int deferred);
    void sub_140337fd0(int motion, int arg2, float frame, float arg4, int arg5, float lerp_time);
    void* GetUnknown7490() const;  // 0x140337490, called only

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

    void OnCollectJob(Job::HandlePrefix* job);      // 0x140333c60, called only
    void OnCollectListJob(Job::HandlePrefix* job);  // 0x140334900, called only
    void OnFirstAnimationJob(Job::HandlePrefix* job);  // 0x140339380, called only
    void OnAnimationJob(Job::HandlePrefix* job);  // 0x1403392c0, called only
    void OnUpdateJob(Job::HandlePrefix* job);     // 0x14033a090
    void OnFirstUpdateJob(Job::HandlePrefix* job);  // 0x14033a200, called only

    MapNode* GetPart(int index) const { return &m_parts[index]; }
    int IsShown() const { return ~(m_flags >> 16) & 1; }
    MapObjectModel* GetModel(int index) const { return &m_models[index]; }

    const MapObjectData* m_data;  // +0x000
    MapWorld* m_world;            // +0x008
    unsigned char m_unknown010[8];
    MapPhysicsWorld* m_physics;  // +0x018
    int m_unknown020;            // +0x020
    int m_unknown024;
    std::string m_name;  // +0x028
    unsigned short m_unknown048;
    unsigned short m_unknown04a;  // +0x04a
    short m_shown_model;          // +0x04c, index of the model that is drawn
    unsigned short m_unknown04e;
    unsigned int m_flags;  // +0x050
    unsigned char m_unknown054[0xc];
    Eva::EmMatrix m_local;  // +0x060
    Eva::EmMatrix m_matrix;  // +0x0a0
    unsigned char m_unknown0e0[0x58];
    std::vector<std::vector<void*>> m_draws390;  // +0x138, by model node
    std::vector<std::vector<void*>> m_draws3a0;  // +0x150, by model node
    unsigned char m_unknown168[0x38];
    std::vector<void*> m_unknown1a0;  // +0x1a0
    int m_unknown1b8;                 // +0x1b8
    int m_unknown1bc;
    MapShape* m_shape;  // +0x1c0, of an object that is one trigger volume
    MapBodyId m_body;  // +0x1c8, of an object that is one trigger volume
    unsigned char m_unknown1cc[0x44];
    IMapUpdateCallbackFunctor* m_update;  // +0x210
    unsigned char m_unknown218[8];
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
    unsigned char m_unknown268[8];
    int m_in_draw_list390;                         // +0x270
    int m_in_draw_list3a0;                         // +0x274
    MapObjectJobs m_jobs;                          // +0x278
};
static_assert(offsetof(MapObject, m_matrix) == 0xa0, "MapObject::m_matrix");
static_assert(offsetof(MapObject, m_has_unknown228) == 0x220, "MapObject::m_has_unknown228");
static_assert(offsetof(MapObject, m_name) == 0x28, "MapObject::m_name");
static_assert(offsetof(MapObject, m_jobs) == 0x278, "MapObject::m_jobs");
static_assert(offsetof(MapObject, m_models) == 0x258, "MapObject::m_models");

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
