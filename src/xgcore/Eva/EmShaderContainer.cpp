#include <d3d11shader.h>
#include <string.h>
#include <string>
#include "Eva/EmShader.h"
#include "Eva/EmDrawContext.h"

// The original calls the compiler DLL import directly; this SDK declares only
// the import-library entry point.
extern "C" __declspec(dllimport) HRESULT WINAPI D3DReflect(
    LPCVOID data, SIZE_T size, REFIID iid, void** reflection);

namespace XG {
namespace Eva {

enum EmResult : int {};

enum {
    CMD_SET_VERTEX_SHADER = 0x2b,
    CMD_SET_PIXEL_SHADER = 0x2c,
    CMD_SET_COMPUTE_SHADER = 0x2d,
};

static const unsigned int EMB_MAGIC = 0x424d4523;  // "#EMB"

// The built-in shaders (bytecode embedded in xgcore).
struct EmShaderTableEntry {
    const char* name;   // 0x00
    void* data;         // 0x08
    unsigned int size;  // 0x10
};
extern const EmShaderTableEntry g_default_vertex_shaders[220];  // dat_180115c70
extern const EmShaderTableEntry g_default_pixel_shaders[305];   // dat_180117110

namespace {

// Reflection interface IID for the D3DCOMPILER_43.dll import.
const GUID kShaderReflection43IID = {
    0x0a233719, 0x3960, 0x4578, {0x9d, 0x7c, 0x20, 0x3b, 0x8b, 0x1d, 0x9c, 0xc1},
};


// Input semantics a vertex shader may read (dat_18033fff0).
const char* const kSemantics[10] = {
    "POSITION", "BLENDINDICES", "BLENDWEIGHT", "NORMAL", "POINTSIZE",
    "TANGENT",  "BINORMAL",     "COLOR",       "TEXCOORD", "INSTDATA",
};

// DXGI formats of the vertex elements (dat_180340040). GUESS: the lookup into it
// does nothing; the target still runs it.
const int kFormats[8] = {41, 16, 6, 2, 87, 30, 34, 10};

template <class T>
inline void releaseResource(T*& member) {
    T* resource = member;
    if (resource) {
        long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&resource->m_ref));
        if (count == 0)
            GE::ResourceManager::GetInstancePtr()->Release(resource);
        member = nullptr;
    }
}

template <class T>
inline void pushShaderCommand(EmDrawContext* context, unsigned int id, T* shader) {
    if (!shader) return;
    shader->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
}

// A COM pointer released on scope exit (shaped like WRL's ComPtr).
template <class T>
class ComPtr {
public:
    ComPtr() : m_ptr(nullptr) {}
    ~ComPtr() {
        T* ptr = m_ptr;
        if (ptr) {
            m_ptr = nullptr;
            ptr->Release();
        }
    }
    T** GetAddressOf() { return &m_ptr; }
    T* operator->() const { return m_ptr; }

private:
    T* m_ptr;
};

template <class T>
inline T* newShader() {
    return new (XG::g_heap.Alloc(sizeof(T), 16, nullptr, -1, nullptr)) T(nullptr);
}

template <class T>
inline void uninstantiate(EmPtrArray<T>& shaders, unsigned int index) {
    if (shaders[index]) {
        shaders[index]->Uninstantiate();
        shaders[index] = nullptr;
    }
}

}  // namespace

template <class T>
void EmOwnedPtrArray<T>::ReleaseAll() {
    unsigned int count = this->m_count;
    for (unsigned int i = 0; i < count; ++i) {
        this->m_data[i]->Release();
        uninstantiate(*this, i);
    }
    this->m_count = 0;
    this->Reserve(1);
}

// Shader creation from (data, size, name), appending to the list ---------------
// (sub_1800604f0, sub_180060700, sub_180060860)

__declspec(noinline) EmResult createAddVertexShader(void* data, unsigned int size, const char* name,
                                                    EmPtrArray<EmVertexShader>* shaders) {
    if (!data || !name) return (EmResult)-4;
    EmVertexShader* shader = newShader<EmVertexShader>();
    EmVertexShaderDesc desc;
    desc.data = data;
    desc.size = size;
    EmResult result = shader->Create(desc);
    if (result) {
        shader->Release();
        shader->Uninstantiate();
        return result;
    }
    std::string base(name);  // the name up to its first '.'
    std::string::size_type dot = base.find('.');
    if (dot != std::string::npos) base = base.substr(0, dot);
    shader->SetName(base.c_str());
    static_cast<EmOwnedPtrArray<EmVertexShader>*>(shaders)->Add(shader);
    return (EmResult)0;
}

