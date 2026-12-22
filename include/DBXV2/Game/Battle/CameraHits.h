#pragma once
// What the camera sources use of the physics library: a sphere test that finds
// the mobs too near to the camera. Partial views, names are GUESSES. Only for
// the Camera*.cpp files.
#include "Game/Battle/CameraInternal.h"
#include <vector>

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG { namespace Game { namespace Battle {

struct PhotoMap {
    unsigned char unk00[0x70];
    struct PhotoWorld* m_world70;
};
// The physics library, as far as it is used here.
struct PhotoAllocator {
    virtual void v00();
    virtual void* BlockAlloc(int size);                 // slot 1
    virtual void v02();
    virtual void v03();
    virtual void BufferFree(void* buffer, int bytes);   // slot 4
};
struct PhotoThreadMemory {
    unsigned char unk00[0x58];
    PhotoAllocator* m_heap58;
};
extern unsigned long g_1418873e4;         // TLS index
PhotoAllocator* GetContainerAllocator();  // 0x140ab7dc0
struct PhotoShape {
    static void* operator new(size_t size) {
        PhotoThreadMemory* memory = static_cast<PhotoThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap58->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void*, size_t) {}
    PhotoShape(const Eva::EmVector* center, float radius);  // 0x140c7de00
    void RemoveReference();                                  // 0x140ab7e60

    void* m_vtable00;
    unsigned short m_memSize08;
    unsigned short m_references0a;
    unsigned char unk0c[0x50 - 0xc];
};
static inline PhotoShape* CreateShape(const Eva::EmVector* center, float radius) {
    PhotoShape* shape = new PhotoShape(center, radius);
    shape->m_memSize08 = sizeof(PhotoShape);
    return shape;
}
struct PhotoHit {
    unsigned char unk00[0x48];
    unsigned int m_body48;
    unsigned char unk4c[0x60 - 0x4c];
    unsigned __int64 m_part60;
    unsigned char unk68[8];
};
struct PhotoHits {
    PhotoHits() : m_data00(nullptr), m_size08(0), m_capacity0c(0x80000000) {}
    ~PhotoHits() {
        PhotoAllocator* allocator = GetContainerAllocator();
        m_size08 = 0;
        if (m_capacity0c >= 0) allocator->BufferFree(m_data00, (m_capacity0c & 0x3fffffff) * sizeof(PhotoHit));
    }
    PhotoHit* m_data00;
    int m_size08;
    int m_capacity0c;
};
// The objects of the bodies, by body number.
struct PhotoBodyObjects {
    void** Get(unsigned int body) const {
        const unsigned __int64 index = body;
        if (m_size18 > body && ((m_used08[index >> 5] >> (index & 31)) & 1)) return &m_objects20[index];
        return nullptr;
    }
    void* unk00;
    unsigned int* m_used08;
    int unk10[2];
    unsigned int m_size18;
    void** m_objects20;
};
struct PhotoBodyProperties {
    PhotoBodyObjects** Get(const unsigned short* key, PhotoBodyObjects** other);  // 0x140c7d3d0
};
struct PhotoWorld {
    unsigned char unk00[0x98];
    PhotoBodyProperties m_properties98;

    __forceinline void** GetOwner(unsigned int body, unsigned short key) {
        PhotoBodyObjects* none = nullptr;
        PhotoBodyObjects* objects = *m_properties98.Get(&key, &none);
        if (!objects) return nullptr;
        return objects->Get(body);
    }
};
int CollectHits(PhotoWorld* world, const PhotoShape* shape, const Eva::EmMatrix* matrix, const Eva::EmVector* position,
                int mask, PhotoHits* hits);  // 0x14030a400
int CastSphere(PhotoWorld* world, float radius, const Eva::EmVector* from, const Eva::EmVector* to, int mask,
               Eva::EmVector* hit, Eva::EmVector* normal, float* fraction);  // 0x140144db0
extern void* g_1415827e8;
extern std::vector<PhotoMap*> g_141587a58;  // the loaded stages

static inline void SetTranslation(Eva::EmMatrix* matrix, const Eva::EmVector& position) {
    SetIdentity(matrix);
    matrix->m[3][0] = position.x;
    matrix->m[3][1] = position.y;
    matrix->m[3][2] = position.z;
}
}}}
