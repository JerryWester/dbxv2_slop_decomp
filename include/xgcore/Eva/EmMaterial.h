#pragma once
#include "XG/Api.h"
#include <string.h>
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

// All member names below are GUESSES from the accessors.
enum EmShaderParamId { };
enum EmMaterialCallbackId { };

struct EMM_MATERIAL_PARAMETER {
    unsigned char unk00[0x28];
};

struct EMM_MATERIAL_INFO {
    unsigned char unk00[0x40];
    unsigned short param_count;            // 0x40
    unsigned char unk42[2];
    EMM_MATERIAL_PARAMETER params[1];      // 0x44
};

enum EmShaderDriverMatrixId { };
enum EmShaderDriverGlobalId { };
enum EmShaderDriverVsId { };
enum EmShaderDriverPsId { };

// Bit sets of the shader constants a technique uses.
class XGCORE_API EmShaderDriverFlagSet {
public:
    void Clear() { memset(this, 0, sizeof(*this)); }

    void SetEnableMatrixId(EmShaderDriverMatrixId id);
    int GetEnableMatrixId(EmShaderDriverMatrixId id) const;
    int IsExistMatrixId() const;
    void SetEnableGlobalId(EmShaderDriverGlobalId id);
    int GetEnableGlobalId(EmShaderDriverGlobalId id) const;
    int IsExistGlobalId() const;
    void SetEnableVsId(EmShaderDriverVsId id);
    int GetEnableVsId(EmShaderDriverVsId id) const;
    int IsExistVsId() const;
    void SetEnablePsId(EmShaderDriverPsId id);
    int GetEnablePsId(EmShaderDriverPsId id) const;
    int IsExistPsId() const;

    unsigned int m_matrix;   // 0x00
    unsigned int m_global;   // 0x04
    unsigned int m_vs[2];    // 0x08
    unsigned int m_ps[2];    // 0x10
};

class XGCORE_API EmVertexShader {
public:
    void* m_unk00;
    GE::VertexShader* m_shader;  // 0x08
    unsigned int m_fvf_flag;     // 0x10  vertex attributes the shader reads
};

class XGCORE_API EmPixelShader {
public:
    void* m_unk00;
    GE::PixelShader* m_shader;  // 0x08
};

class XGCORE_API EmTechnique {
public:
    EmTechnique(void* allocator);
    virtual void Uninstantiate();  // [0]
    virtual ~EmTechnique();        // [1]

    static EmTechnique* Instantiate(const char* file, int line, const char* name, void* allocator);
    EmResult Create(const char* name, int vs, int ps, int user, EmShaderDriverFlagSet& flags);

    const EmVertexShader* GetVertexShader() const;
    const EmPixelShader* GetPixelShader() const;
    void GetShaderDriverFlag(EmShaderDriverFlagSet& flags) const;
    void GetShaderIndex(int& vs, int& ps) const;
    void ApplyTechnique(EmDrawContext* context);
    void ApplyVertexShader(EmDrawContext* context);
    void ApplyPixelShader(EmDrawContext* context);

    char m_name[0x20];                     // 0x08
    int m_unk28;                           // 0x28
    int m_vs_index;                        // 0x2c
    int m_ps_index;                        // 0x30
    EmVertexShader* m_vertex_shader;       // 0x38
    EmPixelShader* m_pixel_shader;         // 0x40
    EmShaderDriverFlagSet m_driver_flag;   // 0x48
};

// A node in EmShaderDriverChain's list.
class IEmShaderDriver {
public:
    virtual void vf00() = 0;
    virtual int GetParameter(EmShaderParamId id, float* values, int count) = 0;
    virtual int SetParameter(EmShaderParamId id, const float* values, int count) = 0;

    void* m_unk08;
    IEmShaderDriver* m_next;  // 0x10
};

class XGCORE_API EmShaderDriverChain {
public:
    void Release();
    void Apply(EmDrawContext* context, unsigned int flags);

