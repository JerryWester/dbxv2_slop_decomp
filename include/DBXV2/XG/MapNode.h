#pragma once
// XG::MapNode: one collision body of a map object, with the fragments it
// breaks into below it. The class name comes from the RTTI of the Havok signal
// slot MemberSlot<MapNode, ...> and the name string "MapNode" given to that
// slot; all member and method names are GUESSES. Havok objects stay opaque.
#include <cstddef>
#include <vector>

#include "Eva/EmMath.h"
#include "XG/MapCallbackFunctor.h"
#include "XG/MapProperty.h"
#include "XG/Monitor.h"

namespace XG {

// A vector of the Havok world.
struct MapVector4 {
    __m128 v;
};

// Handle of a body in the Havok world.
struct MapBodyId {
    struct NoInit {};

    MapBodyId() : value(0xffffff) {}
    explicit MapBodyId(NoInit) {}  // for results. GUESS: that this is a constructor
    bool IsValid() const { return (value & 0xffffff) != 0xffffff; }

    unsigned int value;
};

// One body of the Havok world, as far as it is read here.
struct MapPhysicsBody {
    int GetMotion() const { return *reinterpret_cast<const int*>(m_unknown40); }

    unsigned char m_unknown00[0x30];
    float m_position[4];  // +0x30
    unsigned char m_unknown40[4];  // the index of the motion, 0x7fffffff for none
    unsigned int m_flags;  // +0x44
    unsigned char m_unknown48[0x28];
    unsigned int m_id;  // +0x70
    unsigned char m_unknown74[4];
    int m_unknown78;  // +0x78, -1 while the body is not in the simulation (GUESS)
    unsigned char m_unknown7c[0x14];
    void* m_user_data;  // +0x90
    unsigned char m_unknown98[0x18];
};
static_assert(sizeof(MapPhysicsBody) == 0xb0, "MapPhysicsBody");

struct MapBodyInfo;
struct MapConstraintInfo;
class MapConstraint;
// A table of the Havok world: shape -> reference counted object.
struct MapShapeTable {
    struct Entry {
        void* key;
        void* value;
    };
    struct Map {
        int FindKey(void* const* key) const;  // 0x140ad8f40

        Entry* m_entries;  // +0x0
        int m_size;        // +0x8
        int m_last;        // +0xc
    };

    void Remove(void* shape);  // 0x140caac30

    unsigned char m_unknown00[0x40];
    Map m_map;  // +0x40
};

// Handle of a joint in the Havok world.
struct MapConstraintId {
    MapConstraintId() {}

    unsigned int value;
};

// One joint of the Havok world, as far as it is used here.
struct MapPhysicsConstraint {
    MapBodyId m_bodies[2];  // +0x00
    unsigned char m_unknown08[0xe];
    unsigned short m_flags;  // +0x16
    unsigned char m_unknown18[0x18];
    void* m_owner;  // +0x30
};
static_assert(sizeof(MapPhysicsConstraint) == 0x38, "MapPhysicsConstraint");
struct MapConstraintTable {
    unsigned char m_unknown00[8];
    MapPhysicsConstraint* m_constraints;  // +0x08
    unsigned int m_num;                   // +0x10
};

// The movement of a body. Opaque.
struct MapPhysicsMotion {
    unsigned char m_unknown00[0x80];
};

struct MapActionTable;  // opaque
struct MapNamedMaterials;
struct MapMaterialTags;
struct MapShapeParts;
struct MapMaterialTable;
struct MapMotionPropertiesTable;

// The Havok world of a map, as far as it is used here.
struct MapPhysicsWorld {
    void* AllocCommand(int kind);  // 0x1403030c0
    MapBodyId AddBody(const MapBodyInfo& info, int arg2, int arg3);  // 0x140303490
    MapConstraintId AddConstraint(const MapConstraintInfo& info);    // 0x140303510
    // Adds the joint by the command queue and stores its handle in `id`.
    void QueueConstraint(const MapConstraintInfo& info, MapConstraint* owner, unsigned int* id);  // 0x140308430

