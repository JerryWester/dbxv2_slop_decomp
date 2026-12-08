#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmDrawContext;
struct EmMatrix;
class Model;
class Skeleton;

class IModelRenderFunctor {
public:
    virtual ~IModelRenderFunctor() = default;
    virtual void operator()(EmDrawContext& context, const EmMatrix& matrix,
                            const Skeleton* skeleton, const Model* model) = 0;
};

class SkeletonRenderer {
public:
    class XGCORE_API PostRenderProxy {
    public:
        static void SetPostRenderer(IModelRenderFunctor* renderer);
        static void ResetPostRenderer();
        static IModelRenderFunctor* GetPostRenderer();

    private:
        friend class Skeleton;
        static IModelRenderFunctor* s_renderer;
    };
};

}  // namespace Eva
}  // namespace XG
