#pragma once
#include <cstddef>
#include <string>
#include "Eva/EmMath.h"
#include "XG/MapCallbackFunctor.h"

namespace XG {

// The Havok world of a map; opaque here.
struct MapPhysicsWorld {
    void* AllocCommand(int kind);  // 0x1403030c0
};

class MapWorld;

// Head of a part's record in the map file.
struct MapPartData {
    const void* GetBreakData() const {
        return m_break_offset ? reinterpret_cast<const char*>(this) + m_break_offset : nullptr;
    }

    unsigned char m_unknown00[0x0c];
    unsigned int m_break_offset;  // +0x0c, from the start of the record
};

// One collision body of a map object. GUESS: names.
class MapObjectPart {
public:
    void SetUpdateCallback(MapUpdateCallbackFunctor<void>::Callback callback) {
        if (m_update_callback) {
            delete m_update_callback;
            m_update_callback = nullptr;
        }
        if (callback) {
            m_update_callback = new (nullptr, -1, nullptr) MapUpdateCallbackFunctor<void>(callback);
        }
    }
    void SetBreakCheckCallback(MapBreakCheckCallbackFunctor<void>::Callback callback) {
        const void* data = m_data->GetBreakData();
        if (data) {
            if (m_break_check_callback) {
                delete m_break_check_callback;
                m_break_check_callback = nullptr;
            }
            if (callback) {
                m_break_check_callback = new (nullptr, -1, nullptr) MapBreakCheckCallbackFunctor<void>(callback);
            }
        }
    }
    void SetBreakPartsCallback(MapBreakPartsCallbackFunctor<void>::Callback callback) {
        const void* data = m_data->GetBreakData();
        if (data) {
            if (m_break_parts_callback) {
                delete m_break_parts_callback;
                m_break_parts_callback = nullptr;
            }
            if (callback) {
                m_break_parts_callback = new (nullptr, -1, nullptr) MapBreakPartsCallbackFunctor<void>(callback);
            }
        }
    }
    void SetBreakOffCallback(MapBreakOffCallbackFunctor<void>::Callback callback) {
        const void* data = m_data->GetBreakData();
        if (data) {
            if (m_break_off_callback) {
                delete m_break_off_callback;
                m_break_off_callback = nullptr;
            }
            if (callback) {
                m_break_off_callback = new (nullptr, -1, nullptr) MapBreakOffCallbackFunctor<void>(callback);
            }
        }
    }

    void AddFlags(unsigned int flags) { m_flags |= flags; }
    void ClearFlags(unsigned int flags) { m_flags &= ~flags; }

    unsigned char m_unknown000[0x18];
    const MapPartData* m_data;  // +0x018
    unsigned char m_unknown020[0x3c];
    unsigned int m_flags;  // +0x05c
    unsigned char m_unknown060[0x30];
    IMapUpdateCallbackFunctor* m_update_callback;  // +0x090
    unsigned char m_unknown098[0x10];
    IMapBreakCheckCallbackFunctor* m_break_check_callback;  // +0x0a8
    IMapBreakPartsCallbackFunctor* m_break_parts_callback;  // +0x0b0
    IMapBreakOffCallbackFunctor* m_break_off_callback;      // +0x0b8
    unsigned char m_unknown0c0[0x110];
};
static_assert(sizeof(MapObjectPart) == 0x1d0, "MapObjectPart");

// One model of a map object with its two animations. GUESS: names.
class MapObjectModel {
public:
    // The animations a channel can play.
    struct Clips {
        int GetNum() const;  // 0x140329320

        unsigned char m_unknown00[0x28];
    };

    struct Channel {
        float speed;       // +0x00
        int clip;          // +0x04
        float frame;       // +0x08
        float unknown0c;   // +0x0c
        float base_speed;  // +0x10
        int next_clip;     // +0x14
        int unknown18;     // +0x18
    };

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
    void SetUnknown0c(int channel, float value) { m_channels[channel].unknown0c = value; }
    void SetRate(int channel, float rate) { m_channels[channel].speed = m_channels[channel].base_speed * rate; }
    void SetNextClip(int channel, int clip) {
        if (clip < m_clips[channel].GetNum()) {
            m_channels[channel].next_clip = clip;
        }
    }

    unsigned char m_unknown000[0x130];
    Clips m_clips[2];  // +0x130
    unsigned char m_unknown180[4];
    Channel m_channels[2];  // +0x184
    unsigned char m_unknown1bc[0x104];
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
    void* GetUnknown7490() const;  // 0x140337490, called only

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

    void OnAnimationJob(Job::HandlePrefix* job);  // 0x1403392c0, called only
    void OnUpdateJob(Job::HandlePrefix* job);     // 0x14033a090, called only
    void OnFirstUpdateJob(Job::HandlePrefix* job);  // 0x14033a200, called only

    MapObjectPart* GetPart(int index) const { return &m_parts[index]; }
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
    unsigned short m_unknown04c;  // +0x04c
    unsigned short m_unknown04e;
    unsigned int m_flags;  // +0x050
    unsigned char m_unknown054[0xc];
    Eva::EmMatrix m_local;  // +0x060
    Eva::EmMatrix m_matrix;  // +0x0a0
    unsigned char m_unknown0e0[0x140];
    int m_has_unknown228;  // +0x220
    int m_unknown224;
    void* m_unknown228;                            // +0x228
    IMapPhantomCallbackFunctor* m_phantom_enter;   // +0x230
    IMapPhantomCallbackFunctor* m_phantom_leave;   // +0x238
    int m_part_num;                                // +0x240
    MapObjectPart* m_parts;                        // +0x248
    int m_unknown250;                              // +0x250
    int m_model_num;                               // +0x254
    MapObjectModel* m_models;                      // +0x258
    unsigned char m_unknown260[0x18];
    MapObjectJobs m_jobs;                          // +0x278
};
static_assert(offsetof(MapObject, m_matrix) == 0xa0, "MapObject::m_matrix");
static_assert(offsetof(MapObject, m_has_unknown228) == 0x220, "MapObject::m_has_unknown228");
static_assert(offsetof(MapObject, m_name) == 0x28, "MapObject::m_name");
static_assert(offsetof(MapObject, m_jobs) == 0x278, "MapObject::m_jobs");
static_assert(offsetof(MapObject, m_models) == 0x258, "MapObject::m_models");

}  // namespace XG