    // 0 for a fixed body, 1 for a keyframed one and 2 for a free one.
    int GetMotionType(MapBodyId body) const {
        unsigned int flags = m_bodies[body.value & 0xffffff].m_flags;
        if (flags & 1) return 0;
        return (flags & 4) ? 1 : 2;
    }
    unsigned int IsFixed(MapBodyId body) const { return m_bodies[body.value & 0xffffff].m_flags & 1; }
    void* GetUserData(unsigned int id) const {
        void* result = nullptr;
        unsigned int index = id & 0xffffff;
        if (index != 0xffffff && index < m_body_num && (m_bodies[index].m_flags & 3) && m_bodies[index].m_id == id) {
            result = m_bodies[id & 0xffffff].m_user_data;
        }
        return result;
    }

    bool IsBody(unsigned int index, unsigned int id) const {
        if (index == 0xffffff || index >= m_body_num) return false;
        const MapPhysicsBody& entry = m_bodies[index];
        return (entry.m_flags & 3) && entry.m_id == id;
    }
    bool HasBody(MapBodyId body) const {
        unsigned int index = body.value & 0xffffff;
        if (index == 0xffffff || index >= m_body_num) return false;
        const MapPhysicsBody& entry = m_bodies[index];
        return (entry.m_flags & 3) && entry.m_id == body.value;
    }
    // The values that the game attaches to bodies, by key.
    const struct MapBodyProperties& GetProperties() const {
        return *reinterpret_cast<const MapBodyProperties*>(reinterpret_cast<const char*>(this) + 0x98);
    }

    void* GetConstraintOwner(unsigned int id) const { return m_constraints->m_constraints[id].m_owner; }
    void SetConstraintOwner(unsigned int id, void* owner) { m_constraints->m_constraints[id].m_owner = owner; }

    unsigned char m_unknown000[0x20];
    MapPhysicsBody* m_bodies;  // +0x020
    unsigned int m_body_num;   // +0x028
    unsigned char m_unknown02c[0xec];
    MapPhysicsMotion* m_motions;  // +0x118
    unsigned char m_unknown120[0x318];
    MapConstraintTable* m_constraints;  // +0x438
    unsigned char m_unknown440[0x548];
    MapMaterialTable* m_materials;                  // +0x988
    MapMotionPropertiesTable* m_motion_properties;  // +0x990
    unsigned char m_unknown998[0x80];
    MapActionTable* m_actions;  // +0xa18
    unsigned char m_unknowna20[0x30];
    Monitor m_monitor;        // +0xa50
    MapShapeTable* m_shapes;  // +0xa78
};
static_assert(offsetof(MapPhysicsWorld, m_shapes) == 0xa78, "MapPhysicsWorld::m_shapes");

// The shape of a body. A reference counted Havok object.
struct MapShape {
    // Whether the shape was built for the map and is known to its world.
    bool IsRegistered() const { return (m_flags & 4) && m_unknown58 != -1; }

    unsigned char m_unknown00[0x10];
    unsigned char m_flags;  // +0x10
    unsigned char m_unknown11[2];
    unsigned char m_key_bits;  // +0x13, of a compound shape
    unsigned char m_unknown14[0x44];
    int m_unknown58;  // +0x58
};

// The event a node reports to the map, and the kinds it is reported for.
struct MapEventData {
    const MapProperties* GetAction(int index) const {
        if (index >= 0 && m_num > index) {
            return (m_offset ? reinterpret_cast<const MapProperties*>(reinterpret_cast<const char*>(this) + m_offset)
                             : nullptr) + index;
        }
        return nullptr;
    }

    int m_unknown0;
    unsigned int m_flags;   // +0x4
    int m_num;              // +0x8
    unsigned int m_offset;  // +0xc, of the actions
};

struct MapNodeAttachmentData {
    unsigned int m_layer;  // +0x00, bits 0 to 5
    short m_material;      // +0x04, index of the name of a material
    unsigned char m_unknown06[2];
};
// GUESS: names. A node whose type is not 0 moves (flag 0x100000).
struct MapNodeMoveData {
    unsigned char m_unknown00[6];
    short m_type;  // +0x06
};
struct MapNodeBreakData {
    unsigned char m_unknown00[8];
    int m_unknown08;  // +0x08, the default of a value the attachments get
};

// What the loader makes of a node of the map file: its name and its place among
// the nodes of the object. -1 stands for no node.
struct MapNodeResource {
    std::string m_name;
    unsigned char m_unknown20[0xc];
    int m_parent;  // +0x2c
    int m_child;   // +0x30
    int m_next;    // +0x34
};

// Head of a node's record in the map file.
struct MapNodeData {
    const void* GetBreakData() const {
        return m_break_offset ? reinterpret_cast<const char*>(this) + m_break_offset : nullptr;
    }
    const void* GetUnknown10() const {
        return m_offset10 ? reinterpret_cast<const char*>(this) + m_offset10 : nullptr;
    }