    void* m_unk00;
    IEmShaderDriver* m_head;  // 0x08
};



// Per-material render switches. m_revision counts sampler edits.
class XGCORE_API EmContextParameter {
public:
    enum {
        FLAG_BACK_FACE = 0x1,
        FLAG_TWO_SIDED = 0x2,
        FLAG_ALPHA_TEST = 0x4,
        FLAG_ALPHA_BLEND = 0x8,
        FLAG_Z_TEST_MASK = 0x20,
        FLAG_Z_WRITE_MASK = 0x40,
        FLAG_GLARE = 0x80,
        FLAG_NO_EDGE = 0x100,
        FLAG_SHIMMER = 0x200,
        FLAG_BLUR = 0x400,
        FLAG_LOW_REZ = 0x800,
        FLAG_LOW_REZ_SMOKE = 0x1000,
        FLAG_ALPHA_SORT_MASK = 0x2000,
        FLAG_BILLBOARD = 0x4000,
        FLAG_HIDDEN = 0x10000,
    };

    EmContextParameter();
    EmContextParameter(const EmContextParameter& other);
    EmContextParameter& operator=(const EmContextParameter& other);

    unsigned int IsBackFace() const;
    void SetBackFaceEnable(int enable);
    unsigned int IsTwoSidedRender() const;
    void SetTwoSidedRenderEnable(int enable);
    unsigned int IsAlphaTest() const;
    void SetAlphaTestEnable(int enable);
    unsigned char GetAlphaTestValue() const;
    void SetAlphaTestValue(unsigned char value);
    unsigned int IsAlphaBlend() const;
    void SetAlphaBlendEnable(int enable);
    unsigned char GetAlphaBlendType() const;
    void SetAlphaBlendType(unsigned char type);
    unsigned int IsZMask() const;
    unsigned int IsZTestMask() const;
    void SetZTestMaskEnable(int enable);
    unsigned int IsZWriteMask() const;
    void SetZWriteMaskEnable(int enable);
    unsigned int IsGlare() const;
    void SetGlareEnable(int enable);
    unsigned int IsNoEdge() const;
    void SetNoEdgeEnable(int enable);
    unsigned int IsShimmer() const;
    void SetShimmerEnable(int enable);
    unsigned int IsBlur() const;
    void SetBlurEnable(int enable);
    unsigned int IsAnyLowRez() const;
    unsigned int IsLowRez() const;
    void SetLowRezEnable(int enable);
    unsigned int IsLowRezSmoke() const;
    void SetLowRezSmokeEnable(int enable);
    unsigned int IsAlphaSortMask() const;
    void SetAlphaSortMaskEnable(int enable);
    unsigned int IsBillboard() const;
    void SetBillboardEnable(int enable);
    unsigned char GetBillboardType() const;
    void SetBillboardType(unsigned char type);
    int IsHidden() const;
    void SetHidden(int hidden);
    unsigned int IsSubSceneChagne() const;

    unsigned int IsTextureFilterEnalble() const;
    unsigned int IsTextureFilter(unsigned int sampler) const;
    void SetTextureFilterEnable(unsigned int sampler, int enable);
    unsigned int GetTextureFilter(unsigned int sampler) const;
    void SetTextureFilter(unsigned int sampler, unsigned int filter);
    unsigned int GetAnisotropy(unsigned int sampler) const;
    unsigned int IsMipMapLod(unsigned int sampler) const;
    void SetMipMapLodEnable(unsigned int sampler, int enable);
    float GetMipMapLod(unsigned int sampler) const;
    void SetMipMapLod(unsigned int sampler, float lod);
    unsigned int IsAnimationChannel(unsigned int channel) const;
    void SetAnimationChannelEnable(unsigned int channel, int enable);
    int IsCustomFlag(unsigned int bit) const;
    void SetCustomFlag(unsigned int flags);
    void SetCustomFlagEnable(unsigned int bit, int enable);
    unsigned int GetSamplerEditRevision() const;