__declspec(noinline) EmResult createAddPixelShader(void* data, unsigned int size, const char* name,
                                                   EmPtrArray<EmPixelShader>* shaders) {
    EmPixelShader* shader = newShader<EmPixelShader>();
    char base[0x21] = {};
    strncpy(base, name, 0x20);
    char* dot = strchr(base, '.');
    if (dot) *dot = 0;
    shader->SetName(base);
    EmPixelShaderDesc desc;
    desc.data = data;
    desc.size = size;
    EmResult result = shader->Create(desc);
    if (result) {
        shader->Release();
        shader->Uninstantiate();
        return result;
    }
    static_cast<EmOwnedPtrArray<EmPixelShader>*>(shaders)->Add(shader);
    return (EmResult)0;
}

__declspec(noinline) EmResult createAddComputeShader(void* data, unsigned int size, const char* name,
                                                     EmPtrArray<EmComputeShader>* shaders) {
    if (!data || !name) return (EmResult)-4;
    EmComputeShader* shader = newShader<EmComputeShader>();
    EmComputeShaderDesc desc;
    desc.data = data;
    desc.size = size;
    EmResult result = shader->Create(desc);
    if (result) {
        shader->Release();
        shader->Uninstantiate();
        return result;
    }
    std::string base(name);  // the name up to its first '.'
    std::string::size_type dot = base.find('.');
    if (dot != std::string::npos) base = base.substr(0, dot);
    shader->SetName(base.c_str());
    static_cast<EmOwnedPtrArray<EmComputeShader>*>(shaders)->Add(shader);
    return (EmResult)0;
}

// EmVertexShader -------------------------------------------------------------

EmVertexShader::EmVertexShader(void*) : m_shader(nullptr), m_fvf_flag(0) {}

EmVertexShader::~EmVertexShader() { releaseResource(m_shader); }

EmVertexShader* EmVertexShader::Instantiate(const char* file, int line, const char* name, void*) {
    return new (XG::g_heap.Alloc(sizeof(EmVertexShader), 16, file, line, name)) EmVertexShader(nullptr);
}

EmResult EmVertexShader::Create(const EmVertexShaderDesc& desc) {
    EmResult result = (EmResult)GE::CreateVertexShader(desc.data, desc.size, &m_shader, nullptr);
    if (result) return result;
    ComPtr<ID3D11ShaderReflection> reflection;
    if (SUCCEEDED(D3DReflect(desc.data, desc.size, kShaderReflection43IID,
                             reinterpret_cast<void**>(reflection.GetAddressOf())))) {
        D3D11_SHADER_DESC shader_desc;
        reflection->GetDesc(&shader_desc);
        m_fvf_flag = result;
        for (unsigned int i = 0; i < shader_desc.InputParameters; ++i) {
            D3D11_SIGNATURE_PARAMETER_DESC param;
            reflection->GetInputParameterDesc(i, &param);
            int semantic = 0;
            for (unsigned int j = 0; j < 10; ++j) {
                if (strcmp(param.SemanticName, kSemantics[j]) == 0) {
                    semantic = j;
                    break;
                }
            }
            unsigned int format;
            for (format = 0; format < 8; ++format)
                if (kFormats[format] == 0) break;
            switch (semantic) {
            case 0:
                m_fvf_flag |= 0x1;
                break;
            case 1:
            case 2:
                m_fvf_flag |= 0x200;
                break;
            case 3:
                m_fvf_flag |= 0x2;
                break;
            case 5:
                m_fvf_flag |= 0x80;
                break;
            case 6:
                m_fvf_flag |= 0x100;
                break;
            case 7:
                if (param.SemanticIndex == 0)
                    m_fvf_flag |= 0x40;
                else if (param.SemanticIndex == 1)
                    m_fvf_flag |= 0x400;
                break;
            case 8:
                if (param.SemanticIndex == 0)
                    m_fvf_flag |= 0x4;
                else if (param.SemanticIndex == 1)
                    m_fvf_flag |= 0x8;
                else if (param.SemanticIndex == 2)
                    m_fvf_flag |= 0x10;
                else if (param.SemanticIndex == 3)
                    m_fvf_flag |= 0x20;
                break;
            }
        }
    }
    return result;
}

void EmVertexShader::Release() { releaseResource(m_shader); }

void EmVertexShader::ApplyVertexShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_VERTEX_SHADER, m_shader);
}

void EmVertexShader::SetName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
}

const char* EmVertexShader::GetName() const { return m_name; }

// EmPixelShader --------------------------------------------------------------

EmPixelShader::EmPixelShader(void*) : m_shader(nullptr) {}

EmPixelShader::~EmPixelShader() { releaseResource(m_shader); }