    // The records of the attachments, 8 bytes each.
    const MapNodeAttachmentData* GetAttachments() const {
        return m_attachment_offset ? reinterpret_cast<const MapNodeAttachmentData*>(
                                         reinterpret_cast<const char*>(this) + m_attachment_offset)
                                   : nullptr;
    }
    const MapNodeMoveData* GetMove() const {
        return m_move_offset ? reinterpret_cast<const MapNodeMoveData*>(reinterpret_cast<const char*>(this) + m_move_offset)
                             : nullptr;
    }

    int m_attachment_num;              // +0x00
    unsigned int m_attachment_offset;  // +0x04, from the start of the record, as the others
    unsigned int m_move_offset;        // +0x08
    unsigned int m_break_offset;       // +0x0c
    unsigned int m_offset10;           // +0x10
    unsigned char m_unknown14[4];
    int m_unknown18;     // +0x18
    float m_break_time;  // +0x1c
    float m_matrix[12];  // +0x20, four rows of three
};
static_assert(sizeof(MapNodeData) == 0x50, "MapNodeData");

// What the Havok world passes to a signal slot.
struct MapPhysicsInput {
    const MapPhysicsWorld* m_world;  // +0x00
    unsigned char m_unknown08[0x18];
    unsigned int m_body_index;  // +0x20, which of the two bodies the slot belongs to
};
struct MapContactEvent {
    unsigned int m_unknown00;
    unsigned short m_type;    // +0x04
    unsigned int m_bodies[2];  // +0x08
    union {
        const void* m_manifold;  // +0x10, for type 2
        struct {
            unsigned int m_unknown10;
            unsigned int m_shape_keys[2];  // +0x14
        };
    };
};
struct MapPhantomEvent {
    unsigned char m_unknown00[8];
    unsigned int m_bodies[2];  // +0x08
    unsigned char m_unknown10;
    unsigned char m_status;  // +0x11, 0 for entering and 1 for leaving
    unsigned char m_unknown12[2];
    unsigned int m_shape_keys[2];  // +0x14
};

// Bodies of the Havok wrapper that are not written yet; the names carry the address.
void sub_140326590(MapWorld* world, void* event, int kind, MapObject* object, void* node, void* user, int index);
void sub_1403082a0(MapPhysicsWorld* physics, MapBodyId body);
void sub_1403086f0(MapPhysicsWorld* physics, MapBodyId body, int arg3);
void sub_140c815a0(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4);
void sub_140303920(MapPhysicsWorld* physics, MapBodyId body);
void sub_140308560(MapPhysicsWorld* physics, MapBodyId body, int arg3);
void sub_140308e40(MapPhysicsWorld* physics, MapShape* shape);
void sub_14030ae00(MapShapeTable* shapes, MapShape* shape);
void sub_140ab7e60(void* object);  // removes a reference

// GUESS: a flag word in a class of its own, returned through memory.
struct MapUpdateResult {
    MapUpdateResult() {}
    int value;
};

class MapNode {
public:
    // Something attached to the node; found by index.
    // GUESS: a collision shape. Its methods are in XG/MapAttachment.cpp.
    struct Attachment {
        struct Resource {
            void* m_unknown00;
            const int* m_data;  // +0x08, a record of the map file
            void* GetShape() const { return m_shape; }

            void* m_shape;      // +0x10, counted object of the physics library
        };

