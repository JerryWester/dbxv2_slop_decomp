#pragma once
// XG::DynToon::DynToonRUController and the toon rendering units (TRU) it
// drives. A rendering unit draws the toon clusters of a container into a
// texture; TRUColorCustomizer lets the game replace the colours of blocks.
#include <bitset>
#include <unordered_map>
#include <vector>
#include "XG/Api.h"
#include "DynToon/DynToonContainer.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
}  // namespace Eva
namespace DynToon {

class DynToonCustomColor;
class DynToonRenderingUnitDytc;
class DynToonRenderingUnitEmtc;
class DynToonRenderingUnitEmtcSimplified;

// GUESS: enumerator names. GetTRUType answers TRU_TYPE_NONE without a unit.
enum TRUType {
    TRU_TYPE_DYTC,
    TRU_TYPE_EMTC,
    TRU_TYPE_EMTC_SIMPLIFIED,
    TRU_TYPE_3,
    TRU_TYPE_NONE,
};

// GUESS: enumerator names. Each method has a default colour
// (ResetColorCustomizeColorsToMethodDefault); -1 means none is set.
enum TRUColorCustomizeMethod {
    TRU_COLOR_CUSTOMIZE_METHOD_NONE = -1,
};

class RENDERPASS_API IDynToonRenderingUnit {
public:
    IDynToonRenderingUnit(TRUType type);
    virtual ~IDynToonRenderingUnit();

    virtual int IsPrepared() const { return m_prepared; }
    virtual TRUType GetTRUType() const { return m_type; }
    virtual void vf03() = 0;  // GUESS: unknown, empty in every subclass
    virtual void SetMainCluster(int cluster) = 0;
    virtual void SetBlendCluster(int cluster) = 0;
    virtual void SetBlendRatio(float ratio) = 0;
    virtual int GetClusterNum() const = 0;
    virtual int IsExsistCluster(int cluster) const = 0;
    virtual int GetMainCluster() = 0;
    virtual int GetBlendCluster() = 0;
    virtual float GetBlendRatio() const = 0;
    // MSVC puts overloads into the vtable in reverse order: (context, slot)
    // is slot 12, (context) slot 13.
    virtual void SetTexture(Eva::EmDrawContext* context) const = 0;
    virtual void SetTexture(Eva::EmDrawContext* context, unsigned int slot) const = 0;
    virtual unsigned int GetTexture() = 0;
    virtual void SetShaderParameter(Eva::EmDrawContext* context, unsigned int slot) const = 0;

protected:
    virtual void initialize() = 0;
    virtual void neutralize() = 0;
    virtual void draw() = 0;
    virtual void invalidateRendered() = 0;
    virtual void setUnchangeSamplerStateOption(int option) = 0;
    virtual void setSamplerHandle(unsigned int a, unsigned int b) = 0;  // GUESS: param names

    int m_prepared;                     // 0x08
    const TRUType m_type;               // 0x0c const: the units have no copy assignment
    int m_unchange_sampler_state_option;  // 0x10
    unsigned int m_sampler_handle;      // 0x14 sampler of the rendered texture (setSamplerHandle a)
    unsigned int m_src_sampler_handle;  // 0x18 sampler of the source textures (setSamplerHandle b)

    friend class DynToonRUController;
    friend class DynToonRendererInterface;
};

class RENDERPASS_API TRUColorCustomizer {
public:
    struct BlockCustomColors {
        int enable;                 // 0x00
        unsigned int colors[4];     // 0x04 one per toon line
    };
    typedef std::vector<BlockCustomColors> BlockCustomColorsList;
    typedef std::unordered_map<unsigned int, BlockCustomColors> BlockCustomColorsMap;

    TRUColorCustomizer();
    virtual ~TRUColorCustomizer();

    // Overloads are declared in reverse vtable order (see IDynToonRenderingUnit).
    virtual void SetColorCustomizeEnable(int enable);
    virtual int SetColorCustomizeBatchColors(const BlockCustomColorsList& colors);
    virtual int SetColorCustomizeBatchColors(const BlockCustomColorsMap& colors);
    virtual int SetColorCustomizeColors(unsigned int block, const BlockCustomColors& colors);
    virtual void SetColorCustomizeMethod(TRUColorCustomizeMethod method);
    virtual int ResetColorCustomizeColorsToMethodDefault(unsigned int block);
    virtual int ResetAllColorCustomizeColorsToMethodDefault();
    virtual int GetColorCustomizeEnable() const { return m_enable; }
    virtual int GetColorCustomizeBatchColors(BlockCustomColorsList& colors) const;
    virtual int GetColorCustomizeBatchColors(BlockCustomColorsMap& colors) const;
    virtual int GetColorCustomizeColors(BlockCustomColors& colors, unsigned int block) const;
    virtual TRUColorCustomizeMethod GetColorCustomizeMethod() const;
    virtual unsigned int GetCustomizeBlockNum() const { return DynToonCluster::NUM_OF_TOON_BLOCKS; }

protected:
    const std::bitset<8>& getBlockCustomColorEnableList() const;
    const DynToonCluster& getCustomColorDynToonCluster() const;
    int isCustomColorUpToDate() const;
    void markCustomColorUpToDate();
    void setupColorCustomize();
    void shutdownColorCustomize();
    // GUESS: name. m_custom_color != nullptr; defined out of line (folded with
    // DynToonLightSourceEmLight::IsApplicable).
    int isColorCustomizeAvailable() const;

