#include "RenderPass/RenderPass.h"
#include "XG/Heap.h"

namespace XG {
namespace RenderPass {

CanvasHelperBase& CanvasHelperBase::operator=(const CanvasHelperBase& other) = default;

CanvasInfoList* CanvasHelperBase::GetCanvasInfoList() {
    return &m_list;
}

}  // namespace RenderPass
}  // namespace XG
