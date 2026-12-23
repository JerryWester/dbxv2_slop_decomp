#pragma once
#include "XG/Api.h"
#include <string.h>
#include <functional>
#include <map>
#include "Eva/EmDrawContext.h"
#include "Eva/EmShader.h"

namespace XG {
namespace Eva {

// All member names below are GUESSES from the accessors.
enum EmShaderParamId : int { };
enum EmMaterialCallbackId { };

// One "name = value" setting of a material in an EMM file.
struct EMM_MATERIAL_PARAMETER {
    enum { TYPE_FLOAT = 0, TYPE_INT = 1 };
    enum { KIND_SHADER = 0, KIND_CONTEXT = 1 };

    char name[0x20];       // 0x00  shader parameter or EmContextParameter record name
    unsigned short type;   // 0x20
    unsigned short kind;   // 0x22
    union {
        float f;
        int i;
    } value;               // 0x24
};

struct EMM_MATERIAL_INFO {
    char name[0x20];                       // 0x00
    char tech_name[0x20];                  // 0x20
    unsigned short param_count;            // 0x40
    short tech_config;                     // 0x42  index in EMM_TECHNIQUE_CONFIG_HEAD, -1 if none
    EMM_MATERIAL_PARAMETER params[1];      // 0x44
};

// Technique keys of an EMM file (see EmTechniqueNameMap::QueryTechniqueName).
struct EMM_TECHNIQUE_CONFIG {
    unsigned int key_id;      // 0x00
    unsigned int unk04;
    unsigned int key_size;    // 0x08
    unsigned int key_offset;  // 0x0c  from this struct
};

struct EMM_TECHNIQUE_CONFIG_HEAD {
    unsigned short count;      // 0x00
    unsigned char unk02[0x3e];
    unsigned int offsets[1];   // 0x40  from this struct, 0 if none
};

enum EmShaderDriverMatrixId { };
enum EmShaderDriverGlobalId { };
enum EmShaderDriverVsId { };
enum EmShaderDriverPsId { };

// Bit sets of the shader constants a technique uses.
class XGCORE_API EmShaderDriverFlagSet {
public:
#ifdef XGCORE_EXPORTS
    EmShaderDriverFlagSet() { Clear(); }
#elif !defined(RENDERPASS_EXPORTS)
    EmShaderDriverFlagSet();  // DBXV2 imports it
#endif
    void Clear() {
        m_matrix = 0;
        m_global = 0;
        m_vs[0] = 0;
        m_vs[1] = 0;
        m_ps[0] = 0;
        m_ps[1] = 0;
    }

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

class XGCORE_API EmTechnique {
public:
    EmTechnique(void* allocator);
    virtual void Uninstantiate();  // [0]
    virtual ~EmTechnique();        // [1]

    static EmTechnique* Instantiate(const char* file, int line, const char* name, void* allocator);
    EmResult Create(const char* name, int user, int vs, int ps, EmShaderDriverFlagSet& flags);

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

// Root of the shader drivers. Drivers live in the driver memory pools, so
// deleting one only runs its destructor.
class IEmShaderDriverBase {
public:
    virtual ~IEmShaderDriverBase() {}
    static void operator delete(void*) {}
};

// A matrix or global driver: sets constants shared by every material. Its
// storage comes from EmGlobalDriverMemoryPool.
class __declspec(novtable) IEmShaderDriver : public IEmShaderDriverBase {
public:
#ifdef XGCORE_EXPORTS
    IEmShaderDriver() {}
    ~IEmShaderDriver();
#endif
    virtual void Apply(EmDrawContext* context) = 0;  // [1]

    unsigned int m_handle;    // 0x08
    IEmShaderDriver* m_next;  // 0x10
};

// A per-material parameter driver. Its storage comes from EmShaderDriverMemoryPool.
class __declspec(novtable) IEmShaderDriverParam : public IEmShaderDriverBase {
public:
#ifdef XGCORE_EXPORTS
    explicit IEmShaderDriverParam(unsigned int handle) : m_handle(handle) {}
    ~IEmShaderDriverParam();
#endif
    virtual int GetParameter(EmShaderParamId id, float* values, int count) = 0;        // [1]
    virtual int SetParameter(EmShaderParamId id, const float* values, int count) = 0;  // [2]
    virtual int Save(void* data, int size) = 0;                                        // [3]
    virtual void Apply(EmDrawContext* context) = 0;                                    // [4]