        Attachment();       // 0x14033cda0
        ~Attachment() {}
        void Initialize(const Resource* resource, const MapNodeAttachmentData* data, MapNode* node);  // 0x14033d820
        // Add the shape at the place of the node to `parts` and this to `attachments`.
        void Create(MapShapeParts* parts, std::vector<Attachment*>* attachments, const MapNamedMaterials* materials,
                    const MapMaterialTags* tags);  // 0x14033cdc0
        void CreateScaled(MapShapeParts* parts, std::vector<Attachment*>* attachments,
                          const MapNamedMaterials* materials, const Eva::EmMatrix* matrix, const Eva::EmVector* scale,
                          const MapMaterialTags* tags);  // 0x14033d210
        void Place(void* arg1, void* arg2, const Eva::EmMatrix* matrix, const MapNamedMaterials* materials,
                   const MapMaterialTags* tags, void* arg6, int arg7, int layer);  // 0x14033d090
        // -1 as the layer takes the one of the map file.
        void Query(MapShapeParts* parts, const Eva::EmMatrix* matrix, const MapNamedMaterials* materials,
                   const MapMaterialTags* tags, int layer);  // 0x14033d580

        MapNode* m_node;             // +0x00
        const Resource* m_resource;  // +0x08
        const MapNodeAttachmentData* m_data;  // +0x10
        short m_index;               // +0x18, in the list of parts, 0x7fff before
    };

    ~MapNode();  // 0x140329e00, called only

    // GUESS: names of the four calls that go to every attachment.
    void CreateAttachments(void* arg1, void* arg2, void* arg3, void* arg4);  // 0x14032a3c0
    void PlaceAttachments(void* arg1, void* arg2, const Eva::EmMatrix* matrix, void* arg4, void* arg5, void* arg6,
                          int arg7, int arg8);           // 0x14032a430
    void QueryAttachments(void* arg1, const Eva::EmMatrix* matrix, void* arg3, void* arg4, int arg5);  // 0x14032a5e0
    void CreateScaledAttachments(void* arg1, void* arg2, void* arg3, const Eva::EmMatrix* matrix,
                                 const Eva::EmVector* scale, void* arg6);  // 0x14032a990
    void Initialize(const MapNodeResource* resource, const MapNodeData* data, MapObject* object);  // 0x14032c7a0
    // Moves the bodies there in `time`, or at once to the place of the node without one.
    void MoveBodies(const Eva::EmMatrix* matrix, float time, int deferred);  // 0x14032e880
    void SetMatrix(const Eva::EmMatrix* matrix, int deferred);               // 0x14032f050
    void Wake(int notify, int deferred);                 // 0x14032a740
    void WakeAll(int notify, int deferred);              // 0x14032a8e0
    void ApplyImpulse(const Eva::EmVector* impulse, const Eva::EmVector* position, int deferred);  // 0x14032ae30
    void ApplyImpulseAll(const Eva::EmVector* impulse, const Eva::EmVector* position, int deferred,
                         int siblings);                  // 0x14032af80
    void Break(int deferred, const Eva::EmVector* arg2, const Eva::EmVector* arg3);  // 0x14032b100
    void ReleaseBreakBody(int deferred);                 // 0x14032c470
    void ReleasePhysics(int deferred);                   // 0x14032c510
    void SendEventAll(int kind, void* user);             // 0x14032c670
    void Forward7450();                                  // 0x14032c710
    Attachment* GetAttachment(int index) const;          // 0x14032c720
    int IsMoving() const;                                // 0x14032c740
    void OnContact(const MapPhysicsInput& input, const MapContactEvent& event);  // 0x14032cbe0
    void OnPhantom(const MapPhysicsInput& input, const MapPhantomEvent& event);  // 0x14032cdb0
    void OnBroken(const MapPhysicsInput& input, const MapContactEvent& event);   // 0x14032cd90
    void CreatePhysics(MapPhysicsWorld* physics);        // 0x14032cf50
    // The shapes of the two bodies, made at the first call.
    MapShape* CreateShape(MapPhysicsWorld* physics);                  // 0x14032be20, called only
    MapShape* CreateBreakShape(MapPhysicsWorld* physics, int layer);  // 0x14032bc40, called only
    MapShape* PlaceBreakShape(MapPhysicsWorld* physics, int layer);   // 0x14032b500, called only
    void CreatePhysicsAll(MapPhysicsWorld* physics);     // 0x14032dcb0
    void Sleep(int woken, int slept, int deferred);  // 0x14032dce0
    void SleepAll(int woken, int slept, int deferred);   // 0x14032dea0
    void SetLimit(int limit, int siblings);              // 0x14032e080
    void SetFlag20000000(int siblings);                  // 0x14032e110
    void SetVelocity(const Eva::EmVector* velocity, int deferred);   // 0x14032e160
    void Transform(const Eva::EmMatrix* matrix, int deferred);       // 0x14032e230
    void SetContactPointCallback(MapContactPointCallbackFunctor<void>::Callback callback);  // 0x14032e440
    void SetFlag40000(int siblings);                     // 0x14032e630
    void RemoveUnbroken(int siblings);  // 0x14032e680
    void SetUnknownE730(int value, int deferred);        // 0x14032e730
    void SetFlag10000(int siblings);                     // 0x14032e7d0
    void SetFlag10000Unbroken(int siblings) {            // 0x14032e820
        if (!m_attachments && !m_breakable) {
            m_flags |= 0x10000;
            if (m_child) m_child->SetFlag10000Unbroken(1);
        }
        if (m_next && siblings) m_next->SetFlag10000Unbroken(1);
    }
    void SetVelocities(const Eva::EmVector* linear, const Eva::EmVector* angular, int deferred);  // 0x14032ec80
    void SetUnknownEe70(const Eva::EmVector* value, int deferred);  // 0x14032ee70
    void SetMotionType(int type, int deferred);          // 0x14032ef40
    MapUpdateResult UpdateOne(float dt, int arg2, MapUpdateResult arg3, int arg4);  // 0x14032f6c0
    void Update(float dt, int arg2, MapUpdateResult arg3, int arg4);    // 0x140330420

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

