#include "Eva/EmMaterial.h"
#include <map>
#include <string.h>

namespace XG {
namespace Eva {

enum EmResult : int {};

enum {
    CMD_SET_VERTEX_SHADER = 0x2b,
    CMD_SET_PIXEL_SHADER = 0x2c,
};

template <class T>
static inline void pushShaderCommand(EmDrawContext* context, unsigned int id, T* shader) {
    if (!shader) return;
    shader->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
}

// ---- EmTechnique ----

EmTechnique::EmTechnique(void*) {
    memset(m_name, 0, sizeof(m_name));
    m_vertex_shader = nullptr;
    m_pixel_shader = nullptr;
    m_unk28 = -1;
    m_vs_index = -1;
    m_ps_index = -1;
    m_driver_flag.Clear();
}

EmTechnique::~EmTechnique() {}

const EmVertexShader* EmTechnique::GetVertexShader() const { return m_vertex_shader; }

const EmPixelShader* EmTechnique::GetPixelShader() const { return m_pixel_shader; }

void EmTechnique::GetShaderDriverFlag(EmShaderDriverFlagSet& flags) const { flags = m_driver_flag; }

void EmTechnique::GetShaderIndex(int& vs, int& ps) const {
    vs = m_vs_index;
    ps = m_ps_index;
}

void EmTechnique::ApplyTechnique(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_VERTEX_SHADER, m_vertex_shader->m_shader);
    pushShaderCommand(context, CMD_SET_PIXEL_SHADER, m_pixel_shader->m_shader);
}

void EmTechnique::ApplyVertexShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_VERTEX_SHADER, m_vertex_shader->m_shader);
}

void EmTechnique::ApplyPixelShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_PIXEL_SHADER, m_pixel_shader->m_shader);
}

// ---- EmShaderDriverFlagSet ----

void EmShaderDriverFlagSet::SetEnableMatrixId(EmShaderDriverMatrixId id) { m_matrix |= 1 << id; }

int EmShaderDriverFlagSet::GetEnableMatrixId(EmShaderDriverMatrixId id) const { return m_matrix & (1 << id); }

int EmShaderDriverFlagSet::IsExistMatrixId() const { return m_matrix; }

void EmShaderDriverFlagSet::SetEnableGlobalId(EmShaderDriverGlobalId id) { m_global |= 1 << id; }

int EmShaderDriverFlagSet::GetEnableGlobalId(EmShaderDriverGlobalId id) const { return m_global & (1 << id); }

int EmShaderDriverFlagSet::IsExistGlobalId() const { return m_global; }

void EmShaderDriverFlagSet::SetEnableVsId(EmShaderDriverVsId id) {
    int word = id >> 5;
    int bit = id - (word << 5);
    m_vs[word] |= 1 << (bit & 0xff);
}

int EmShaderDriverFlagSet::GetEnableVsId(EmShaderDriverVsId id) const {
    int word = id >> 5;
    int bit = id - (word << 5);
    return m_vs[word] & (1 << (bit & 0xff));
}

int EmShaderDriverFlagSet::IsExistVsId() const { return m_vs[1] | m_vs[0]; }

void EmShaderDriverFlagSet::SetEnablePsId(EmShaderDriverPsId id) {
    int word = id >> 5;
    int bit = id - (word << 5);
    m_ps[word] |= 1 << (bit & 0xff);
}

int EmShaderDriverFlagSet::GetEnablePsId(EmShaderDriverPsId id) const {
    int word = id >> 5;
    int bit = id - (word << 5);
    return m_ps[word] & (1 << (bit & 0xff));
}

int EmShaderDriverFlagSet::IsExistPsId() const { return m_ps[1] | m_ps[0]; }

// ---- EmTechniqueContainer ----

extern const char* const g_default_techniques[420];  // dat_180110530

void EmTechniqueContainer::ApplyTechnique(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyTechnique(context);
}

void EmTechniqueContainer::Initialize() { CreateDefaultTechnique(); }

void EmTechniqueContainer::Finalize() { Release(); }

EmResult EmTechniqueContainer::Create(const void* data, unsigned int size, int user) {
    return CreateAdd(data, size, user);
}

void EmTechniqueContainer::CreateDefaultTechnique() {
    m_techniques.Reserve(421);
    for (int i = 0; i < 420; ++i) CreateAddTechnique(g_default_techniques[i]);
    CreateAddTechnique("> Color_VS\tColor_PS\t/MtxP WVP");
    m_user_start = m_techniques.m_count;
}

void EmTechniqueContainer::Release() {
    unsigned int count = m_techniques.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        if (m_techniques[i]) {
            m_techniques[i]->Uninstantiate();
            m_techniques[i] = nullptr;
        }
    }
    m_techniques.m_count = 0;
    m_techniques.Reserve(1);
}

void EmTechniqueContainer::ReleaseUser() {
    if (m_user_start == (unsigned int)-1) return;
    for (unsigned int i = m_techniques.m_count - 1; i >= m_user_start; --i) {
        if (m_techniques[i]) {
            m_techniques[i]->Uninstantiate();
            m_techniques[i] = nullptr;
        }
    }
    m_techniques.Reserve(m_user_start);
}

EmResult EmTechniqueContainer::GetTechniqueData(int& index, EmShaderDriverFlagSet& flags, const char* name) const {
    int found = GetIndex(name);
    if (found < 0) return (EmResult)-3;
    index = found;
    m_techniques[found]->GetShaderDriverFlag(flags);
    return (EmResult)0;
}

int EmTechniqueContainer::GetIndex(const char* name) const {
    for (int i = m_techniques.m_count - 1; i >= 0; --i)
        if (_stricmp(m_techniques[i]->m_name, name) == 0) return i;
    return -1;
}

const char* EmTechniqueContainer::GetName(int index) const { return m_techniques[index]->m_name; }

EmTechniqueContainer* EmTechniqueContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmTechniqueContainer::GetShaderIndex(int& vs, int& ps, int index) const {
    m_techniques[index]->GetShaderIndex(vs, ps);
}

void EmTechniqueContainer::ApplyVertexShader(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyVertexShader(context);
}

void EmTechniqueContainer::ApplyPixelShader(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyPixelShader(context);
}

// ---- EmTechniqueNameMap ----

struct EmTechniqueKeyFormat {
    unsigned int version;
};

class XGCORE_API EmTechniqueNameMap {
public:
    void Finalize();
    void Release();
    unsigned int GetKeyFormatVersion(unsigned int id) const;

    void* m_unk00;
    std::map<unsigned int, EmTechniqueKeyFormat*> m_formats;  // 0x08
};

void EmTechniqueNameMap::Finalize() { Release(); }

unsigned int EmTechniqueNameMap::GetKeyFormatVersion(unsigned int id) const {
    std::map<unsigned int, EmTechniqueKeyFormat*>::const_iterator it = m_formats.find(id);
    if (it != m_formats.end() && it->second) return it->second->version;
    return 0;
}

}  // namespace Eva
}  // namespace XG
