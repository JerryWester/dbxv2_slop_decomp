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
