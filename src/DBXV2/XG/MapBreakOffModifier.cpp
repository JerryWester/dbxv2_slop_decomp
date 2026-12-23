// XG::MapBreakOffModifier: which fragments of the map come off when they are hit.
#include "XG/MapBreakOffModifier.h"

#include <emmintrin.h>

namespace XG {

extern unsigned short g_141494f48;  // the property of a body that holds its node

// Finds the values of a property by body; `none` when there are none.
MapBodyNodes* const* sub_140c7d3d0(const void* properties, const unsigned short& key, MapBodyNodes* const& none);
float sub_14032c700(const MapNode* node);  // the impulse at which the node comes off, 0 for never

// Two bodies come apart.
struct MapBreakOffCommand : MapPhysicsCommand {
    MapBreakOffCommand(MapBodyId a, MapBodyId b) : bodies{MapBodyId(MapBodyId::NoInit()), MapBodyId(MapBodyId::NoInit())} {
        size = 0x10;
        filter = 0;
        type = 4;
        subtype = 8;
        bodies[0] = a;
        bodies[1] = b;
    }

    MapBodyId bodies[2];  // +0x08
};

static __forceinline void FindNode(const MapSimulationContext& context, const MapCollisionBody& body, MapNode*& result) {
    unsigned int index = body.m_body->m_id.value & 0xffffff;
    unsigned short key = g_141494f48 + 1;
    MapBodyNodes* const none = nullptr;
    const MapBodyNodes* nodes = *sub_140c7d3d0(context.m_world + 0x98, key, none);
    if (nodes && nodes->Has(index)) {
        MapNode* const* node = &nodes->m_nodes[index];
        if (node) result = *node;
    }
}

// One number in all parts, as the physics library has it.
struct MapSimdReal {
    void SetMass(const MapSolverMotion& motion) {
        __m128i packed = _mm_castpd_si128(_mm_load_sd(reinterpret_cast<const double*>(motion.m_inverse_inertia)));
        __m128 inverse = _mm_castsi128_ps(_mm_unpacklo_epi16(_mm_setzero_si128(), packed));
        SetReciprocal(_mm_shuffle_ps(inverse, inverse, 0xff));
    }
    void SetReciprocal(const __m128& value) {
        __m128 guess = _mm_rcp_ps(value);
        guess = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(2.0f), _mm_mul_ps(guess, value)), guess);
        v = _mm_andnot_ps(_mm_cmpeq_ps(value, _mm_setzero_ps()), guess);
    }
    void SetDot(const __m128& a, const __m128& b) {
        __m128 product = _mm_mul_ps(a, b);
        v = _mm_add_ps(_mm_add_ps(_mm_shuffle_ps(product, product, 0), _mm_shuffle_ps(product, product, 0x55)),
                       _mm_shuffle_ps(product, product, 0xaa));
    }
    float Get() const { return _mm_cvtss_f32(v); }

    __m128 v;
};

// The impulse is estimated from the speed towards each other and both masses.
void MapBreakOffModifier::OnManifold(MapSimulationContext& context, void* shared, const MapCollisionBody& body_a,
                                     const MapCollisionBody& body_b, MapManifoldInfo& manifold) {
    MapNode* node = nullptr;
    MapNode* other = nullptr;
    FindNode(context, body_a, node);
    FindNode(context, body_b, other);
    if (!node && !other) return;
    MapSimdReal mass_a, mass_b, speed_real;
    mass_b.SetMass(*body_b.m_motion);
    mass_a.SetMass(*body_a.m_motion);
    float mass = _mm_cvtss_f32(_mm_add_ps(mass_b.v, mass_a.v));
    speed_real.SetDot(_mm_sub_ps(body_b.m_motion->m_velocity, body_a.m_motion->m_velocity), manifold.m_normal);
    float speed = speed_real.Get();
    if (speed <= 0.0f) return;
    float impulse = speed * mass;
    MapBodyId id = body_a.m_body->m_id;
    MapBodyId other_id = body_b.m_body->m_id;
    for (int i = 0; i < 2; ++i) {
        if (node && node->m_breakable && node->m_break_time <= 0.0f) {
            int breaks;
            if (node->m_break_check_callback) {
                breaks = node->m_break_check_callback->Invoke(node, &context, shared, const_cast<MapCollisionBody*>(&body_a),
                                                              const_cast<MapCollisionBody*>(&body_b), &manifold);
            } else {
                float limit = sub_14032c700(node);
                breaks = limit > 0.0f && impulse >= limit;
            }
            if (breaks) {
                context.m_events->Add(MapBreakOffCommand(id, other_id));
                manifold.m_jacobian->m_impulse = 0;
            }
        }
        MapBodyId swap = id;
        id = other_id;
        other_id = swap;
        node = other;
    }
}

}  // namespace XG
