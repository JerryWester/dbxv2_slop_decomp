#pragma once
#include "Eva/EmMath.h"
#include "XG/MapNode.h"

namespace XG {

// A handle that starts without a value, unlike MapBodyId.
struct BodyHandle {
    BodyHandle() {}
    BodyHandle& operator=(MapBodyId id) {
        value = id.value;
        return *this;
    }
    bool IsValid() const { return (value & 0xffffff) != 0xffffff; }
    operator MapBodyId() const {
        MapBodyId id;
        id.value = value;
        return id;
    }

    unsigned int value;
};

// What a SecondaryBody is made from: its shape and its other properties, both
// with the lengths of the world. GUESS: names; see Game/Common/ScdFile.h.
struct SecondaryBodyShape {
    SecondaryBodyShape() {
        for (int i = 0; i < 7; ++i) words[i] = 0;
    }

    // 1: a box; size[0..2] are half of its edges.
    // 2: a sphere; size[0] is the radius.
    // 3: a convex shape made from the point size[1..3]; not understood.
    // 4: a capsule along the y axis; size[0] is the radius, size[2] and size[5] are
    //    the heights of the two ends.
    int kind;
    float offset[3];
    float rotation[3];  // degrees; turns about x first, then y, then z
    float radius;       // +0x1c, by which a box is rounded; kind 3 has it too
    union {             // +0x20
        float size[7];
        int words[7];
    };
};
static_assert(sizeof(SecondaryBodyShape) == 0x3c, "SecondaryBodyShape");
struct SecondaryBodyParam {
    SecondaryBodyParam() : motion(0), unknown24(0), unknown28(0) {}

    int motion;  // see MapPhysicsWorld::GetMotionType
    int unknown04;  // to the body info, +0x16; GUESS: quality
    int unknown08;  // to the body info, +0x10; GUESS: collision filter
    float mass;     // +0x0c; a negative one is a density
    // Friction of a moving body, friction of a resting one, restitution, and a
    // number of the motion properties (+0x18; GUESS: damping).
    float unknown10[4];
    float unknown20;  // motion properties, +0x1c; GUESS: damping of turns
    int unknown24;
    int unknown28;
    // Motion properties +0x08 and +0x0c (GUESS: factors of gravity and time), then
    // the two factors of the drag (SecondaryBody +0x260 and +0x264).
    float unknown2c[4];
    float unknown3c[3];  // length, moves the center of mass
    float unknown48;     // factors of the moments of inertia about x, y and z
    float unknown4c;
    float unknown50;
};
static_assert(sizeof(SecondaryBodyParam) == 0x54, "SecondaryBodyParam");

// One part of the secondary motion of a model, moved by a body of the physics
// world. The class name comes from the RTTI of its command functor (vtable
// 0x140fd15f8); all other names are GUESSES. Functions with `deferred` act at
// once or by the command queue of the physics world.
class SecondaryBody {
public:
    // The last four arguments are only passed on to Create.
    SecondaryBody(MapPhysicsWorld* world, int kind, const Eva::EmMatrix* matrix, const void* shape, const void* param,
                  int deferred);  // 0x140358480
    ~SecondaryBody();               // 0x140358600

    void Add(int deferred);  // 0x1403586e0
    void ApplyImpulse(const Eva::EmVector* impulse, int deferred);  // 0x140358950
    void Stop(int deferred);                                        // 0x140358b30
    void Create(const Eva::EmMatrix* matrix, const void* shape, const void* param, int deferred);  // 0x140358cb0
    void GetVelocities(Eva::EmVector* linear, Eva::EmVector* angular) const;                      // 0x1403599d0
    void GetLinearVelocity(Eva::EmVector* velocity) const;                                        // 0x140359a90
    BodyHandle GetHandle() const { return m_id; }
    float GetMassFactor() const { return m_unknown178; }
    void GetScale(float* scale) const;                       // 0x140359af0, the lengths of the rows of m_local
    float GetMass() const;                                   // 0x140359b80, 0 unless it moves freely
    int GetMotionType() const;                               // 0x140359c70, see MapPhysicsWorld
    void GetBoneMatrix(Eva::EmMatrix* matrix) const;         // 0x140359cd0
    Eva::EmMatrix GetMatrix() const;                         // 0x140359d80
    void GetMatrix(Eva::EmMatrix* matrix) const;             // 0x140359e00
    void GetPosition(Eva::EmVector* position) const;         // 0x140359e40
    int IsFree() const;                                      // 0x140359ea0
    void Release(int deferred, int destroy);                 // 0x140359ef0, `destroy` only with `deferred`
    void Remove(int deferred);                               // 0x14035a310
    void SetVelocities(const Eva::EmVector* linear, const Eva::EmVector* angular, int deferred);  // 0x14035a4d0
    void SetCenter(const Eva::EmVector* center);             // 0x14035a740
    void SetLimits(float a, float b);                        // 0x14035a7a0, in radians
    void SetLimitsDegrees(float a, float b);                 // 0x14035a9c0
    void SetAxis(const Eva::EmVector* axis);                 // 0x14035a9e0
    void SetBoneMatrix(const Eva::EmMatrix* bone, int deferred);  // 0x14035acf0
    // Moves there within `seconds` instead of jumping.
    void MoveToBoneMatrix(const Eva::EmMatrix* bone, float seconds, int deferred);  // 0x14035af50
    void SetMatrix(const Eva::EmMatrix* matrix, int deferred);                      // 0x14035b1e0

