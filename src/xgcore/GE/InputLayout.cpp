#include "GE/BasicShader.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

ErrorCode CreatePlatformInputLayout(const InputElement* elements, unsigned int count, void** platform);

static_assert(sizeof(InputLayout) == 0x30, "InputLayout size");

ErrorCode InputLayout::Create(const InputLayoutCreationDesc& desc) {
    m_platform = nullptr;
    CreatePlatformInputLayout(desc.elements, static_cast<unsigned int>(desc.element_count), &m_platform);
    return kErrorCode_Success;
}

void InputLayout::ReleaseResource() {
    if (m_platform) {
        XG::g_heap.Free(m_platform);
        m_platform = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
