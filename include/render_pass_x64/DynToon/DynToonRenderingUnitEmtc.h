#pragma once
// XG::DynToon::DynToonRenderingUnitEmtc: uses the textures of an
// EmTextureContainer as toon textures and draws their blend (or the custom
// colour version) into a canvas of its own.
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonRenderingUnitEmtc : public IDynToonRenderingUnit, public TRUColorCustomizer {
public:
    DynToonRenderingUnitEmtc();
    virtual ~DynToonRenderingUnitEmtc() { neutralize(); }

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
        shutdownBlendCanvas();
    }
    virtual void draw();
    virtual void invalidateRendered() { m_rendered = 0; }
    virtual void setUnchangeSamplerStateOption(int option) {}
    virtual void setSamplerHandle(unsigned int a, unsigned int b) {
        m_sampler_handle = a;
        m_src_sampler_handle = b;
    }

    const Eva::EmTextureContainer* GetTextureContainer() const { return m_container; }

    virtual int GetBlockNum() const { return 0; }  // GUESS: see DynToonRenderingUnitDytc

protected:
    // GUESS: enumerator names. Which texture SetTexture binds.
    enum TexSourceType {
        TEX_SOURCE_MAIN,      // the main texture of the container
        TEX_SOURCE_BLEND,     // the blend texture of the container
        TEX_SOURCE_BLENDED,   // the blend canvas
    };

    void setupBlendCanvas() { m_blend_canvas = DynToonRendererInterface::GetInstancePtr()->AllocToonCanvas(); }
    void shutdownBlendCanvas() { DynToonRendererInterface::GetInstancePtr()->FreeToonCanvas(m_blend_canvas); }
    unsigned int getBlendedTex() const { return m_blend_canvas; }
    int getTextureId(int cluster) const {
        if (cluster >= 0 && m_container && cluster < m_container->GetSize()) return cluster;
        return -1;
    }
    int needsColorCustom() const { return GetColorCustomizeEnable() && isColorCustomizeAvailable(); }
    TexSourceType getTexSourceType() const {
        if (needsColorCustom()) return TEX_SOURCE_BLENDED;
        if (m_blend_ratio <= 0.0f) return TEX_SOURCE_MAIN;
        if (m_blend_ratio >= 1.0f) return TEX_SOURCE_BLEND;
        return TEX_SOURCE_BLENDED;
    }
    int needsBlending() const { return getTexSourceType() == TEX_SOURCE_BLENDED; }
    int isBlendDrawable();
    int needsRerenderingBlend();
    int drawTexBlend();

    int m_main_cluster;                         // 0x40
    int m_blend_cluster;                        // 0x44
    float m_blend_ratio;                        // 0x48
    // What the blend canvas was last drawn with.
    int m_rendered_main_id;                     // 0x4c
    int m_rendered_blend_id;                    // 0x50
    float m_rendered_blend_ratio;               // 0x54
    int m_rendered_color_custom;                // 0x58
    TRUColorCustomizeMethod m_rendered_method;  // 0x5c
    unsigned int m_blend_canvas;                // 0x60
    int m_rendered;                             // 0x64
    Eva::EmTextureContainer* m_container;       // 0x68

    friend class DynToonRUController;
};

}  // namespace DynToon
}  // namespace XG
