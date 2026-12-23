#pragma once
// XG::MapWorld: one loaded map with its objects, their bodies in the Havok
// world and its animation. The class name comes from the RTTI of
// HavokCommandCallbackFunctor<MapWorld>; all member and method names are
// GUESSES. Havok objects stay opaque.
#include <map>
#include <cmath>
#include <string.h>
#include <stdexcept>
#include <vector>

#include "Eva/EmMath.h"
#include "XG/MapCollision.h"
#include "XG/MapObject.h"
#include "XG/MapResource.h"

namespace XG {

namespace Eva { class EmDrawContext; }
namespace Job { class IFunctor; }

class MapFile;
class MapLight;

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
    const char* GetName() const {
        return m_name_offset ? reinterpret_cast<const char*>(this) + m_name_offset : nullptr;
    }

    unsigned int m_name_offset;  // +0x00, of the material; from the start of the entry
    int m_type;                  // +0x04
    float m_dynamic_friction;    // +0x08
    float m_static_friction;     // +0x0c
    float m_restitution;         // +0x10
    float m_unknown14;           // +0x14
};
static_assert(sizeof(MapWorldEntry) == 0x18, "MapWorldEntry");

// How bodies of a map move. GUESS: only the name is known.
struct MapWorldMotion {
    const char* GetName() const {
        return m_name_offset ? reinterpret_cast<const char*>(this) + m_name_offset : nullptr;
    }

    unsigned int m_name_offset;  // +0x00, from the start of the record
    float m_unknown04;           // GUESS: factor of gravity
    float m_unknown08;           // GUESS: factor of time
    float m_unknown0c;
    float m_unknown10;
    float m_unknown14;           // GUESS: damping
    float m_unknown18;           // GUESS: damping of turns
};
static_assert(sizeof(MapWorldMotion) == 0x1c, "MapWorldMotion");

// The light and the fog of a map. GUESS: the names, from the place of the values.
struct MapWorldSettings {
    float m_half_size[3];     // +0x00, half the size and the center of the physics world
    float m_center[3];        // +0x0c
    float m_gravity;          // +0x18
    unsigned int m_flags;     // +0x1c
    float m_direction[3];     // +0x20
    float m_color2c[3];
    float m_color38[3];
    float m_value44;
    float m_value48;
    float m_color4c[3];
    float m_color58[3];
    float m_value64;
    float m_value68;
    float m_value6c;
    float m_shadow_height;    // +0x70
    float m_color74[3];
    float m_value80;
    float m_value84;
    float m_value88;
};

// The resources of one kind in the map file: their data, or the names of their files.
struct MapFileTable {
    int num;
    unsigned int offset;  // of a list of offsets, all from the start of the file
};

// Head of the map file.
struct MapWorldData {
    const MapWorldEntry* GetEntry(int index) const { return GetEntries() + index; }
    const MapWorldEntry* GetEntries() const {
        return m_entry_offset
                   ? reinterpret_cast<const MapWorldEntry*>(reinterpret_cast<const char*>(this) + m_entry_offset)
                   : nullptr;
    }