    int m_enable;                           // 0x08
    DynToonCustomColor* m_custom_color;     // 0x10
    TRUColorCustomizeMethod m_method;       // 0x18
};

// Inline in render_pass's own build (its callers inline them and the class
// export emits them next to the other header-inline exports), but DBXV2
// calls the members below through their __imp_ entries, so clients see plain
// imported declarations. GetTRUType, GetClusterNum, GetTexture,
// GetColorCustomizer and the constructor have no DBXV2 import and stay inline.
class RENDERPASS_API DynToonRUController {
public:
    DynToonRUController() : m_tru(nullptr), m_color_customizer(nullptr) {}
    virtual ~DynToonRUController();

    void attachTRUDytc(DynToonRenderingUnitDytc* tru, DynToonContainer* container);
    void attachTRUEmtc(DynToonRenderingUnitEmtc* tru, Eva::EmTextureContainer* container);
    void attachTRUEmtcSimplified(DynToonRenderingUnitEmtcSimplified* tru, Eva::EmTextureContainer* container);
    int IsTRUAttached() const;
    void DetachTRU();

    int IsPrepared() const;
    TRUType GetTRUType() const {
        if (IsTRUAttached()) return m_tru->GetTRUType();
        return TRU_TYPE_NONE;
    }
    void SetMainCluster(int cluster);
    void SetBlendCluster(int cluster);
    void SetBlendRatio(float ratio);
    int GetClusterNum() const {
        if (IsTRUAttached()) return m_tru->GetClusterNum();
        return 0;
    }
    int IsExsistCluster(int cluster);
    int GetMainCluster();
    int GetBlendCluster();
    float GetBlendRatio() const;
    void SetTexture(Eva::EmDrawContext* context, unsigned int slot) const;
    void SetTexture(Eva::EmDrawContext* context) const;
    unsigned int GetTexture() {
        if (IsTRUAttached()) return m_tru->GetTexture();
        return 0xffffffff;
    }
    void SetShaderParameter(Eva::EmDrawContext* context, unsigned int slot) const;
    TRUColorCustomizer* GetColorCustomizer() const { return m_color_customizer; }

    void setUnchangeSamplerStateOption(int option);

private:
    IDynToonRenderingUnit* m_tru;               // 0x08
    TRUColorCustomizer* m_color_customizer;     // 0x10 the same unit, as its colour customizer
};

#ifdef RENDERPASS_EXPORTS
inline DynToonRUController::~DynToonRUController() { DetachTRU(); }

inline int DynToonRUController::IsPrepared() const { return IsTRUAttached() && m_tru->IsPrepared(); }

inline void DynToonRUController::SetMainCluster(int cluster) {
    if (IsTRUAttached()) m_tru->SetMainCluster(cluster);
}

inline void DynToonRUController::SetBlendCluster(int cluster) {
    if (IsTRUAttached()) m_tru->SetBlendCluster(cluster);
}

inline void DynToonRUController::SetBlendRatio(float ratio) {
    if (IsTRUAttached()) m_tru->SetBlendRatio(ratio);
}

inline int DynToonRUController::IsExsistCluster(int cluster) {
    if (IsTRUAttached()) return m_tru->IsExsistCluster(cluster);
    return 0;
}

inline int DynToonRUController::GetMainCluster() {
    if (IsTRUAttached()) return m_tru->GetMainCluster();
    return -1;
}

inline int DynToonRUController::GetBlendCluster() {
    if (IsTRUAttached()) return m_tru->GetBlendCluster();
    return -1;
}

inline float DynToonRUController::GetBlendRatio() const {
    if (IsTRUAttached()) return m_tru->GetBlendRatio();
    return 0.0f;
}

inline void DynToonRUController::SetTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    if (IsTRUAttached()) m_tru->SetTexture(context, slot);
}

inline void DynToonRUController::SetTexture(Eva::EmDrawContext* context) const {
    if (IsTRUAttached()) m_tru->SetTexture(context);
}

inline void DynToonRUController::SetShaderParameter(Eva::EmDrawContext* context, unsigned int slot) const {
    if (IsTRUAttached()) m_tru->SetShaderParameter(context, slot);
}
#endif

// Draws a texture source of a rendering unit (the shader texture slot it
// binds). The concrete setters live with the rendering units.
class IDynToonSrcTexSetter {
public:
    virtual ~IDynToonSrcTexSetter() {}
    virtual void SetTexture(Eva::EmDrawContext* context, unsigned int slot) const = 0;
};

// GUESS: names. Render a toon cluster (or a blend of two sources) into the
// canvas `canvas`; shared by the Dytc and Emtc rendering units.
void DrawToonCluster(unsigned int canvas, const DynToonCluster* cluster);
void DrawToonClusterCustomColor(unsigned int canvas, const DynToonCluster* cluster, const std::bitset<8>& enables,
                                int technique, const IDynToonSrcTexSetter& src);
void DrawToonClusterCustomColor(unsigned int canvas, const DynToonCluster* cluster, const std::bitset<8>& enables,
                                int technique, const IDynToonSrcTexSetter& src0, const IDynToonSrcTexSetter& src1,
                                float ratio);
void DrawToonTextureBlend(unsigned int canvas, const IDynToonSrcTexSetter& src0, const IDynToonSrcTexSetter& src1,
                          float ratio);

}  // namespace DynToon
}  // namespace XG