    void OnAdd(MapPhysicsWorld* world, int arg, void* user);            // 0x140358830
    void OnCreate(MapPhysicsWorld* world, int arg, void* user);         // 0x1403598b0
    void FreeCreateData(MapPhysicsWorld* world, int arg, void* user);   // 0x140359940
    void OnMoveTo(MapPhysicsWorld* world, int arg, void* user);         // 0x1403588e0
    void OnApplyImpulse(MapPhysicsWorld* world, int arg, void* user);   // 0x140358ad0
    void OnStop(MapPhysicsWorld* world, int arg, void* user);           // 0x140358c00
    void OnRelease(MapPhysicsWorld* world, int arg, void* user);        // 0x14035a120
    void FreeReleaseData(MapPhysicsWorld* world, int arg, void* user);  // 0x14035a2a0
    void OnRemove(MapPhysicsWorld* world, int arg, void* user);         // 0x14035a430
    void OnSetVelocities(MapPhysicsWorld* world, int arg, void* user);  // 0x14035a6b0
    void OnSetMatrix(MapPhysicsWorld* world, int arg, void* user);      // 0x14035ac70
    void FreeCommandData(MapPhysicsWorld* world, int arg, void* user);  // folded: 0x1403581a0

    int m_kind;                      // +0x000
    Eva::EmMatrix m_local;           // +0x010, from the bone to the body
    Eva::EmMatrix m_local_inverse;   // +0x050
    Eva::EmMatrix m_unknown090;      // +0x090, to the parent node when the nodes were last set; MoveToNodes puts GetMatrix here
    Eva::EmMatrix m_unknown0d0;      // +0x0d0, GetMatrix at the last update
    Eva::EmMatrix m_center_matrix;   // +0x110
    Eva::EmVector m_moved_center;    // +0x150, m_center through m_center_matrix
    void* m_shape;                   // +0x160, a counted object of the physics library
    BodyHandle m_id;                 // +0x168
    MapPhysicsWorld* m_world;        // +0x170
    float m_unknown178;              // +0x178, what the mass of the parameters was multiplied by
    int m_created;                   // +0x17c
    int m_added;                     // +0x180
    int m_unknown184;                // +0x184, m_center stays at its place under the parent node
    unsigned char m_unknown188[8];
    Eva::EmVector m_center;          // +0x190
    int m_unknown1a0;                // +0x1a0, 0 turns freely, 1 not about m_axis, else only about it within the limits
    Eva::EmVector m_axis;            // +0x1b0
    float m_min;                     // +0x1c0
    float m_max;                     // +0x1c4
    float m_cos_min;                 // +0x1c8
    float m_cos_max;                 // +0x1cc
    Eva::EmVector m_side;            // +0x1d0, at right angles to m_axis
    Eva::EmMatrix m_min_matrix;      // +0x1e0, the turn by m_min
    Eva::EmMatrix m_max_matrix;      // +0x220
    // Factors of the drag, see CharaAttachPhysics::Update.
    float m_unknown260;              // +0x260, against the speed of the model while that is fast
    float m_unknown264;              // +0x264, against the speed of this body otherwise
};
static_assert(sizeof(SecondaryBody) == 0x270, "SecondaryBody");

}  // namespace XG
