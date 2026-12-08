#define _CRT_SECURE_NO_WARNINGS
#include "RenderPass/RenderPass.h"
#include <string.h>

namespace XG {
namespace RenderPass {

CanvasInfo::CanvasInfo() {
    m_name[0] = '\0';
    m_handle = 0xffffffff;
}

unsigned int CanvasInfo::GetHandle() {
    return m_handle;
}

void CanvasInfo::SetName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
}

}  // namespace RenderPass
}  // namespace XG
