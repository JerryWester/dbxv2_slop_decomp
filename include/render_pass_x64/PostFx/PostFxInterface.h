#pragma once
// XG::PostFx::PostFxInterface: the post effect pass (built on YEBIS). Only
// what the decompiled callers use is declared so far.
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "Eva/EmShaderContext.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace PostFx {

class RENDERPASS_API PostFxInterface : public Singleton<PostFxInterface> {
public:
    PostFxInterface();
    virtual ~PostFxInterface();

    int IsInitialized() const { return m_initialized; }
    int UsesOptimizedDepthFactor() const;
    void SetDepthMapDepthFactorShaderConstant(Eva::EmDrawContext* context, Eva::EmPshConst reg);

private:
    PostFxInterface(const PostFxInterface&);
    PostFxInterface& operator=(const PostFxInterface&);

    unsigned char m_unk008[0x30];
    int m_initialized;  // 0x38
};

}  // namespace PostFx
}  // namespace XG
