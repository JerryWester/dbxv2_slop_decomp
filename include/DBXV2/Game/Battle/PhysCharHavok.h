#pragma once
// The physics library as far as PhysChar and PhysVarChar use it. Only for their
// source files; all names are guesses.
#include <math.h>

#include "Eva/EmMath.h"
#include "Game/Battle/MobStatsB0.h"
#include "XG/HavokWorld.h"
#include "XG/MapNode.h"

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

int sub_140c899e0(int arg1, int arg2, int arg3, int arg4);  // the size of a shape

namespace Game {
namespace Battle {

class Mob;

struct PhysAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct PhysThreadMemory {
    unsigned char m_unknown00[0x58];
    PhysAllocator* m_heap58;
};
extern unsigned long g_1418873e4;  // TLS index

static inline void* AllocPhysics(int size) {
    return static_cast<PhysThreadMemory*>(TlsGetValue(g_1418873e4))->m_heap58->BlockAlloc(size);
}

struct PhysPartIndex {
    explicit PhysPartIndex(int index) : value(static_cast<unsigned short>(index)) {}

    unsigned short value;
};
struct PhysCharFilter {
    struct Part {
        unsigned char m_unknown00[0xc];
        unsigned int m_flags0c;
        unsigned char m_unknown10[0x70];
    };

    void sub_140c8d3c0(PhysPartIndex index, bool on);

    unsigned char m_unknown00[0x70];
    Part* m_parts70;
    int m_count78;
};

union PhysPoint {
    __m128 v;
    float f[4];
};
struct PhysCapsuleShape {
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    PhysCapsuleShape(const PhysPoint& a, const PhysPoint& b, float radius);  // 0x140c8cca0

    unsigned char m_unknown00[8];
    unsigned short m_size08;
};

void sub_140ab7e60(void* object);  // gives a counted object back
// Attaches a value to a body under a key.
void sub_14013e5f0(void* bodies, MapBodyId body, unsigned short key, Mob* const* value);

namespace {

// Mob names +0x300 a radius and +0x304 a height; the capsule in slot 11 uses them the other way round.
inline float GetHeight(const MobStatsB0& stats) { return stats.m_radius250; }
inline float GetRadius(const MobStatsB0& stats) { return stats.m_height254; }

template <class T>
inline void Release(T*& object) {
    if (object != nullptr) {
        sub_140ab7e60(object);
        object = nullptr;
    }
}

inline HavokWorld* GetHavok(MapPhysicsWorld* world) { return reinterpret_cast<HavokWorld*>(world); }

inline MapPhysicsBody& GetWorldBody(MapPhysicsWorld* world, MapBodyId id) {
    MapPhysicsBody* bodies = world->m_bodies;
    return bodies[id.value & 0xffffff];
}
inline bool HasBody(const MapPhysicsWorld* world, MapBodyId id) {
    const unsigned int index = id.value & 0xffffff;
    if (index >= world->m_body_num) {
        return false;
    }
    const MapPhysicsBody& body = world->m_bodies[index];
    return (body.m_flags & 3) != 0 && body.m_id == id.value;
}
inline bool IsSimulated(const MapPhysicsWorld* world, MapBodyId id) {
    return HasBody(world, id) && world->m_bodies[id.value & 0xffffff].m_unknown78 + 1 != 0;
}
inline float LengthSq(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline float Length(const Eva::EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }

__forceinline void Normalize(Eva::EmVector& v) {
    float length = Length(v);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}

inline Eva::EmVector Plus(Eva::EmVector a, Eva::EmVector b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}
inline Eva::EmVector Minus(Eva::EmVector a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(a.v, b.v));
    return r;
}
inline Eva::EmVector Times(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_mul_ps(a.v, b.v);
    return a;
}
inline Eva::EmVector Scale(Eva::EmVector a, float scale) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(a.v, _mm_set1_ps(scale)));
    return r;
}

}  // namespace

}  // namespace Battle
}  // namespace Game
}  // namespace XG