    unsigned int m_flags;                   // 0x00
    unsigned char m_alpha_test_value;       // 0x04
    unsigned char m_alpha_blend_type;       // 0x05
    unsigned char m_billboard_type;         // 0x06
    unsigned char m_unk07;
    unsigned short m_texture_filter_mask;   // 0x08
    unsigned char m_texture_filter[6];      // 0x0a  log2 of the anisotropy
    unsigned int m_mip_map_lod_mask;        // 0x10
    float m_mip_map_lod[4];                 // 0x14
    unsigned int m_animation_channel;       // 0x24
    unsigned int m_custom_flag;             // 0x28
    unsigned int m_revision;                // 0x2c
};

struct EmMaterialTechConfigInfo {
    unsigned int has_key;       // 0x00
    unsigned int key_id;        // 0x04
    unsigned char hash[0x10];   // 0x08
};

class EmMaterial;
class EmMeshGroup;
struct EmObjectCompiledPair;

// Called by EmMaterial at the points named by EmMaterialCallbackId. Not
// exported: every module that derives from it carries its own copy.
class IEmMaterialCallbackFunctor {
public:
    virtual ~IEmMaterialCallbackFunctor() {}
    virtual int vf01() const { return 0; }  // GUESS; folds with other `return 0` functions
    virtual void Call(EmDrawContext* context, EmMaterial* material) = 0;  // GUESS name
};

class XGCORE_API EmMaterial {
public:
    void Release();
    EmContextParameter* GetContextParameter();
    int RegisterCallback(EmMaterialCallbackId id, IEmMaterialCallbackFunctor* functor);
    int UnregisterCallback(EmMaterialCallbackId id, IEmMaterialCallbackFunctor* functor);
    void ClearContextParameter();
    void CopyMaterialInfo(const EMM_MATERIAL_INFO* info);
    EmTechnique* GetTechnique();
    void SavePriority(EmDrawContext* context);
    void LoadPriority(EmDrawContext* context);
    void ApplyMaterial(EmDrawContext* context, unsigned int flags);
    unsigned int BeginContext(EmDrawContext* context, const EmVector* sphere, const EmMeshGroup* mesh_group,
                              int mesh, const EmObjectCompiledPair* pair);
    void EndContext(EmDrawContext* context);
    void ReflectMaterialOnSamplerDesc(GE::SamplerCreationDesc* desc, int sampler) const;
    void CopyMaterial(const EmMaterial* other);
    int SetParameter(EmShaderParamId id, const float* values, int count);
    int GetParameter(EmShaderParamId id, float* values, int count) const;

    const char* GetMaterialName() const;
    void SetMaterialName(const char* name);
    const char* GetTechName() const;
    void GetDriverFlag(EmShaderDriverFlagSet& flags) const;
    const EmMaterialTechConfigInfo& GetTechConfigInfo() const;
    int GetTechIndex() const;
    void SetFvfFlag(unsigned int flag);
    unsigned int GetFvfFlag() const;

protected:
    void copyMaterialParam(EmShaderDriverChain* chain, EmContextParameter* param, const EMM_MATERIAL_PARAMETER* src);

public:
    void* m_unk00;
    EmShaderDriverChain m_driver_chain;        // 0x08
    char m_name[0x20];                         // 0x18
    char m_tech_name[0x20];                    // 0x38
    EmMaterialTechConfigInfo m_tech_config;    // 0x58
    unsigned int m_tech_index;                 // 0x70
    unsigned int m_unk74;
    EmShaderDriverFlagSet m_driver_flag;       // 0x78
    EmContextParameter m_context_param;        // 0x90
    unsigned int m_fvf_flag;                   // 0xc0
    unsigned int m_priority[4];                // 0xc4
};

}  // namespace Eva
}  // namespace XG
