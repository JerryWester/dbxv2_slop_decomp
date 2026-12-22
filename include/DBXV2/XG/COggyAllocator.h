#pragma once

namespace XG {

// Allocation callbacks in the form the movie library takes them.
struct OggyAllocatorCallbacks {
    void* context;
    void* allocate;
    void* free;
};

// GUESS: method names.
class COggyAllocator {
public:
    COggyAllocator();  // 0x1407918e0
    virtual ~COggyAllocator();

    void Initialize();                                       // 0x140791b00
    void GetCallbacks(OggyAllocatorCallbacks* callbacks);  // 0x140791a60

private:
    void* m_unknown08;
};
static_assert(sizeof(COggyAllocator) == 0x10, "COggyAllocator size");

}  // namespace XG