    unsigned int m_handle;         // 0x08
    IEmShaderDriverParam* m_next;  // 0x10
};

// Name and constant count of a driver (emGetShaderDriverVsInfo/PsInfo).
struct EmShaderDriverInfo {
    char name[0x20];     // 0x00
    unsigned int count;  // 0x20  registers
};

struct EmShaderParamInfo {
    char name[0x20];     // 0x00
    int min;             // 0x20
    int max;             // 0x24
    int def;             // 0x28  default, times scale
    float scale;         // 0x2c
    unsigned int unk30;  // 0x30
};

XGCORE_API EmShaderParamId emGetShaderParameterID(const char* name);
XGCORE_API EmShaderDriverMatrixId emGetShaderDriverMatrixID(const char* name);
XGCORE_API EmShaderDriverGlobalId emGetShaderDriverGlobalID(const char* name);
XGCORE_API EmShaderDriverVsId emGetShaderDriverVsID(const char* name);
XGCORE_API EmShaderDriverPsId emGetShaderDriverPsID(const char* name);
XGCORE_API void emGetShaderParameterNum(unsigned int& vs_num, unsigned int& ps_num, const EmShaderDriverFlagSet& flags);
XGCORE_API const EmShaderDriverInfo* emGetShaderDriverVsInfo(EmShaderDriverVsId id);
XGCORE_API const EmShaderDriverInfo* emGetShaderDriverPsInfo(EmShaderDriverPsId id);
XGCORE_API const EmShaderParamInfo* emGetShaderPrameterInfo(EmShaderParamId id);

// The drivers a material's technique needs, built from its EmShaderDriverFlagSet.
class XGCORE_API EmShaderDriverChain {
public:
    EmShaderDriverChain();
    ~EmShaderDriverChain() { Release(); }

    void Create(const EmShaderDriverFlagSet& flags);
    int Save(void* data, int size);
    void Release() throw();  // only runs destructors; retail tail-calls it from ~EmMaterial
    void Apply(EmDrawContext* context, unsigned int flags);
    int GetParameter(EmShaderParamId id, float* values, int count) const;
    int SetParameter(EmShaderParamId id, const float* values, int count);

protected:
    EmResult createDriverListMatrix(EmShaderDriverMatrixId id, IEmShaderDriver** head, IEmShaderDriver** tail);
    EmResult createDriverListGlobal(EmShaderDriverGlobalId id, IEmShaderDriver** head, IEmShaderDriver** tail);
    EmResult createDriverListVsParam(EmShaderDriverVsId id, IEmShaderDriverParam** head, IEmShaderDriverParam** tail);
    EmResult createDriverListPsParam(EmShaderDriverPsId id, IEmShaderDriverParam** head, IEmShaderDriverParam** tail);
    IEmShaderDriver* createDriverMatrix(EmShaderDriverMatrixId id);
    IEmShaderDriver* createDriverGlobal(EmShaderDriverGlobalId id);
    IEmShaderDriverParam* createDriverVsParam(EmShaderDriverVsId id);
    IEmShaderDriverParam* createDriverPsParam(EmShaderDriverPsId id);
    void releaseDriverGlobal(IEmShaderDriver* driver);

public:
    IEmShaderDriver* m_drivers;      // 0x00  matrix and global drivers
    IEmShaderDriverParam* m_params;  // 0x08  vertex and pixel shader parameters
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
    // Number of records Save writes.
    unsigned int GetEnableNum();
    // Writes one record per enabled setting to a file HANDLE; swap selects
    // big-endian output. Returns the record count.
    int Save(void* file, int swap);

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
#ifdef XGCORE_EXPORTS
    EmMaterialTechConfigInfo() : has_key(0), key_id(0), hash() {}
#endif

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
    // EmMaterial passes the EmMaterialCallbackId to both slots; so do the render
    // tasks that call a functor themselves. No override found so far reads it.
    virtual int vf01(EmMaterialCallbackId id) const { return 0; }  // GUESS; the priority RegisterCallback sorts by
    virtual void Call(EmDrawContext* context, EmMaterial* material, EmMaterialCallbackId id) = 0;  // GUESS name
};

class XGCORE_API EmMaterial {
public:
    EmMaterial(void* allocator);
    virtual void Uninstantiate();  // [0]
    virtual ~EmMaterial();         // [1]

