#pragma once
#include "XG/MapNode.h"

namespace XG {

class SecondaryBody;

// What the physics world reports about a joint.
struct HavokConstraintEvent {
    enum { REMOVED_BODY = 0x14, REMOVED = 0x15 };  // GUESS: names

    unsigned int m_unknown0;
    unsigned short m_type;  // +0x4
    unsigned int m_id;      // +0x8
};

// Hears what happens to a joint (RTTI, vtable 0x140fcd4b8). The names of the
// virtual functions are GUESSES.
class HavokConstraintCallback {
public:
    virtual ~HavokConstraintCallback() {}  // ??_G 0x140302940
    virtual void OnEvent(const void* input, const HavokConstraintEvent* event);  // 0x140305580
    virtual void vf02(unsigned int id) {}
    virtual void OnBodyRemoved(unsigned int id) {}
    virtual void OnConstraintRemoved(unsigned int id) {}
};

// What a SecondaryConstraint is made from. The numbers after `limit` depend on
// the kind; see Game/Common/ScdFile.h.
struct SecondaryConstraintParam {
    int kind;           // 0 to 13; files make 0, 1, 2, 3 and 6
    float pivot[2][3];  // +0x04, in the space of each body
    float unknown1c;
    float limit;  // +0x20, the joint breaks above it; 0 for never
    union {
        float numbers[6];  // +0x24, kind 1 uses one, kind 2 all
        struct {           // kind 3 and 6
            float axis[2][3];         // +0x24
            float second_axis[2][3];  // +0x3c, at right angles to `axis`
            float unknown54[4];
            union {
                struct {
                    int unknown64;
                    float unknown68[4];
                } kind3;
                struct {
                    float unknown64[3];
                    int unknown70;
                    int unknown74;
                    float unknown78[4];
                    float unknown88;
                    float unknown8c;
                } kind6;
            };
        };
    };
};
static_assert(sizeof(SecondaryConstraintParam) == 0x90, "SecondaryConstraintParam");

// A joint between two bodies of the secondary motion of a model (RTTI, vtable
// 0x140fd1780). Like SecondaryAction it works at once or by the command queue
// of the physics world. GUESS: method and member names.
class SecondaryConstraint : public HavokConstraintCallback {
public:
    enum { INVALID_ID = 0x7fffffff };

    SecondaryConstraint(MapPhysicsWorld* world, SecondaryBody* body_a, SecondaryBody* body_b,
                        const SecondaryConstraintParam* param, int deferred);     // 0x14035c200
    ~SecondaryConstraint() override { Release(0); }                               // ??_G 0x14035c2b0
    void OnEvent(const void* input, const HavokConstraintEvent* event) override;  // 0x14035c970
    void OnBodyRemoved(unsigned int id) override;                                 // 0x14035c470
    void OnConstraintRemoved(unsigned int id) override;                           // 0x14035c430

    void Enable(int deferred);  // 0x14035c310
    // Makes the joint, disabled. Takes over the reference to `data`.
    void Create(SecondaryBody* body_a, SecondaryBody* body_b, void* data, const SecondaryConstraintParam* param,
                int deferred);    // 0x14035c560
    void Destroy(int deferred);  // 0x14035c900, deletes this
    void Release(int deferred);  // 0x14035c9a0
    void Disable(int deferred);  // 0x14035cb60

private:
    typedef void (*CreateFunc)(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                               const SecondaryConstraintParam* param, int deferred);

    void OnEnable(MapPhysicsWorld* world, int arg, void* user);        // 0x14035c3c0
    void OnCreate(MapPhysicsWorld* world, int arg, void* user);        // 0x14035c7e0
    void FreeCommandData(MapPhysicsWorld* world, int arg, void* user);  // 0x14035c8c0
    void OnRelease(MapPhysicsWorld* world, int arg, void* user);       // 0x14035cae0
    void OnDisable(MapPhysicsWorld* world, int arg, void* user);       // 0x14035cc10
    void DeleteSelf(MapPhysicsWorld* world, int arg, void* user);      // folded: 0x140326100

    static CreateFunc s_create[14];  // 0x1414952b0, by kind

    MapPhysicsWorld* m_world;  // +0x08
    unsigned int m_id;         // +0x10
    int m_created;             // +0x14
    int m_enabled;             // +0x18
};
static_assert(sizeof(SecondaryConstraint) == 0x20, "SecondaryConstraint");

}  // namespace XG
