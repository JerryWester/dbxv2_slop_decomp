#include "Eva/EmMaterial.h"
#include <string.h>

namespace XG {
namespace Eva {

void EmMaterial::Release() {
    memset(&m_tech_config, 0, sizeof(m_tech_config));
    m_driver_chain.Release();
}

void EmMaterial::ClearContextParameter() { memset(&m_context_param, 0, sizeof(m_context_param)); }

void EmMaterial::CopyMaterialInfo(const EMM_MATERIAL_INFO* info) {
    if (info->param_count == 0) return;
    for (int i = 0; i < info->param_count; ++i)
        copyMaterialParam(&m_driver_chain, &m_context_param, &info->params[i]);
}

EmTechnique* EmMaterial::GetTechnique() { return EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_tech_index]; }

void EmMaterial::SavePriority(EmDrawContext* context) {
    m_priority[0] = context->m_ge_device_context.m_priority[0];
    m_priority[1] = context->m_ge_device_context.m_priority[1];
    m_priority[2] = context->m_ge_device_context.m_priority[2];
    m_priority[3] = context->m_ge_device_context.m_priority[3];
}

void EmMaterial::LoadPriority(EmDrawContext* context) {
    context->m_ge_device_context.m_priority[0] = m_priority[0];
    context->m_ge_device_context.m_priority[1] = m_priority[1];
    context->m_ge_device_context.m_priority[2] = m_priority[2];
    context->m_ge_device_context.m_priority[3] = m_priority[3];
}

void EmMaterial::ApplyMaterial(EmDrawContext* context, unsigned int flags) {
    EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_tech_index]->ApplyTechnique(context);
    m_driver_chain.Apply(context, flags);
}

int EmMaterial::SetParameter(EmShaderParamId id, const float* values, int count) {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_driver_chain.m_params; driver; driver = driver->m_next)
        if (driver->SetParameter(id, values, count) == 1) result = 1;
    return result;
}

int EmMaterial::GetParameter(EmShaderParamId id, float* values, int count) const {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_driver_chain.m_params; driver; driver = driver->m_next) {
        result = driver->GetParameter(id, values, count);
        if (result == 1) return 1;
    }
    return result;
}

const char* EmMaterial::GetMaterialName() const { return m_name; }

void EmMaterial::SetMaterialName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = '\0';
}

const char* EmMaterial::GetTechName() const { return m_tech_name; }

void EmMaterial::GetDriverFlag(EmShaderDriverFlagSet& flags) const { flags = m_driver_flag; }

const EmMaterialTechConfigInfo& EmMaterial::GetTechConfigInfo() const { return m_tech_config; }

int EmMaterial::GetTechIndex() const { return m_tech_index; }

void EmMaterial::SetFvfFlag(unsigned int flag) { m_fvf_flag = flag; }

unsigned int EmMaterial::GetFvfFlag() const { return m_fvf_flag; }

}  // namespace Eva
}  // namespace XG
