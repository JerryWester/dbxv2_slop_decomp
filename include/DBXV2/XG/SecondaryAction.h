#pragma once
#include "XG/MapNode.h"

namespace XG {

class SecondaryBody;

// An action of the physics library, reference counted.
struct SecondaryHavokAction {
    void RemoveReference();  // 0x140ab7e60
};

struct MapActionId {
    MapActionId() {}

    unsigned int value;
};
// The actions of the physics world.
struct MapActionTable {
    MapActionId Add(SecondaryHavokAction* action);     // 0x140cab080
    MapActionId Remove(SecondaryHavokAction* action);  // 0x140cab3c0
};

// What a SecondaryAction is made from. See Game/Common/ScdFile.h.
struct SecondaryActionParam {
    int kind;            // only 0 exists, a spring
    union {
        float lengths[7];  // +0x04, scaled with the model
        struct {
            float pivot[2][3];  // in the space of each body
            float length;       // +0x1c, without force; below 0 for the present distance
        };
    };
    float strength;      // +0x20, for each unit of mass. GUESS: name, as the next three
    float damping;       // +0x24
    int on_compression;  // +0x28, works when it is shorter
    int on_extension;    // +0x2c, works when it is longer
};
static_assert(sizeof(SecondaryActionParam) == 0x30, "copied extent");

// A force of the secondary motion of a model: owns one action of the physics
// library, which is created, added, removed and released either at once or by
// the command queue of the physics world (RTTI, vtable 0x140fd1368).
// GUESS: method and member names.
class SecondaryAction {
public:
    SecondaryAction(MapPhysicsWorld* world, SecondaryBody* body_a, SecondaryBody* body_b, const SecondaryActionParam* param,
                    int deferred);  // 0x140357e30
    virtual ~SecondaryAction() { Release(); }  // ??_G 0x140357fc0
    // The physics world removed `action`.
    virtual void OnRemoved(void* action);  // 0x140358050

    void Add(int deferred);      // 0x140358060
    void Destroy(int deferred);  // 0x1403581c0, deletes this
    void Remove(int deferred);   // 0x140358280

private:
    struct CreateData {
        SecondaryHavokAction* action;  // the one to replace
        SecondaryBody* body_a;
        SecondaryBody* body_b;
        SecondaryActionParam param;
    };
    static_assert(sizeof(CreateData) == 0x48, "allocation size");
    typedef void (*CreateFunc)(SecondaryAction* self, SecondaryBody* body_a, SecondaryBody* body_b, const SecondaryActionParam* param,
                               int deferred);

    // Not in the binary on its own.
    void Release() {
        if (!m_created) return;
        if (m_action) {
            if (m_added) {
                m_world->m_actions->Remove(m_action);
                m_added = 0;
            }
            m_action->RemoveReference();
        }
        m_action = nullptr;
        m_created = 0;
        m_added = 0;
    }
    void OnAdd(MapPhysicsWorld* world, int arg, void* user);          // 0x1403580d0
    void OnCreate(MapPhysicsWorld* world, int arg, void* data);       // 0x140358100
    void FreeCommandData(MapPhysicsWorld* world, int arg, void* data);  // 0x1403581a0
    void OnDestroy(MapPhysicsWorld* world, int arg, void* user);    // 0x140358230
    void OnRemove(MapPhysicsWorld* world, int arg, void* user);     // 0x1403582f0
    void DeleteSelf(MapPhysicsWorld* world, int arg, void* action);   // folded: 0x140326100

    static void CreateSpring(SecondaryAction* self, SecondaryBody* body_a, SecondaryBody* body_b,
                             const SecondaryActionParam* param, int deferred);  // 0x1403577b0
    static CreateFunc s_create[1];  // 0x141495220, by kind

    SecondaryHavokAction* m_action;  // +0x08
    MapPhysicsWorld* m_world;  // +0x10
    int m_created;             // +0x18
    int m_added;               // +0x1c
};
static_assert(sizeof(SecondaryAction) == 0x20, "SecondaryAction size");

}  // namespace XG
