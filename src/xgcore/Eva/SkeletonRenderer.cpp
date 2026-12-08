#include "Eva/SkeletonRenderer.h"

namespace XG {
namespace Eva {

IModelRenderFunctor* SkeletonRenderer::PostRenderProxy::s_renderer;

void SkeletonRenderer::PostRenderProxy::SetPostRenderer(IModelRenderFunctor* renderer) {
    s_renderer = renderer;
}

void SkeletonRenderer::PostRenderProxy::ResetPostRenderer() {
    s_renderer = nullptr;
}

IModelRenderFunctor* SkeletonRenderer::PostRenderProxy::GetPostRenderer() {
    return s_renderer;
}

}  // namespace Eva
}  // namespace XG
