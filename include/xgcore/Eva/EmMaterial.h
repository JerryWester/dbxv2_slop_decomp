#pragma once
#include "XG/Api.h"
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

class XGCORE_API EmTechnique {
public:
    void ApplyTechnique(EmDrawContext* context);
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

class XGCORE_API EmShaderDriverFlagSet {
public:
    unsigned long long m_flags[3];
};

class XGCORE_API EmContextParameter {
public:
    unsigned long long m_data[6];
};

struct EmMaterialTechConfigInfo {
    unsigned long long m_data[3];
};

class XGCORE_API EmMaterial {
public:
    void Release();
    void ClearContextParameter();
    void CopyMaterialInfo(const EMM_MATERIAL_INFO* info);
    EmTechnique* GetTechnique();
    void SavePriority(EmDrawContext* context);
    void LoadPriority(EmDrawContext* context);
    void ApplyMaterial(EmDrawContext* context, unsigned int flags);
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
    EmShaderDriverFlagSet m_driver_flag;       // 0x78
    EmContextParameter m_context_param;        // 0x90
    unsigned int m_fvf_flag;                   // 0xc0
    unsigned int m_priority[4];                // 0xc4
};

}  // namespace Eva
}  // namespace XG
