#pragma once
// XG::MapConstraint: a joint between two bodies of the loaded maps. The class
// name comes from RTTI; all member and method names are GUESSES.
#include <cstddef>

#include "Eva/EmMath.h"
#include "XG/MapNode.h"
#include "XG/MapProperty.h"

namespace XG {

void sub_140c830e0(MapPhysicsWorld* physics, unsigned int* ids, int num, int arg4);  // removes joints

class MapConstraint {
public:
    enum { INVALID_ID = 0x7fffffff };

    MapConstraint(MapPhysicsWorld* physics, MapNode* node, const MapProperties* properties);  // 0x140316630
    // 0x140316670
    virtual ~MapConstraint() {
        if (m_id != INVALID_ID) {
            if (m_physics->GetConstraintOwner(m_id) == this) m_physics->SetConstraintOwner(m_id, nullptr);
            sub_140c830e0(m_physics, &m_id, 1, 0);
            m_id = INVALID_ID;
        }
    }
    // The Havok world removed or broke the joint `id`.
    virtual void OnRemoved(unsigned int id);    // 0x140316720
    virtual void OnBroken(unsigned int id);     // 0x140316720, same code
    virtual void OnDestroyed(unsigned int id);  // 0x140316710

    // Each makes a joint of one kind; they stand in a table by kind. GUESS: names.
    void CreateBallAndSocket(int deferred);  // 0x140314a60
    void CreateStiffSpring(int deferred);    // 0x140314bf0
    void CreateHinge(int deferred);          // 0x140314e70
    void CreateLimitedHinge(int deferred);   // 0x140315260
    void CreateRagdoll(int deferred);        // 0x140315af0

    // Adds the joint to the world, now or by the command queue. Takes over the
    // reference to `data`.
    void Create(MapBodyId body_a, MapBodyId body_b, void* data, int deferred);  // 0x140316740
    // Looks up both ends. Returns 0 when one has no body.
    int GetBodies(MapNode** node_a, MapNode** node_b, MapBodyId* body_a, MapBodyId* body_b, Eva::EmVector* position_a,
                  Eva::EmVector* position_b) const;  // 0x1403169a0
    // Puts the object on the list of joints to delete.
    void QueueDelete();  // 0x140316d30

    MapPhysicsWorld* m_physics;         // +0x08
    MapNode* m_node;                    // +0x10
    const MapProperties* m_properties;  // +0x18
    unsigned int m_id;                  // +0x20
};
static_assert(sizeof(MapConstraint) == 0x28, "MapConstraint");

}  // namespace XG
