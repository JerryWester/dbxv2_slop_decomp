#pragma once
// XG::MapWorld: one loaded map with its objects, their bodies in the Havok
// world and its animation. The class name comes from the RTTI of
// HavokCommandCallbackFunctor<MapWorld>; all member and method names are
// GUESSES. Havok objects stay opaque.
#include <map>
#include <cmath>
#include <string.h>
#include <string>
#include <vector>

#include "Eva/EmMath.h"
#include "XG/MapObject.h"

namespace XG {

namespace Eva { class EmDrawContext; }
namespace Job { class IFunctor; }

class MapFile;
class MapLight;

// What is drawn once for all objects that share it. Opaque but for the counts.
class MapModelNode {
public:
    ~MapModelNode();  // 0x140321830, called only

    unsigned char m_unknown00[0x18];
    void* m_unknown18;  // +0x18, set when the model is an EmObject, not a skeleton
    unsigned char m_unknown20[0x28];
    int m_draw_num390;  // +0x48
    int m_draw_num3a0;  // +0x4c
};

// Resources of the map, held by the map in lists. Opaque.
struct MapResource258 { ~MapResource258(); };  // 0x1403116e0
struct MapResource2a0 { ~MapResource2a0(); };  // 0x1403219f0
struct MapResource2b8 { ~MapResource2b8(); };  // 0x1403217d0
struct MapResource2d0 { ~MapResource2d0(); };  // 0x140321950

// A named list of objects in the map file.
struct MapObjectList {
    const char* GetName() const {
        return m_name_offset ? reinterpret_cast<const char*>(this) + m_name_offset : nullptr;
    }

    unsigned int m_name_offset;  // +0x00, from the start of the entry
    int m_count;                 // +0x04
    int m_unknown08;
};
static_assert(sizeof(MapObjectList) == 0xc, "MapObjectList");

struct MapWorldEntry {
    unsigned char m_unknown00[0x18];
};

// Head of the map file.
struct MapWorldData {
    const MapWorldEntry* GetEntry(int index) const { return GetEntries() + index; }
    const MapWorldEntry* GetEntries() const {
        return m_entry_offset
                   ? reinterpret_cast<const MapWorldEntry*>(reinterpret_cast<const char*>(this) + m_entry_offset)
                   : nullptr;
    }

    // An opaque record that a model can take in place of a resource.
    const void* GetRecord60(int index) const {
        if (index >= 0 && index < m_num60) {
            unsigned int offset = GetOffsets64()[index];
            const char* record = reinterpret_cast<const char*>(this) + offset;
            return offset ? record : nullptr;
        }
        return nullptr;
    }
    const unsigned int* GetOffsets64() const {
        return m_offset64 ? reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + m_offset64)
                          : nullptr;
    }

    unsigned char m_unknown00[0x18];
    int m_entry_num;              // +0x18
    unsigned int m_entry_offset;  // +0x1c, from the start of the file
    unsigned char m_unknown20[8];
    int m_list_num;               // +0x28
    int m_unknown2c;
    int m_object_num;             // +0x30
    unsigned char m_unknown34[0x2c];
    int m_num60;                  // +0x60
    unsigned int m_offset64;      // +0x64, from the start of the file
};

// Counts up to a limit, or down past zero with a negative speed.
struct MapTimer {
    void Set(float value_, float speed_, float limit_) {
        value = value_;
        speed = speed_;
        limit = limit_;
    }
    // Whether the timer wrapped around.
    int Update(float dt) {  // 0x14034a220
        if (speed < 0.0f) {
            if (value > 0.0f) {
                value -= speed * dt;
                if (value <= 0.0f) {
                    if (limit > 0.0f) {
                        value = (floorf(fabsf(value) / limit) + 1.0f) * limit + value;
                        return 1;
                    }
                    value = 0.0f;
                    return 1;
                }
            }
        } else if (speed > 0.0f) {
            value += speed * dt;
            if (limit > 0.0f && value >= limit) {
                value = floorf(value / limit) * limit - value;
                return 1;
            }
        }
        return 0;
    }

    float value;  // +0x0
    float speed;  // +0x4
    float limit;  // +0x8
};

// What is drawn together: a node of a model and the state of its animation.
struct MapDrawKey {
    MapDrawKey() {}
    MapDrawKey(MapModelNode* node_, unsigned short animation_, unsigned short clip_, float frame_) : node(node_) {
        animation = animation_;
        clip = clip_;
        frame = frame_;
    }
    bool operator<(const MapDrawKey& other) const {
        return node < other.node || (node == other.node && bits < other.bits);
    }

    MapModelNode* node;
    union {
        struct {
            unsigned short animation;
            unsigned short clip;
            float frame;
        };
        unsigned __int64 bits;
    };
};

// The job queue these functions fill.
class MapJobQueue {
public:
    virtual ~MapJobQueue();
    virtual void Post(Job::IFunctor* functor, void* owner) = 0;
    virtual Job::HandlePrefix* Submit(Job::IFunctor* functor, void* owner) = 0;
};