    // The name is the first member of what the node was made from.
    const MapNodeResource* GetResource() const { return reinterpret_cast<const MapNodeResource*>(m_name); }

    int IsShown() const { return ~(m_flags >> 16) & 1; }
    // Not yet removed from the map.
    int IsPresent() const { return ~(m_flags >> 18) & 1; }

    MapObject* m_object;         // +0x000
    MapPhysicsWorld* m_physics;  // +0x008
    const std::string* m_name;  // +0x010
    const MapNodeData* m_data;  // +0x018
    MapNode* m_parent;          // +0x020, the node this is a fragment of
    MapNode* m_child;           // +0x028, the first fragment
    MapNode* m_next;            // +0x030
    int m_attachment_num;       // +0x038
    int m_unknown03c;
    Attachment* m_attachments;  // +0x040
    int m_awake;                // +0x048
    int m_body_awake;           // +0x04c
    float GetBreakTime() const { return m_break_time; }

    MapShape* m_shape;          // +0x050
    MapBodyId m_body;           // +0x058
    unsigned int m_flags;       // +0x05c
    int m_breakable;            // +0x060, held together by the body of its fragments
    int m_break_awake;          // +0x064
    MapShape* m_break_shape;    // +0x068
    MapBodyId m_break_body;     // +0x070
    float m_break_time;         // +0x074
    int m_unknown078;
    unsigned char m_unknown07c[4];
    unsigned int m_limit;       // +0x080
    int m_has_event;            // +0x084
    MapEventData* m_event;      // +0x088
    IMapUpdateCallbackFunctor* m_update_callback;  // +0x090
    unsigned char m_unknown098[0x10];
    IMapBreakCheckCallbackFunctor* m_break_check_callback;      // +0x0a8
    IMapBreakPartsCallbackFunctor* m_break_parts_callback;      // +0x0b0
    IMapBreakOffCallbackFunctor* m_break_off_callback;          // +0x0b8
    IMapContactPointCallbackFunctor* m_contact_point_callback;  // +0x0c0
    unsigned char m_unknown0c8[8];
    Eva::EmMatrix m_to_parent;  // +0x0d0
    Eva::EmMatrix m_local;   // +0x110
    Eva::EmMatrix m_matrix;  // +0x150
    Eva::EmMatrix m_unknown190;  // +0x190
};
static_assert(sizeof(MapNode) == 0x1d0, "MapNode");
static_assert(offsetof(MapNode, m_flags) == 0x5c, "MapNode::m_flags");
static_assert(offsetof(MapNode, m_event) == 0x88, "MapNode::m_event");
static_assert(offsetof(MapNode, m_matrix) == 0x150, "MapNode::m_matrix");

}  // namespace XG
