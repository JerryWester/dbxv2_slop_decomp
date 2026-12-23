#pragma once
#include "Eva/EmMath.h"
#include "XG/MapNode.h"

// What the game fills in to make a body of the physics world. The types belong
// to the physics library and stay opaque; the comments give the addresses. The
// same layout is in XG/SecondaryBody.cpp, with the parts only used there. A file
// can only have one of the two.

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

// A counted object of the library.
struct MapPhysicsRef {
    ~MapPhysicsRef() {
        if (object) sub_140ab7e60(object);
    }

    void* object;
};
struct MapPhysicsName {
    ~MapPhysicsName();  // 0x140ab94f0

    const char* text;
};

// The description of a body.
struct MapBodyInfo {
    MapBodyInfo();  // 0x140c7df50

    void* m_shape;
    unsigned char m_unknown08[8];
    int m_unknown10;               // GUESS: collision filter
    unsigned short m_material;     // +0x14
    unsigned char m_unknown16;     // GUESS: quality
    MapPhysicsName m_name;         // +0x18
    unsigned char m_unknown20[8];
    unsigned char m_motion_type;   // +0x28
    Eva::EmVector m_position;      // +0x30
    Eva::EmVector m_rotation;      // +0x40, a quaternion
    unsigned char m_unknown50[0x20];
    float m_mass;                  // +0x70
    MapPhysicsRef m_mass_properties;  // +0x78
    unsigned short m_motion_properties;  // +0x80
    unsigned char m_unknown88[8];
    MapPhysicsRef m_unknown90;  // +0x90
    unsigned char m_unknown98[8];
};
static_assert(sizeof(MapBodyInfo) == 0xa0, "MapBodyInfo");

// The memory of the counted objects.
struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
    virtual void BlockFree(void* memory, int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index
inline void* AllocPhysics(int size) {
    return static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4))->m_heap->BlockAlloc(size);
}
inline void FreePhysics(void* memory, int size) {
    static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4))->m_heap->BlockFree(memory, size);
}

struct MapSphereShape {
    static void* operator new(size_t size) noexcept { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    MapSphereShape(const Eva::EmVector& center, float radius);  // 0x140c7de00

    unsigned char m_unknown00[8];
    unsigned short m_size;  // +0x08
    unsigned char m_unknown0a[0x46];
};
static_assert(sizeof(MapSphereShape) == 0x50, "allocation size");
struct MapCapsuleShape {
    static void* operator new(size_t, int size) noexcept { return AllocPhysics(size); }
    static void operator delete(void*, int) {}
    MapCapsuleShape(const Eva::EmVector& a, const Eva::EmVector& b, float radius);  // 0x140c8cca0

    unsigned char m_unknown00[8];
    unsigned short m_size;  // +0x08
};
int sub_140c899e0(int arg1, int arg2, int arg3, int arg4);  // the size of a shape
struct MapShapeConfig {
    MapShapeConfig();  // 0x140c9ff20

    // GUESS: the members, only that they are not all of one type (see the stack order in docs/matching_idioms.md).
    int m_unknown00;
    float m_unknown04;
    int m_unknown08;
    float m_unknown0c;
    void* m_unknown10;
    void* m_unknown18;
};
void* sub_140ca06d0(const Eva::EmVector& half_edges, float radius, const MapShapeConfig& config);
void* sub_140ca0b10(const Eva::EmVector& point, int arg2, float radius, const MapShapeConfig& config);

struct MapMaterialId {
    MapMaterialId() {}

    unsigned short value;
};
// More of the world than MapNode.h has.
struct MapNamedMaterials : MapPhysicsWorld {
    MapMaterialId GetMaterial(const char* name) const;  // 0x140305100, GUESS: name
};
void sub_140307ef0(MapPhysicsWorld* physics, MapBodyId body);  // takes the body out of the simulation
void sub_140c80c50(MapPhysicsWorld* physics, const MapBodyId* body, int num, int arg4, int arg5);  // adds bodies

}  // namespace XG