    template <class T>
    const T* Get(unsigned int offset) const {
        return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    const MapWorldMotion* GetMotions() const {
        return m_motion_offset
                   ? reinterpret_cast<const MapWorldMotion*>(reinterpret_cast<const char*>(this) + m_motion_offset)
                   : nullptr;
    }
    const MapWorldSettings* GetSettings() const {
        return m_settings_offset ? reinterpret_cast<const MapWorldSettings*>(reinterpret_cast<const char*>(this) +
                                                                             m_settings_offset)
                                 : nullptr;
    }
    const char* GetUnknown14() const {
        return m_offset14 ? reinterpret_cast<const char*>(this) + m_offset14 : nullptr;
    }
    MapObjectList* GetLists() const {
        return m_list_offset ? reinterpret_cast<MapObjectList*>(
                                   const_cast<char*>(reinterpret_cast<const char*>(this) + m_list_offset))
                             : nullptr;
    }
    const MapObjectData* GetObjects() const {
        return m_object_offset
                   ? reinterpret_cast<const MapObjectData*>(reinterpret_cast<const char*>(this) + m_object_offset)
                   : nullptr;
    }
    const MapCollisionFileData* GetCollisions() const {
        return m_collision_offset ? reinterpret_cast<const MapCollisionFileData*>(
                                        reinterpret_cast<const char*>(this) + m_collision_offset)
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

    unsigned char m_unknown00[8];
    int m_flags;                  // +0x08, 4: the resources lie in this file
    int m_unknown0c;
    unsigned int m_settings_offset;  // +0x10, all offsets are from the start of the file
    unsigned int m_offset14;         // +0x14, a block of 0xfc bytes, which newer files continue
    int m_entry_num;              // +0x18
    unsigned int m_entry_offset;  // +0x1c
    int m_motion_num;             // +0x20
    unsigned int m_motion_offset;  // +0x24
    int m_list_num;               // +0x28
    unsigned int m_list_offset;   // +0x2c
    int m_object_num;             // +0x30
    unsigned int m_object_offset;  // +0x34
    int m_collision_num;          // +0x38
    unsigned int m_collision_offset;  // +0x3c
    MapFileTable m_nodes;         // +0x40
    MapFileTable m_textures;      // +0x48
    MapFileTable m_materials;     // +0x50
    MapFileTable m_motions;       // +0x58
    int m_num60;                  // +0x60
    unsigned int m_offset64;      // +0x64
    MapFileTable m_models_data;   // +0x68, always files of their own
};

// Counts up to a limit, or down past zero with a negative speed.
struct MapTimer {
    MapTimer() : value(0.0f), speed(1.0f), limit(0.0f) {}  // 0x1403425b0
    ~MapTimer() {}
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
    MapWorld(int index, const MapWorldData* data, const char* directory, MapFile* file);  // 0x140342150
    ~MapWorld();  // 0x1403426d0

    static void Initialize(int count);           // 0x140346390
    static void DestroyAll(int deferred);        // 0x1403482f0
    static void Destroy(int index, int deferred);  // 0x140348520
    static void RestartAt(int index);           // 0x140348ae0
    static void SortAll(int pass);               // 0x14034a1c0

    // Puts the map into a physics world, or into a new one without `physics`. `start` lets the bodies move.
    void AttachPhysics(MapPhysicsWorld* physics, int start, int arg3, unsigned int arg4, int deferred);  // 0x140344520
    void AttachPhysics(MapPhysicsWorld* physics, int arg, unsigned __int64 flags);  // 0x140344bc0
    void ReleasePhysics(int deferred);    // 0x140348590
    void OnReleasePhysics(void* world);   // 0x1403486f0
    void AddMaterials();                  // 0x140344020, tells the physics world the materials of the map
    void AddMotionProperties();           // 0x1403442b0
    void RemoveMaterials();               // 0x140344c00
    void RemoveMotionProperties();        // 0x140344e00
    void SetCollisionFilter(MapPhysicsWorld* physics) const;  // 0x140342ea0, which layers touch each other
    void SetGravity(MapPhysicsWorld* physics) const;          // 0x140342fc0

    // The bits of the materials' custom flags that mean something to the maps. GUESS: the kinds.
    static int GetMaterialFlag(int kind);             // 0x140342b10
    static void SetMaterialFlag(int kind, int flag);  // 0x140342c00
    int HasMaterialFlag(Eva::EmMaterialContainer* materials, int kind) const;  // 0x140342b30
    void ReleaseBuffer(Eva::EmDrawContext* context, GE::VertexBuffer* buffer);  // 0x140342be0, once it is not drawn

    void ClearJobs();                     // 0x140342aa0
    // Two points of a line, start and end.
    struct Line {
        float m_start[3];
        float m_end[3];
    };
    int LimitNodesOnLines(const std::vector<Line>& lines, unsigned int filter);  // 0x140348030, whether one was hit

    int AddToShadow(MapShadow* shadow);  // 0x140343b40
    void ForwardToObjects3b40(void* arg1, int arg2, void* arg3);  // 0x140345000
    void Collect5090(MapJobQueue* queue, Eva::EmDrawContext* context, int flags, const MapDrawColor* color);  // 0x140345090
    void Collect(void* arg1, void* arg2, int arg3, void* arg4);  // 0x140347a00
    void ForwardFlagged4d10(void* arg);   // 0x140345450
    void ForwardAll4d10(void* arg);       // 0x1403454e0

    MapPhysicsWorld* GetPhysics() const { return m_physics; }  // GUESS: from the null tests in Demo/Stage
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

    // "map:material" and "map:motion", with the number of a map without a name.
    void GetMaterialName(int index, std::string* name) const;  // 0x140345910
    void GetMotionName(int index, std::string* name) const;    // 0x140345b30

    void SetData(const MapWorldData* data);       // 0x140347cc0
    // Starts to load the files in `directory`; `file` makes more of its kind.
    void Load(const char* directory, MapFile* file);  // 0x140346c70
    int UpdateLoad();                             // 0x140346590, whether everything is there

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

    // Spread the objects over the jobs so that each gets about the same work; `reserved` jobs are left to others.
    void SortUpdateJobs(int reserved);  // 0x1403435c0
    void SortDrawJobs(int reserved);    // 0x140343020
    void QueueObjectUpdate(MapJobQueue* queue, float dt, int arg3, int deferred, int only_active);  // 0x14034a750
    void AddFlags(unsigned int flags) { m_flags |= flags; }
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
        int m_load;           // +0x0
        MapObject* m_object;  // +0x8, the last one of the job; the others are linked to it
    };

    unsigned char m_unknown000[0x18];
    int m_index;                             // +0x018, among the loaded maps
    int m_unknown01c;
    std::string m_name;                      // +0x020
    MapFile* m_file;                         // +0x040
    const MapWorldData* m_data;              // +0x048
    const MapWorldSettings* m_settings;      // +0x050
    const char* m_unknown058;                // +0x058, a bit for each pair of the 64 collision layers
    const char* m_unknown060;                // +0x060, what follows it in newer files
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
    int m_unknown09c;
    void* m_unknown0a0;
    void* m_unknown0a8;                      // +0x0a8
    float m_unknown0b0;
    int m_unknown0b4;
    int m_unknown0b8;
    int m_unknown0bc;
    void* m_unknown0c0;
    std::vector<MapDrawPass> m_passes;       // +0x0c8
    std::vector<ObjectSlot> m_update_slots;  // +0x0e0
    std::vector<ObjectSlot> m_animation_slots;  // +0x0f8
    unsigned int m_flags;                    // +0x110
    unsigned char m_unknown114[0xc];
    Eva::EmVector m_direction;               // +0x120, this and the next ones from the settings
    Eva::EmVector m_color130;                // +0x130
    Eva::EmVector m_color140;                // +0x140
    float m_value150;
    float m_value154;
    unsigned char m_unknown158[8];
    Eva::EmVector m_color160;                // +0x160
    Eva::EmVector m_color170;                // +0x170
    float m_value180;
    float m_value184;
    float m_value188;
    float m_shadow_height;                   // +0x18c, added to the casters
    Eva::EmVector m_color190;                // +0x190
    float m_value1a0;
    float m_value1a4;
    float m_value1a8;
    int m_unknown1ac;
    Eva::EmMatrix m_matrix;                  // +0x1b0
    int m_unknown1f0;                        // +0x1f0
    int m_unknown1f4;
    MapLight* m_light;                       // +0x1f8
    MapTimer m_timers[4];                    // +0x200
    MapBodyId m_body;                        // +0x230
    MapShape* m_shape;                       // +0x238, the compound shape of all fixed objects
    std::vector<MapNode**> m_shape_nodes;    // +0x240, by child of the compound shape
    std::vector<MapCollisionFile*> m_unknown258;       // +0x258
    std::vector<MapObject*> m_objects;       // +0x270
    std::vector<MapModelNode*> m_nodes;           // +0x288
    std::vector<MapTextureResource*> m_textures;  // +0x2a0
    std::vector<MapMaterialResource*> m_materials;  // +0x2b8
    std::vector<MapMotionResource*> m_motions;  // +0x2d0
    std::vector<MapDataResource*> m_physics_data;  // +0x2e8, of the models
    std::vector<const char*> m_paths[5];     // +0x300, of the files for nodes, textures, materials, motions and data
    int m_load_step;                         // +0x378, see UpdateLoad
    int m_load_index;                        // +0x37c
    int m_load_node;                         // +0x380
    int m_unknown384;                        // +0x384
    int m_draw_num390;                       // +0x388
    int m_draw_num3a0;                       // +0x38c
    DrawLists m_draw_lists390;               // +0x390
    DrawLists m_draw_lists3a0;               // +0x3a0
    std::vector<std::string> m_unknown3b0;   // +0x3b0

    // The record of the object that breaks into pieces of a collision file.
    const MapObjectData* FindBreakable(int collision) const {
        const MapObjectData* result = nullptr;
        const MapObjectData* object = m_data->GetObjects();
        int num = m_data->m_object_num;
        for (int i = 0; i < num; ++i, ++object) {
            if (object->m_collision == collision && (object->m_flags & 0x10)) {
                result = object;
                break;
            }
        }
        return result;
    }

    struct MapGroupFilter* CreateFilter() const;

    // The item of a list, null for an index outside.
    template <class T>
    static T* GetItem(const std::vector<T*>& list, int index) {
        return index >= 0 && index < static_cast<int>(list.size()) ? list[index] : nullptr;
    }
};
extern std::vector<MapWorld*> g_141587a58;  // the loaded maps
extern std::vector<void*> g_141587a40;

static_assert(offsetof(MapWorld, m_matrix) == 0x1b0, "MapWorld::m_matrix");
static_assert(offsetof(MapWorld, m_objects) == 0x270, "MapWorld::m_objects");
static_assert(offsetof(MapWorld, m_unknown384) == 0x384, "MapWorld::m_unknown384");
static_assert(offsetof(MapWorld, m_draw_lists3a0) == 0x3a0, "MapWorld::m_draw_lists3a0");

}  // namespace XG
