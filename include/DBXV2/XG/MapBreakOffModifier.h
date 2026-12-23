#pragma once
// XG::MapBreakOffModifier (RTTI): tells the Havok world that a fragment comes
// off when something hits it hard enough. The base class, the arguments and
// the numbers of the slots belong to the physics library and are described
// only as far as they are read; their names are GUESSES.
#include <xmmintrin.h>

#include "XG/MapNode.h"

namespace XG {

struct MapSolverBody {
    unsigned char m_unknown00[0x70];
    MapBodyId m_id;  // +0x70
};
struct MapSolverMotion {
    unsigned char m_unknown00[0x20];
    short m_inverse_inertia[4];  // +0x20, the upper halves of floats; the last is the inverse mass
    unsigned char m_unknown28[0x18];
    __m128 m_velocity;  // +0x40
};
struct MapCollisionBody {
    const MapSolverBody* m_body;
    const MapSolverMotion* m_motion;
};
struct MapContactJacobian {
    unsigned char m_unknown00[0x3a];
    unsigned short m_impulse;  // +0x3a, 0 leaves the contact without effect
};
struct MapManifoldInfo {
    unsigned char m_unknown00[0x10];
    __m128 m_normal;  // +0x10
    unsigned char m_unknown20[0x88];
    MapContactJacobian* m_jacobian;  // +0xa8
};

// The nodes by body: a bit for each body that has one.
struct MapBodyNodes {
    bool Has(unsigned int index) const { return m_num > index && (m_bits[index >> 5] >> (index & 0x1f)) & 1; }

    void* m_unknown00;
    const unsigned int* m_bits;  // +0x08
    unsigned char m_unknown10[8];
    unsigned int m_num;  // +0x18
    unsigned char m_unknown1c[4];
    MapNode* const* m_nodes;  // +0x20
};

struct MapPhysicsCommand {
    unsigned short size;
    unsigned char filter;
    unsigned char type;
    unsigned short subtype;
};
struct MapPhysicsEvents {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void Add(const MapPhysicsCommand& command);
};
struct MapSimulationContext {
    void* m_unknown000;
    unsigned char* m_world;  // +0x008
    unsigned char m_unknown010[0x3a0];
    MapPhysicsEvents* m_events;  // +0x3b0
};

class MapBreakOffModifier {
public:
    virtual ~MapBreakOffModifier();
    virtual void vf01();
    virtual void vf02();
    virtual void OnManifold(MapSimulationContext& context, void* shared, const MapCollisionBody& body_a,
                            const MapCollisionBody& body_b, MapManifoldInfo& manifold);  // 0x140310420
};

}  // namespace XG