struct MapDrawColor {
    int m_unknown0;
    unsigned char m_unknown4;
};

// One pass the objects of a map are drawn in.
struct MapDrawPass {
    int flags;                         // +0x00
    int scene;                         // +0x04, an EmPriorityScene
    unsigned int sub_scene;            // +0x08
    int unknown0c;                     // +0x0c
    const MapDrawColor* color;         // +0x10, the one below when there is any
    MapDrawColor own_color;            // +0x18
};

class MapWorld {
public:
    ~MapWorld();  // 0x1403426d0, called only

    static void Initialize(int count);           // 0x140346390
    static void DestroyAll(int deferred);        // 0x1403482f0
    static void Destroy(int index, int deferred);  // 0x140348520
    static void RestartAt(int index);           // 0x140348ae0
    static void SortAll(int pass);               // 0x14034a1c0

    int AttachPhysics(MapPhysicsWorld* physics, unsigned int arg2, int arg3, unsigned int arg4, int arg5);  // 0x140344520
    int AttachPhysics(MapPhysicsWorld* physics, int arg, unsigned __int64 flags);  // 0x140344bc0
    void ReleasePhysics(int deferred);    // 0x140348590
    void OnReleasePhysics(void* world);   // 0x1403486f0
    void ReleaseShapes();                 // 0x140344e00, called only
    void ReleaseBodies();                 // 0x140344c00, called only

    int AddToShadow(MapShadow* shadow);  // 0x140343b40
    void ForwardToObjects3b40(void* arg1, int arg2, void* arg3);  // 0x140345000
    void Collect5090(MapJobQueue* queue, Eva::EmDrawContext* context, int flags, const MapDrawColor* color);  // 0x140345090
    void Collect(void* arg1, void* arg2, int arg3, void* arg4);  // 0x140347a00
    void ForwardFlagged4d10(void* arg);   // 0x140345450
    void ForwardAll4d10(void* arg);       // 0x1403454e0

    MapBodyId GetBodyId() const;                              // 0x140345610
    // 0x140345620. That the owner is a node is a GUESS: a model starts with its object, too.
    MapNode* FindNodeByShape(unsigned int key, int* instance) const;
    void* GetNode258(int index) const;                        // 0x1403456b0
    const MapWorldEntry* GetEntry(int index) const;           // 0x140345700
    MapObjectList* FindList(const char* name) const;          // 0x140345790
    std::vector<MapObject*>* FindDrawList390(MapModelNode* node, unsigned short animation, float frame, unsigned short clip);  // 0x140345810
    std::vector<MapObject*>* FindDrawList3a0(MapModelNode* node, unsigned short animation, float frame, unsigned short clip);  // 0x140345890
    MapObject* GetObject(int index) const;                    // 0x140345d00
    MapObject* FindObject(const char* name) const;            // 0x140345d30
    MapObject* FindObjectOrList(const char* name, MapObjectList** list);  // 0x140345dc0
    MapTimer* GetTimer(int index);                            // 0x1403460d0

    void ResetMatrix();                          // 0x1403460f0
    void SetMatrix(const Eva::EmMatrix& matrix);  // 0x140349150
    void SetName(const char* name);              // 0x140349430
    void SetTimer(int index, float value, float speed, float limit);  // 0x140349120
    void SetObjectsEnabled(int enable);          // 0x140348b10
    void NotifyObjects(int arg);                 // 0x140348db0
    void SetBreakOffCallback(MapBreakOffCallbackFunctor<void>::Callback callback);      // 0x140348f20
    void SetBreakPartsCallback(MapBreakPartsCallbackFunctor<void>::Callback callback);  // 0x140348fa0
    void SetPhantomEnterCallback(MapPhantomCallbackFunctor<void>::Callback callback);   // 0x140349020
    void SetPhantomLeaveCallback(MapPhantomCallbackFunctor<void>::Callback callback);   // 0x1403490a0

    void SetAnimation(void* animation, float rate, int arg3, int arg4, int arg5);  // 0x140349460
    void StartAnimation(MapJobQueue* queue, void* animation, void* arg3);          // 0x140347a20
    void Update(float dt, int arg2, int arg3);                       // 0x14034a6b0
    void UpdatePhysicsEffects(float dt);                             // 0x14034aaa0
    void Update1f8(float dt);                                        // 0x14034aab0
    void UpdateTimers(float dt, int arg);                            // 0x14034aac0
    void QueueUpdate(MapJobQueue* queue, float dt, int wait);        // 0x14034af90

    void Update35c0(int arg);  // 0x1403435c0, called only
    int Restart();             // 0x140348840
    void Sort(int pass);       // 0x1403498a0
    void DeleteRemoved(int deferred);  // 0x14034b210