EmResult EmPixelShader::Create(const EmPixelShaderDesc& desc) {
    return (EmResult)GE::CreatePixelShader(desc.data, desc.size, &m_shader, nullptr);
}

void EmPixelShader::Release() { releaseResource(m_shader); }

void EmPixelShader::ApplyPixelShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_PIXEL_SHADER, m_shader);
}

void EmPixelShader::SetName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
}

// EmComputeShader ------------------------------------------------------------

EmComputeShader::EmComputeShader(void*) : m_shader(nullptr) {}

EmComputeShader::~EmComputeShader() { releaseResource(m_shader); }

EmComputeShader* EmComputeShader::Instantiate(const char* file, int line, const char* name, void*) {
    return new (XG::g_heap.Alloc(sizeof(EmComputeShader), 16, file, line, name)) EmComputeShader(nullptr);
}

EmResult EmComputeShader::Create(const EmComputeShaderDesc& desc) {
    return (EmResult)GE::CreateComputeShader(desc.data, desc.size, &m_shader, nullptr);
}

void EmComputeShader::Release() { releaseResource(m_shader); }

void EmComputeShader::ApplyComputeShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_COMPUTE_SHADER, m_shader);
}

void EmComputeShader::SetName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
}

// EmVsContainer --------------------------------------------------------------

EmVsContainer::EmVsContainer() {
    m_shaders.Reserve(25);
    m_user_start = (unsigned int)-1;
}

EmVsContainer::~EmVsContainer() {}

EmVsContainer* EmVsContainer::GetInstance() {
    static EmVsContainer s_instance;
    return &s_instance;
}

EmVsContainer* EmVsContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmVsContainer::Initialize() { CreateDefaultShader(); }

void EmVsContainer::Finalize() { Release(); }

EmResult EmVsContainer::CreateAddShader(const EMB_HEADER* header, unsigned int size) {
    EmResult result = (EmResult)0;
    volatile unsigned int magic = EMB_MAGIC;
    if (header->magic != magic) return (EmResult)-1;
    m_shaders.Reserve(m_shaders.m_count + header->count);
    unsigned int count = header->count;
    EMB_HEADER* copy = static_cast<EMB_HEADER*>(xgHeapAlloc(size, 16));
    memcpy(copy, header, size);
    m_buffers.Add(copy);
    for (int i = 0; (unsigned int)i < count; ++i) {
        void* data = const_cast<void*>(copy->GetData(i));
        const char* name = copy->GetName(i);
        unsigned int data_size = copy->GetSize(i);
        result = createAddVertexShader(data, data_size, name, &m_shaders);
        if (result) break;
    }
    return result;
}

void EmVsContainer::CreateDefaultShader() {
    m_shaders.Reserve(220);
    for (int i = 0; i < 220; ++i) {
        const EmShaderTableEntry& entry = g_default_vertex_shaders[i];
        if (createAddVertexShader(entry.data, entry.size, entry.name, &m_shaders)) break;
    }
    m_user_start = m_shaders.m_count;
}

void EmVsContainer::Release() {
    m_shaders.ReleaseAll();
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i)
        if (m_buffers[i]) xgHeapFree(m_buffers[i]);
    m_user_start = (unsigned int)-1;
    m_buffers.m_count = 0;
}

void EmVsContainer::ReleaseUser() {
    if (m_user_start == (unsigned int)-1) return;
    for (unsigned int i = m_shaders.m_count - 1; i >= m_user_start; --i) {
        m_shaders[i]->Release();
        uninstantiate(m_shaders, i);
    }
    m_shaders.Reserve(m_user_start);
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i)
        if (m_buffers[i]) xgHeapFree(m_buffers[i]);
    m_buffers.m_count = 0;
}

int EmVsContainer::GetIndex(const char* name) const {
    for (int i = m_shaders.m_count - 1; i >= 0; --i)
        if (strncmp(name, m_shaders[i]->m_name, 0x20) == 0) return i;
    return -3;
}

void EmVsContainer::ApplyVertexShader(EmDrawContext* context, int index) {
    m_shaders[index]->ApplyVertexShader(context);
}

// EmPsContainer --------------------------------------------------------------

EmPsContainer::EmPsContainer() {
    m_shaders.Reserve(32);
    m_user_start = (unsigned int)-1;
}

EmPsContainer::~EmPsContainer() {}

EmPsContainer* EmPsContainer::GetInstance() {
    static EmPsContainer s_instance;
    return &s_instance;
}

EmPsContainer* EmPsContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmPsContainer::Initialize() { CreateDefaultShader(); }

void EmPsContainer::Finalize() { Release(); }

