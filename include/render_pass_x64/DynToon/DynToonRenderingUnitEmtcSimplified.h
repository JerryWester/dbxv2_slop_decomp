#pragma once
// XG::DynToon::DynToonRenderingUnitEmtcSimplified: binds a texture of an
// EmTextureContainer as the toon texture, picking the main or the blend
// texture by the blend ratio instead of blending them.
#include "DynToon/DynToonRUController.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonRenderingUnitEmtcSimplified : public IDynToonRenderingUnit, public TRUColorCustomizer {
public:
    DynToonRenderingUnitEmtcSimplified();
    virtual ~DynToonRenderingUnitEmtcSimplified() { neutralize(); }

    virtual void vf03() {}
    virtual void SetMainCluster(int cluster) {
        m_main_cluster = cluster;
        SetBlendRatio(0.0f);
    }
    virtual void SetBlendCluster(int cluster) { m_blend_cluster = cluster; }
    virtual void SetBlendRatio(float ratio) { m_blend_ratio = ratio; }
    virtual int GetClusterNum() const {
        if (m_container) return m_container->GetSize();
        return 0;
    }
    virtual int IsExsistCluster(int cluster) const;
    virtual int GetMainCluster() { return m_main_cluster; }
    virtual int GetBlendCluster() { return m_blend_cluster; }
    virtual float GetBlendRatio() const { return m_blend_ratio; }
    virtual void SetTexture(Eva::EmDrawContext* context) const { SetTexture(context, 4); }
    virtual void SetTexture(Eva::EmDrawContext* context, unsigned int slot) const;
    virtual unsigned int GetTexture() { return 0xffffffff; }
    virtual void SetShaderParameter(Eva::EmDrawContext* context, unsigned int slot) const;

    // The overrides of the protected interface are public here.
    virtual void initialize();
    virtual void neutralize() {
        m_prepared = 0;
        m_container = nullptr;
        shutdownColorCustomize();
    }
    virtual void draw() {}
    virtual void invalidateRendered() {}
    virtual void setUnchangeSamplerStateOption(int option) { m_unchange_sampler_state_option = option; }
    virtual void setSamplerHandle(unsigned int a, unsigned int b) {
        m_sampler_handle = a;
        m_src_sampler_handle = b;
    }

    const Eva::EmTextureContainer* GetTextureContainer() const { return m_container; }

    virtual int GetBlockNum() const { return 0; }  // GUESS: see DynToonRenderingUnitDytc

protected:
    // The texture of the container a cluster index stands for, or -1.
    int getTextureId(int cluster) const {
        if (cluster >= 0 && m_container && cluster < m_container->GetSize()) return cluster;
        return -1;
    }

    int m_main_cluster;                     // 0x40
    int m_blend_cluster;                    // 0x44
    float m_blend_ratio;                    // 0x48
    Eva::EmTextureContainer* m_container;   // 0x50

    friend class DynToonRUController;
};

}  // namespace DynToon
}  // namespace XG
