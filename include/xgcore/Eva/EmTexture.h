#pragma once
#include "XG/Api.h"
#include "GE/Resource.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

enum EmTextureFormat { };

class XGCORE_API EmTexture {
public:
    ~EmTexture();
    void Uninstantiate();
    void AddReference();

    void* GetRawTexture();
    EmTextureFormat GetFormat() const;
    void GetPixelSize(unsigned int* width, unsigned int* height) const;
    unsigned int GetByteSize() const;

    void SetTexture(EmDrawContext* context, unsigned int slot) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot) const;
    void SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void ClearRWTextureUint(EmDrawContext* context, const unsigned int values[4]) const;
    void ClearRWTextureFloat(EmDrawContext* context, const float values[4]) const;

    GE::Texture2D* m_texture;  // 0x00
    int m_ref_count;           // 0x08
};

}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Eva {

// Pool of EmTexture entries (0x70 bytes; only what EmDraw touches is spelled out).
class XGCORE_API EmTextureMemoryPool {
public:
    EmTextureMemoryPool(unsigned int shift);
    virtual ~EmTextureMemoryPool();
    static EmTextureMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();
    unsigned int GetByteSize();

    unsigned char m_unk08[0x20];
    unsigned int m_capacity;  // 0x28
    unsigned int m_count;     // 0x2c
    unsigned char m_unk30[0x40];

private:
    friend class EmDraw;
    static EmTextureMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