EmResult EmPsContainer::CreateAddShader(const EMB_HEADER* header, unsigned int size) {
    EmResult result = (EmResult)0;
    volatile unsigned int magic = EMB_MAGIC;
    if (header->magic != magic) return (EmResult)-1;
    m_shaders.Reserve(m_shaders.m_count + header->count);
    unsigned int count = header->count;
    EMB_HEADER* copy = static_cast<EMB_HEADER*>(xgHeapAlloc(size, 16));
    memcpy(copy, header, size);
    m_buffers.Add(copy);
    for (int i = 0; (unsigned int)i < count; ++i) {
        void* data = const_cast<void*>(copy->GetData(i));
        const char* name = copy->GetName(i);
        unsigned int data_size = copy->GetSize(i);
        result = createAddPixelShader(data, data_size, name, &m_shaders);
        if (result) break;
    }
    return result;
}

void EmPsContainer::CreateDefaultShader() {
    m_shaders.Reserve(305);
    for (int i = 0; i < 305; ++i) {
        const EmShaderTableEntry& entry = g_default_pixel_shaders[i];
        createAddPixelShader(entry.data, entry.size, entry.name, &m_shaders);
    }
    m_user_start = m_shaders.m_count;
}

void EmPsContainer::Release() {
    m_shaders.ReleaseAll();
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i) xgHeapFree(m_buffers[i]);
    m_user_start = (unsigned int)-1;
    m_buffers.m_count = 0;
}

void EmPsContainer::ReleaseUser() {
    if (m_user_start == (unsigned int)-1) return;
    for (unsigned int i = m_shaders.m_count - 1; i >= m_user_start; --i) {
        m_shaders[i]->Release();
        uninstantiate(m_shaders, i);
    }
    m_shaders.Reserve(m_user_start);
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i) xgHeapFree(m_buffers[i]);
    m_buffers.m_count = 0;
}

int EmPsContainer::GetIndex(const char* name) const {
    for (int i = m_shaders.m_count - 1; i >= 0; --i)
        if (strncmp(name, m_shaders[i]->m_name, 0x20) == 0) return i;
    return -3;
}

void EmPsContainer::ApplyPixelShader(EmDrawContext* context, int index) {
    m_shaders[index]->ApplyPixelShader(context);
}

// EmCsContainer --------------------------------------------------------------

EmCsContainer::EmCsContainer() { m_user_start = (unsigned int)-1; }

EmCsContainer::~EmCsContainer() {}

EmCsContainer* EmCsContainer::GetInstance() {
    static EmCsContainer s_instance;
    return &s_instance;
}

EmCsContainer* EmCsContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmCsContainer::Initialize() { m_user_start = m_shaders.m_count; }

EmResult EmCsContainer::CreateAddShader(const EMB_HEADER* header, unsigned int size) {
    EmResult result = (EmResult)0;
    volatile unsigned int magic = EMB_MAGIC;
    if (header->magic != magic) return (EmResult)-1;
    m_shaders.Reserve(m_shaders.m_count + header->count);
    unsigned int count = header->count;
    EMB_HEADER* copy = static_cast<EMB_HEADER*>(xgHeapAlloc(size, 16));
    memcpy(copy, header, size);
    m_buffers.Add(copy);
    for (int i = 0; (unsigned int)i < count; ++i) {
        void* data = const_cast<void*>(copy->GetData(i));
        const char* name = copy->GetName(i);
        unsigned int data_size = copy->GetSize(i);
        result = createAddComputeShader(data, data_size, name, &m_shaders);
        if (result) break;
    }
    return result;
}

void EmCsContainer::Release() {
    m_shaders.ReleaseAll();
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i) xgHeapFree(m_buffers[i]);
    m_user_start = (unsigned int)-1;
    m_buffers.m_count = 0;
}

void EmCsContainer::ReleaseUser() {
    if (m_user_start == (unsigned int)-1) return;
    for (unsigned int i = m_shaders.m_count - 1; i >= m_user_start; --i) {
        m_shaders[i]->Release();
        uninstantiate(m_shaders, i);
    }
    m_shaders.Reserve(m_user_start);
    unsigned int count = m_buffers.m_count;
    for (unsigned int i = 0; i < count; ++i) xgHeapFree(m_buffers[i]);
    m_buffers.m_count = 0;
}

int EmCsContainer::GetIndex(const char* name) const {
    for (int i = m_shaders.m_count - 1; i >= 0; --i)
        if (strncmp(name, m_shaders[i]->m_name, 0x20) == 0) return i;
    return -3;
}

void EmCsContainer::ApplyComputeShader(EmDrawContext* context, int index) {
    m_shaders[index]->ApplyComputeShader(context);
}

}  // namespace Eva
}  // namespace XG
