#pragma once
#include "XG/Api.h"
#include "Eva/EmTexture.h"

namespace XG {
namespace Eva {

enum EmResult : int;
struct EMB_HEADER;

// Growable pointer array (grow routine sub_180030e70, shared with other containers).
struct EmTexturePtrArray {
    void Reserve(unsigned int capacity);  // sub_180030e70

    EmTexture** m_data;      // 0x00
    unsigned int m_capacity; // 0x08
    unsigned int m_count;    // 0x0c
};

class XGCORE_API EmTextureContainer {
public:
    EmTextureContainer(void* data);
    ~EmTextureContainer();
    virtual void Uninstantiate();

    EmResult Create(const void* data, unsigned int flags, unsigned int option);
    EmResult CreateAdd(const void* data, unsigned int flags, unsigned int option);
    EmResult CreateAddDds(const void* data, unsigned int size, unsigned int flags, unsigned int option);
    void Release();

    const EmTexture* GetTexture(unsigned int index) const;
    unsigned int GetByteSize() const;
    int IsCreated() const;
    unsigned int AddTexture(EmTexture* texture);
    void SetTexture(EmDrawContext* context, unsigned int slot, unsigned int index) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot, unsigned int index) const;

protected:
    EmResult createContainerFromEmb(const EMB_HEADER* header, unsigned int flags, unsigned int option);
    EmResult createAddContainerFromEmb(const EMB_HEADER* header, unsigned int flags, unsigned int option);
    EmResult createContainerFromDds(const void* data, unsigned int size, unsigned int flags, unsigned int option);
    EmResult createAddContainerFromDds(const void* data, unsigned int size, unsigned int flags,
                                       unsigned int option);

public:
    EmTexturePtrArray m_textures;  // 0x08
    const void* m_data;            // 0x18
};

}  // namespace Eva
}  // namespace XG
