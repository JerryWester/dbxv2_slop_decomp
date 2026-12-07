#pragma once
#include "XG/Api.h"
#include "Eva/EmTexture.h"
#include "Eva/EmArray.h"

namespace XG {
namespace Eva {

enum EmResult : int;
struct EMB_HEADER;

class XGCORE_API EmTextureContainer {
public:
    EmTextureContainer(void* data);
    ~EmTextureContainer();
    virtual void Uninstantiate();
    static EmTextureContainer* Instantiate(const char* name, int line, const char* file, void* owner);

    EmResult Create(const void* data, unsigned int flags, unsigned int option);
    EmResult CreateAdd(const void* data, unsigned int flags, unsigned int option);
    EmResult CreateAddDds(const void* data, unsigned int size, unsigned int flags, unsigned int option);
    void Release();

    const EmTexture* GetTexture(unsigned int index) const;
    unsigned int GetByteSize() const;
    int GetSize() const;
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
    EmPtrArray<EmTexture> m_textures;  // 0x08
    const void* m_data;            // 0x18
};

// The engine's built-in textures; index 0 stands in for a mesh without a texture container.
class XGCORE_API EmCommonTexture {
public:
    static EmTextureContainer* GetInstance();
    static void Finalize();
};

}  // namespace Eva
}  // namespace XG
