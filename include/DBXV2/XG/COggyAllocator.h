#pragma once

namespace XG {

// Allocation callbacks in the form the movie library takes them.
struct OggyAllocatorCallbacks {
    void* context;
    void*(__cdecl* allocate)(void* context, unsigned __int64 size, unsigned __int64* allocated_size);
    void(__cdecl* free)(void* context, void* p);
};

// GUESS: method names. Memory of the movie library, from the game's heap.
class COggyAllocator {
public:
    COggyAllocator();           // 0x1407918e0
    virtual ~COggyAllocator();  // 0x140791960

    void Initialize();                                       // 0x140791b00
    void GetCallbacks(OggyAllocatorCallbacks* callbacks);  // 0x140791a60

private:
    static void* __cdecl Allocate(void* context, unsigned __int64 size,
                                  unsigned __int64* allocated_size);  // 0x140791ac0
    static void __cdecl Free(void* context, void* p);                 // 0x140791af0

    int m_initialized;  // +0x08
    int m_block_count;  // +0x0c, allocated and not yet freed
};
static_assert(sizeof(COggyAllocator) == 0x10, "COggyAllocator size");

}  // namespace XG