    static EmMaterial* Instantiate(const char* file, int line, const char* name, void* allocator);

    EmResult Create(const char* name, const char* tech_name, int user);
    EmResult Create(const char* name, unsigned int key_id, const void* key, unsigned int key_size, int user);
    EmResult Create(const EMM_MATERIAL_INFO* info, int user);
    EmResult Create(const EMM_MATERIAL_INFO* info, const EMM_TECHNIQUE_CONFIG_HEAD* tech_config, int user);
    void Release();
    EmContextParameter* GetContextParameter();
#ifndef XGCORE_EXPORTS
    const EmContextParameter* GetContextParameter() const;  // DBXV2 imports it
#endif
    int RegisterCallback(EmMaterialCallbackId id, IEmMaterialCallbackFunctor* functor);
    int UnregisterCallback(EmMaterialCallbackId id, IEmMaterialCallbackFunctor* functor);
    void ClearContextParameter();
    void CopyMaterialInfo(const EMM_MATERIAL_INFO* info);
    EmTechnique* GetTechnique();
    int IsValidVertexFormat(unsigned int* missing, unsigned int* unused) const;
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
    // Returns 4 for an ordinary draw, 6 to skip a sub-scene material, 0 for a
    // sorted blend and for passes other than 0 and 2; BeginContext adds 1 for
    // two-sided rendering and 2 when the material is not drawn.
    unsigned int setPriority(EmDrawContext* context, const EmVector* sphere, const EmMeshGroup* mesh_group, int mesh,
                             const EmObjectCompiledPair* pair);
    void copyMaterialParam(EmShaderDriverChain* chain, EmContextParameter* param, const EMM_MATERIAL_PARAMETER* src);
    void callMaterialCallback(EmDrawContext* context, EmMaterialCallbackId id);

public:
    // Highest priority (IEmMaterialCallbackFunctor slot 1) first.
    typedef std::multimap<unsigned int, IEmMaterialCallbackFunctor*, std::greater<unsigned int> > CallbackMap;

    EmShaderDriverChain m_driver_chain;        // 0x08
    char m_name[0x20];                         // 0x18
    char m_tech_name[0x20];                    // 0x38
    EmMaterialTechConfigInfo m_tech_config;    // 0x58
    unsigned int m_tech_index;                 // 0x70
    int m_unk74;                               // 0x74  Create's user argument
    EmShaderDriverFlagSet m_driver_flag;       // 0x78
    EmContextParameter m_context_param;        // 0x90
    unsigned int m_fvf_flag;                   // 0xc0
    // The priority of the draw context, kept by SavePriority. No array: the copy
    // constructor (see EmMaterialImpl.h) copies them one by one.
    unsigned int m_priority0;                  // 0xc4
    unsigned int m_priority1;                  // 0xc8
    unsigned int m_priority2;                  // 0xcc
    unsigned int m_priority3;                  // 0xd0
    // Device state BeginContext replaced and EndContext puts back.
    int m_keep_blend;                          // 0xd4  setPriority asked to leave the blend state alone
    unsigned int m_saved_cull_mode;            // 0xd8
    int m_saved_alpha_test_enable;             // 0xdc
    unsigned int m_saved_alpha_test_func;      // 0xe0
    int m_saved_alpha_test_ref;                // 0xe4
    int m_saved_zbuffer_enable;                // 0xe8
    int m_saved_zwrite_enable;                 // 0xec
    int m_saved_mrt_depth_enable;              // 0xf0
    unsigned int m_saved_color_mask;           // 0xf4  GUESS: never saved
    unsigned int m_saved_color_mask_mrt1;      // 0xf8
    CallbackMap m_callbacks[4];                // 0x100  by EmMaterialCallbackId
};

}  // namespace Eva
}  // namespace XG
