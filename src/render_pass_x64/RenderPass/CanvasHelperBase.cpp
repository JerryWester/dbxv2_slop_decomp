#include "RenderPass/RenderPass.h"
#include "XG/Heap.h"

namespace XG {
namespace RenderPass {

CanvasHelperBase::CanvasHelperBase() = default;

CanvasHelperBase::CanvasHelperBase(const CanvasHelperBase& other) = default;

CanvasHelperBase& CanvasHelperBase::operator=(const CanvasHelperBase& other) = default;

inline CanvasHelperBase::~CanvasHelperBase() = default;

CanvasInfoList* CanvasHelperBase::GetCanvasInfoList() {
    return &m_list;
}

}  // namespace RenderPass
}  // namespace XG