    MapObject* AddObject(MapObject* source, const char* name);  // 0x140343cd0
    static MapWorld* Find(const char* name, int first);          // 0x140348e50
    static MapObject* FindObjectByPath(const char* path, MapWorld** world);  // 0x140345e80
    static MapObject* FindObjectByPath(const char* path, MapWorld** world, MapObjectList** list);  // 0x140345f10
    void QueueAnimation(MapJobQueue* queue, void* animation, void* arg3, float rate, int arg5, int arg6);  // 0x140349520
    void QueueAnimation(MapJobQueue* queue, void* animation, void* arg3, float rate, int arg5, int arg6,
                        int wait);  // 0x140349680
    void Clear();                 // 0x14034a3c0
    void ClearDrawLists();        // 0x1403483b0

    typedef std::map<MapDrawKey, std::vector<MapObject*> > DrawLists;
    struct ObjectSlot {
        void* m_unknown0;
        MapObject* m_object;  // +0x8
    };

    unsigned char m_unknown000[0x20];
    std::string m_name;                      // +0x020
    MapFile* m_file;                         // +0x040
    const MapWorldData* m_data;              // +0x048
    unsigned char m_unknown050[0x18];
    MapObjectList* m_lists;                  // +0x068
    MapPhysicsWorld* m_physics;              // +0x070
    float m_dt;                              // +0x078
    int m_unknown07c;
    unsigned int m_timer_flags;              // +0x080
    int m_unknown084;
    void* m_animation;                       // +0x088
    float m_animation_rate;                  // +0x090
    int m_unknown094;                        // +0x094
    int m_unknown098;                        // +0x098
    unsigned char m_unknown09c[0xc];
    void* m_unknown0a8;                      // +0x0a8
    unsigned char m_unknown0b0[0x18];
    std::vector<MapDrawPass> m_passes;       // +0x0c8
    std::vector<ObjectSlot> m_update_slots;  // +0x0e0
    std::vector<ObjectSlot> m_animation_slots;  // +0x0f8
    unsigned int m_flags;                    // +0x110
    unsigned char m_unknown114[0x78];
    float m_shadow_height;                   // +0x18c, added to the casters
    unsigned char m_unknown190[0x20];
    Eva::EmMatrix m_matrix;                  // +0x1b0
    int m_unknown1f0;                        // +0x1f0
    int m_unknown1f4;
    MapLight* m_light;                       // +0x1f8
    MapTimer m_timers[4];                    // +0x200
    MapBodyId m_body;                        // +0x230
    MapShape* m_shape;                       // +0x238, the compound shape of all fixed objects
    std::vector<MapNode**> m_shape_nodes;    // +0x240, by child of the compound shape
    std::vector<MapResource258*> m_unknown258;       // +0x258
    std::vector<MapObject*> m_objects;       // +0x270
    std::vector<MapModelNode*> m_nodes;           // +0x288
    std::vector<MapResource2a0*> m_unknown2a0;  // +0x2a0
    std::vector<MapResource2b8*> m_unknown2b8;  // +0x2b8
    std::vector<MapResource2d0*> m_unknown2d0;  // +0x2d0
    std::vector<MapResource2b8*> m_unknown2e8;  // +0x2e8, physics data of the models. GUESS: type
    unsigned char m_unknown300[0x84];
    int m_unknown384;                        // +0x384
    int m_draw_num390;                       // +0x388
    int m_draw_num3a0;                       // +0x38c
    DrawLists m_draw_lists390;               // +0x390
    DrawLists m_draw_lists3a0;               // +0x3a0
    std::vector<std::string> m_unknown3b0;   // +0x3b0

    // The item of a list, null for an index outside.
    template <class T>
    static T* GetItem(const std::vector<T*>& list, int index) {
        return index >= 0 && index < static_cast<int>(list.size()) ? list[index] : nullptr;
    }
};
extern std::vector<MapWorld*> g_141587a58;  // the loaded maps
extern std::vector<void*> g_141587a40;

inline void MapWorld::DestroyAll(int deferred) {
    int count = static_cast<int>(g_141587a58.size());
    if (deferred) {
        for (int i = 0; i < count; ++i) {
            MapWorld* world = g_141587a58[i];
            if (world) world->m_flags |= 0x8000000;
        }
    } else {
        for (int i = 0; i < count; ++i) {
            MapWorld* world = g_141587a58[i];
            if (world) delete world;
        }
        g_141587a58.clear();
        g_141587a40.clear();
    }
}

static_assert(offsetof(MapWorld, m_matrix) == 0x1b0, "MapWorld::m_matrix");
static_assert(offsetof(MapWorld, m_objects) == 0x270, "MapWorld::m_objects");
static_assert(offsetof(MapWorld, m_unknown384) == 0x384, "MapWorld::m_unknown384");
static_assert(offsetof(MapWorld, m_draw_lists3a0) == 0x3a0, "MapWorld::m_draw_lists3a0");

}  // namespace XG
