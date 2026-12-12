#include <string.h>
#include "Eva/EmMaterial.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmShaderDriver.h"
#include "GE/Device.h"

namespace XG {
namespace Eva {

enum EmResult : int {};

void EmMatrixInverse(EmMatrix* out, const EmMatrix* in);  // sub_180041aa0, unexported

// Driver tables (names and register counts).
extern const EmShaderParamInfo g_shader_param_info[0x66];          // dat_180111350
extern const EmShaderDriverInfo g_shader_driver_matrix_info[10];   // dat_180112b40
extern const EmShaderDriverInfo g_shader_driver_global_info[0x16]; // dat_180112810
extern const EmShaderDriverInfo g_shader_driver_vs_info[0x25];     // dat_1801131d0
extern const EmShaderDriverInfo g_shader_driver_ps_info[0x24];     // dat_180112cc0

namespace {

enum {
    MATRIX_ID_NUM = 10,
    GLOBAL_ID_NUM = 0x16,
    VS_ID_NUM = 0x25,
    PS_ID_NUM = 0x24,
    PARAM_ID_NUM = 0x66,
};

enum {
    CMD_VS_CONSTANT_FLOAT = 0x2f,
};

inline EmVector rotate(EmVector v, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]);
    r.v = _mm_add_ps(r.v, _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]));
    r.v = _mm_add_ps(r.v, _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline GE::DeviceBase* contextDevice(EmDrawContext* context) { return &context->m_ge_device_context.m_device; }

inline void setVsMatrix(EmDrawContext* context, unsigned int reg, const EmMatrix& m) {
    EmMatrix t;
    Transpose(t, m);
    contextDevice(context)->SetVertexShaderConstantFloat(reg, t.m[0], 4);
}

// The light direction in object space, pointing at the light (EmShaderContext::GetLightDirection
// moved into the world's inverse rotation).
__forceinline void getLightVector(EmVector& out, const EmShaderContext& shader, const int& index) {
    EmMatrix m = shader.m_world;
    TransposeRotation(&m, &m);
    EmVector dir;
    if (static_cast<unsigned int>(index) <= 3)
        dir = shader.m_light_direction[index];
    else
        dir = EmMathConst::vX;
    EmVector v = rotate(dir, m);
    float length = sqrtf(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    out.v = _mm_setr_ps(-v.x, -v.y, -v.z, -v.w);
}

// The camera position in object space.
__forceinline void getEyePosition(EmVector& out, const EmShaderContext& shader) {
    EmMatrix m;
    shader.GetWV(m);
    InverseRigid(&m);
    out = m.Row(3);
}

}  // namespace

namespace {
__forceinline bool testFlag(const unsigned int* words, int i) {
    int index = i >> 5;
    unsigned int word = words[index];
    return (word & (1u << (i - (index << 5)))) != 0;
}

// -1..1 to 0..1.
inline float toUnitRange(const float& f) { return (f + 1.0f) * 0.5f; }

inline EmColor premultiply(const EmColor& c) {
    EmColor r;
    r.Set(c.r * c.a, c.g * c.a, c.b * c.a, 1.0f);
    return r;
}

inline EmColor scale(const EmColor& c, float f) {
    EmColor r = c;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(f));
    return r;
}
}  // namespace

// The rim light colour: the rim colour premultiplied by its alpha, scaled
// between the two rim parameters by how far the camera faces away from light 0
// (sub_180068e80).
// Internal, like the matrix helpers: its callers keep the context in r10.
static __declspec(noinline) void GetRimLightParameter(EmVector& out, const EmShaderContext& shader) {
    EmVector light = shader.m_light_direction[0];
    EmMatrix m = shader.m_view;
    EmVector view(m.m[0][2], m.m[1][2], m.m[2][2], 0.0f);
    float dot = view.x * light.x + view.y * light.y + view.z * light.z;
    float t = toUnitRange(-dot);
    EmColor color;
    color.v = shader.m_rim_color.v;
    float near_param = shader.m_rim_param[0];
    float far_param = shader.m_rim_param[1];
    EmColor a = scale(premultiply(color), near_param);
    EmColor b = scale(premultiply(color), far_param);
    float lo = near_param > 0.0f ? near_param : 0.0f;
    float hi = far_param > 0.0f ? far_param : 0.0f;
    EmColor r;
    r.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(t)), a.v);
    out.w = (hi - lo) * t + lo;
    out.x = r.r;
    out.y = r.g;
    out.z = r.b;
}

// Driver base classes -----------------------------------------------------------

__forceinline IEmShaderDriver::~IEmShaderDriver() {
    // EmGlobalDriverMemoryPool::Free, inlined.
    unsigned int handle = m_handle;
    EmGlobalDriverMemoryPool* pool = EmGlobalDriverMemoryPool::m_pInstance;
    GE::EngineLock lock;
    pool->m_pool.Remove(handle);
}

#define EM_DRIVER(Name)                                                \
    class Name : public IEmShaderDriver {                              \
    public:                                                            \
        explicit Name(unsigned int handle) { m_handle = handle; } \
        virtual ~Name() {}                                             \
        virtual void Apply(EmDrawContext* context);                    \
    }

#define EM_DRIVER_INDEXED(Name)                                                                   \
    class Name : public IEmShaderDriver {                                                         \
    public:                                                                                       \
        Name(unsigned int handle, int index) : m_index(index) { m_handle = handle; }              \
        virtual ~Name() {}                                                                        \
        virtual void Apply(EmDrawContext* context);                                               \
        int m_index; /* 0x18 */                                                                   \
    }

// Matrix drivers ----------------------------------------------------------------

EM_DRIVER(EmShaderDriverMatrixWVP);
EM_DRIVER(EmShaderDriverMatrixVP);
EM_DRIVER(EmShaderDriverMatrixWLP_PM);
EM_DRIVER(EmShaderDriverMatrixWLPB_PM);
EM_DRIVER(EmShaderDriverMatrixWVP_Prev);
EM_DRIVER(EmShaderDriverMatrixWIT);
EM_DRIVER(EmShaderDriverMatrixWV);
EM_DRIVER(EmShaderDriverMatrixW);
EM_DRIVER(EmShaderDriverMatrixWLP_SM);
EM_DRIVER(EmShaderDriverMatrixWLPB_SM);

void EmShaderDriverMatrixWVP::Apply(EmDrawContext* context) {
    EmMatrix m;
    context->m_shader_context.GetWVPTranspose(m);
    contextDevice(context)->SetVertexShaderConstantFloat(0, m.m[0], 4);
}

void EmShaderDriverMatrixVP::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix projection = shader.m_projection;
    EmMatrix m = shader.m_view * projection;
    setVsMatrix(context, 4, m);
}

void EmShaderDriverMatrixWLP_PM::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix world = shader.m_world;
    EmMatrix light_vp;
    shader.GetLightVP_PM(light_vp);
    EmMatrix m = world * light_vp;
    setVsMatrix(context, 0x18, m);
}

void EmShaderDriverMatrixWLPB_PM::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix world = shader.m_world;
    EmMatrix light_vp;
    shader.GetLightVP_PM(light_vp);
    EmMatrix scale_bias = shader.m_light_scale_bias_pm;
    EmMatrix m = world * light_vp * scale_bias;
    setVsMatrix(context, 0x1c, m);
}

void EmShaderDriverMatrixWVP_Prev::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix view = shader.m_view_prev;
    EmMatrix projection = shader.m_projection_prev;
    EmMatrix world = shader.m_world_prev;
    EmMatrix m = world * view * projection;
    setVsMatrix(context, 8, m);
}

void EmShaderDriverMatrixWIT::Apply(EmDrawContext* context) {
    EmMatrix m = context->m_shader_context.m_world;
    EmMatrixInverse(&m, &m);
    contextDevice(context)->SetVertexShaderConstantFloat(0xc, m.m[0], 4);
}

void EmShaderDriverMatrixWV::Apply(EmDrawContext* context) {
    EmMatrix m;
    context->m_shader_context.GetWVTranspose(m);
    contextDevice(context)->SetVertexShaderConstantFloat(0x20, m.m[0], 3);
}

void EmShaderDriverMatrixW::Apply(EmDrawContext* context) {
    EmMatrix m;
    TransposeDirect(m, context->m_shader_context.m_world);
    contextDevice(context)->SetVertexShaderConstantFloat(0x24, m.m[0], 3);
}

void EmShaderDriverMatrixWLP_SM::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix world = shader.m_world;
    EmMatrix light_vp;
    shader.GetLightVP_SM(light_vp);
    EmMatrix m = world * light_vp;
    setVsMatrix(context, 0x10, m);
}

void EmShaderDriverMatrixWLPB_SM::Apply(EmDrawContext* context) {
    const EmShaderContext& shader = context->m_shader_context;
    EmMatrix world = shader.m_world;
    EmMatrix light_vp;
    shader.GetLightVP_SM(light_vp);
    EmMatrix scale_bias = shader.m_light_scale_bias_sm;
    EmMatrix m = world * light_vp * scale_bias;
    setVsMatrix(context, 0x14, m);
}

// Global drivers ----------------------------------------------------------------

EM_DRIVER(EmShaderDriverGlobalElapsed_VS);
EM_DRIVER(EmShaderDriverGlobalElapsed_PS);
EM_DRIVER(EmShaderDriverGlobalFadeColor);
EM_DRIVER(EmShaderDriverGlobalSkinningEnable);
EM_DRIVER(EmShaderDriverGlobalAmbOclColor);
EM_DRIVER(EmShaderDriverGlobalProjScale);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec0_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec1_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec2_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec3_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec0_PS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec1_PS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec2_PS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalLightVec3_PS);
EM_DRIVER(EmShaderDriverGlobalEyePos_VS);
EM_DRIVER(EmShaderDriverGlobalEyePos_PS);
EM_DRIVER(EmShaderDriverGlobalRimLight_VS);
EM_DRIVER(EmShaderDriverGlobalRimLight_PS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalUserFlag0_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalUserFlag1_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalUserFlag2_VS);
EM_DRIVER_INDEXED(EmShaderDriverGlobalUserFlag3_VS);

void EmShaderDriverGlobalFadeColor::Apply(EmDrawContext* context) { context->m_shader_context.ApplyFadeColor(); }

void EmShaderDriverGlobalSkinningEnable::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    shader.m_device->SetVertexShaderConstantBool(0, &shader.m_skinning_enable, 1);
}

void EmShaderDriverGlobalAmbOclColor::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    shader.m_device->SetVertexShaderConstantBool(3, &shader.m_amb_ocl_enable, 1);
    unsigned long long* cmd = shader.m_device->m_command_list->Allocate(6, 16);
    cmd[0] = (CMD_VS_CONSTANT_FLOAT << 16) | 6;
    cmd[1] = 0x28;
    memcpy(&cmd[4], &shader.m_amb_ocl_color, 16);
}

void EmShaderDriverGlobalProjScale::Apply(EmDrawContext* context) { context->m_shader_context.ApplyFixProjXEnable(); }

#define EM_LIGHT_VEC_APPLY(Name, SetConstant, reg)                      \
    void Name::Apply(EmDrawContext* context) {                          \
        EmShaderContext& shader = context->m_shader_context;            \
        EmVector v;                                                     \
        getLightVector(v, shader, m_index);                             \
        shader.m_device->SetConstant(reg, &v.x, 1);                     \
    }

EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec0_VS, SetVertexShaderConstantFloat, 0x3a)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec1_VS, SetVertexShaderConstantFloat, 0x3d)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec2_VS, SetVertexShaderConstantFloat, 0x40)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec3_VS, SetVertexShaderConstantFloat, 0x43)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec0_PS, SetPixelShaderConstantFloat, 0x15)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec1_PS, SetPixelShaderConstantFloat, 0x18)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec2_PS, SetPixelShaderConstantFloat, 0x1b)
EM_LIGHT_VEC_APPLY(EmShaderDriverGlobalLightVec3_PS, SetPixelShaderConstantFloat, 0x1e)

void EmShaderDriverGlobalEyePos_VS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmVector v;
    getEyePosition(v, shader);
    shader.m_device->SetVertexShaderConstantFloat(0x46, &v.x, 1);
}

void EmShaderDriverGlobalEyePos_PS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmVector v;
    getEyePosition(v, shader);
    shader.m_device->SetPixelShaderConstantFloat(0x21, &v.x, 1);
}

void EmShaderDriverGlobalRimLight_VS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmVector v;
    GetRimLightParameter(v, shader);
    shader.m_device->SetVertexShaderConstantFloat(0x36, &v.x, 1);
}

void EmShaderDriverGlobalRimLight_PS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmVector v;
    GetRimLightParameter(v, shader);
    shader.m_device->SetPixelShaderConstantFloat(0x11, &v.x, 1);
}

#define EM_USER_FLAG_APPLY(Name, reg)                                   \
    void Name::Apply(EmDrawContext* context) {                          \
        EmShaderContext& shader = context->m_shader_context;            \
        int flag = shader.m_user_flag_vs[m_index];                      \
        shader.m_device->SetVertexShaderConstantBool(reg, &flag, 1);    \
    }

EM_USER_FLAG_APPLY(EmShaderDriverGlobalUserFlag0_VS, 0xc)
EM_USER_FLAG_APPLY(EmShaderDriverGlobalUserFlag1_VS, 0xd)
EM_USER_FLAG_APPLY(EmShaderDriverGlobalUserFlag2_VS, 0xe)
EM_USER_FLAG_APPLY(EmShaderDriverGlobalUserFlag3_VS, 0xf)

void EmShaderDriverGlobalElapsed_PS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmTuple t = shader.m_elapsed_time;
    shader.m_device->SetPixelShaderConstantFloat(0x38, &t.x, 1);
}

void EmShaderDriverGlobalElapsed_VS::Apply(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmTuple t = shader.m_elapsed_time;
    shader.m_device->SetVertexShaderConstantFloat(0x5d, &t.x, 1);
}

// EmShaderDriverChain -----------------------------------------------------------

EmShaderDriverChain::EmShaderDriverChain() : m_drivers(nullptr), m_params(nullptr) {}

EmShaderDriverChain::~EmShaderDriverChain() { Release(); }

void EmShaderDriverChain::Create(const EmShaderDriverFlagSet& flags) {
    IEmShaderDriver* tail = nullptr;
    if (flags.m_matrix) {
        for (int i = 0; i < MATRIX_ID_NUM; ++i)
            if (flags.m_matrix & (1 << i)) createDriverListMatrix((EmShaderDriverMatrixId)i, &m_drivers, &tail);
    }
    if (flags.m_global) {
        for (int i = 0; i < GLOBAL_ID_NUM; ++i)
            if (flags.m_global & (1 << i)) createDriverListGlobal((EmShaderDriverGlobalId)i, &m_drivers, &tail);
    }
    IEmShaderDriverParam* param_tail = nullptr;
    if (flags.m_vs[0] | flags.m_vs[1]) {
        for (int i = 0; i < VS_ID_NUM; ++i)
            if (testFlag(flags.m_vs, i))
                createDriverListVsParam((EmShaderDriverVsId)i, &m_params, &param_tail);
    }
    if (flags.m_ps[0] | flags.m_ps[1]) {
        for (int i = 0; i < PS_ID_NUM; ++i)
            if (testFlag(flags.m_ps, i))
                createDriverListPsParam((EmShaderDriverPsId)i, &m_params, &param_tail);
    }
}

int EmShaderDriverChain::Save(void* data, int size) {
    int total = 0;
    for (IEmShaderDriverParam* driver = m_params; driver; driver = driver->m_next) total += driver->Save(data, size);
    return total;
}

void EmShaderDriverChain::Release() {
    if (m_drivers) {
        releaseDriverGlobal(m_drivers);
        m_drivers = nullptr;
    }
    if (m_params) {
        IEmShaderDriverParam* param = m_params;
        while (param) {
            IEmShaderDriverParam* current = param;
            param = param->m_next;
            delete current;
        }
        m_params = nullptr;
    }
}

void EmShaderDriverChain::Apply(EmDrawContext* context, unsigned int flags) {
    if (flags & 1)
        for (IEmShaderDriver* driver = m_drivers; driver; driver = driver->m_next) driver->Apply(context);
    if (flags & 2)
        for (IEmShaderDriverParam* driver = m_params; driver; driver = driver->m_next) driver->Apply(context);
}

int EmShaderDriverChain::GetParameter(EmShaderParamId id, float* values, int count) const {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_params; driver; driver = driver->m_next) {
        result = driver->GetParameter(id, values, count);
        if (result == 1) return 1;
    }
    return result;
}

int EmShaderDriverChain::SetParameter(EmShaderParamId id, const float* values, int count) {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_params; driver; driver = driver->m_next)
        if (driver->SetParameter(id, values, count) == 1) result = 1;
    return result;
}

#define EM_CREATE_DRIVER_LIST(Name, Create, Id, T)                    \
    EmResult EmShaderDriverChain::Name(Id id, T** head, T** tail) {   \
        T* first = *head;                                             \
        T* last = *tail;                                              \
        T* driver = Create(id);                                       \
        if (!driver) return (EmResult)-1;                             \
        if (!first)                                                   \
            first = driver;                                           \
        else                                                          \
            last->m_next = driver;                                    \
        driver->m_next = nullptr;                                     \
        *head = first;                                                \
        *tail = driver;                                               \
        return (EmResult)0;                                           \
    }

EM_CREATE_DRIVER_LIST(createDriverListMatrix, createDriverMatrix, EmShaderDriverMatrixId, IEmShaderDriver)
EM_CREATE_DRIVER_LIST(createDriverListGlobal, createDriverGlobal, EmShaderDriverGlobalId, IEmShaderDriver)
EM_CREATE_DRIVER_LIST(createDriverListVsParam, createDriverVsParam, EmShaderDriverVsId, IEmShaderDriverParam)
EM_CREATE_DRIVER_LIST(createDriverListPsParam, createDriverPsParam, EmShaderDriverPsId, IEmShaderDriverParam)

IEmShaderDriver* EmShaderDriverChain::createDriverMatrix(EmShaderDriverMatrixId id) {
    EmGlobalDriverMemoryPool* pool = EmGlobalDriverMemoryPool::m_pInstance;
    IEmShaderDriver* driver = nullptr;
    unsigned int handle = pool->Alloc();
    void* buffer = pool->m_pool.Find(handle);
    switch (id) {
    case 0: driver = new (buffer) EmShaderDriverMatrixWVP(handle); break;
    case 1: driver = new (buffer) EmShaderDriverMatrixVP(handle); break;
    case 2: driver = new (buffer) EmShaderDriverMatrixWLP_PM(handle); break;
    case 3: driver = new (buffer) EmShaderDriverMatrixWLPB_PM(handle); break;
    case 4: driver = new (buffer) EmShaderDriverMatrixWVP_Prev(handle); break;
    case 5: driver = new (buffer) EmShaderDriverMatrixWIT(handle); break;
    case 6: driver = new (buffer) EmShaderDriverMatrixWV(handle); break;
    case 7: driver = new (buffer) EmShaderDriverMatrixW(handle); break;
    case 8: driver = new (buffer) EmShaderDriverMatrixWLP_SM(handle); break;
    case 9: driver = new (buffer) EmShaderDriverMatrixWLPB_SM(handle); break;
    }
    return driver;
}

IEmShaderDriver* EmShaderDriverChain::createDriverGlobal(EmShaderDriverGlobalId id) {
    EmGlobalDriverMemoryPool* pool = EmGlobalDriverMemoryPool::m_pInstance;
    IEmShaderDriver* driver = nullptr;
    unsigned int handle = pool->Alloc();
    void* buffer = pool->m_pool.Find(handle);
    switch (id) {
    case 0: driver = new (buffer) EmShaderDriverGlobalElapsed_VS(handle); break;
    case 1: driver = new (buffer) EmShaderDriverGlobalElapsed_PS(handle); break;
    case 2: driver = new (buffer) EmShaderDriverGlobalFadeColor(handle); break;
    case 3: driver = new (buffer) EmShaderDriverGlobalSkinningEnable(handle); break;
    case 4: driver = new (buffer) EmShaderDriverGlobalAmbOclColor(handle); break;
    case 5: driver = new (buffer) EmShaderDriverGlobalProjScale(handle); break;
    case 6: driver = new (buffer) EmShaderDriverGlobalLightVec0_VS(handle, 0); break;
    case 7: driver = new (buffer) EmShaderDriverGlobalLightVec1_VS(handle, 1); break;
    case 8: driver = new (buffer) EmShaderDriverGlobalLightVec2_VS(handle, 2); break;
    case 9: driver = new (buffer) EmShaderDriverGlobalLightVec3_VS(handle, 3); break;
    case 10: driver = new (buffer) EmShaderDriverGlobalLightVec0_PS(handle, 0); break;
    case 11: driver = new (buffer) EmShaderDriverGlobalLightVec1_PS(handle, 1); break;
    case 12: driver = new (buffer) EmShaderDriverGlobalLightVec2_PS(handle, 2); break;
    case 13: driver = new (buffer) EmShaderDriverGlobalLightVec3_PS(handle, 3); break;
    case 14: driver = new (buffer) EmShaderDriverGlobalEyePos_VS(handle); break;
    case 15: driver = new (buffer) EmShaderDriverGlobalEyePos_PS(handle); break;
    case 16: driver = new (buffer) EmShaderDriverGlobalRimLight_VS(handle); break;
    case 17: driver = new (buffer) EmShaderDriverGlobalRimLight_PS(handle); break;
    case 18: driver = new (buffer) EmShaderDriverGlobalUserFlag0_VS(handle, 0); break;
    case 19: driver = new (buffer) EmShaderDriverGlobalUserFlag1_VS(handle, 1); break;
    case 20: driver = new (buffer) EmShaderDriverGlobalUserFlag2_VS(handle, 2); break;
    case 21: driver = new (buffer) EmShaderDriverGlobalUserFlag3_VS(handle, 3); break;
    }
    return driver;
}

void EmShaderDriverChain::releaseDriverGlobal(IEmShaderDriver* driver) {
    while (driver) {
        IEmShaderDriver* current = driver;
        driver = driver->m_next;
        delete current;
    }
}

// Name lookups ------------------------------------------------------------------

EmShaderParamId emGetShaderParameterID(const char* name) {
    for (int i = 0; i < PARAM_ID_NUM; ++i)
        if (!_stricmp(name, g_shader_param_info[i].name)) return (EmShaderParamId)i;
    return (EmShaderParamId)-1;
}

EmShaderDriverMatrixId emGetShaderDriverMatrixID(const char* name) {
    for (int i = 0; i < MATRIX_ID_NUM; ++i)
        if (!_stricmp(name, g_shader_driver_matrix_info[i].name)) return (EmShaderDriverMatrixId)i;
    return (EmShaderDriverMatrixId)-1;
}

EmShaderDriverGlobalId emGetShaderDriverGlobalID(const char* name) {
    for (int i = 0; i < GLOBAL_ID_NUM; ++i)
        if (!_stricmp(name, g_shader_driver_global_info[i].name)) return (EmShaderDriverGlobalId)i;
    return (EmShaderDriverGlobalId)-1;
}

EmShaderDriverVsId emGetShaderDriverVsID(const char* name) {
    for (int i = 0; i < VS_ID_NUM; ++i)
        if (!_stricmp(name, g_shader_driver_vs_info[i].name)) return (EmShaderDriverVsId)i;
    return (EmShaderDriverVsId)-1;
}

EmShaderDriverPsId emGetShaderDriverPsID(const char* name) {
    for (int i = 0; i < PS_ID_NUM; ++i)
        if (!_stricmp(name, g_shader_driver_ps_info[i].name)) return (EmShaderDriverPsId)i;
    return (EmShaderDriverPsId)-1;
}

void emGetShaderParameterNum(unsigned int& vs_num, unsigned int& ps_num, const EmShaderDriverFlagSet& flags) {
    vs_num = 0;
    ps_num = 0;
    for (int i = 0; i < VS_ID_NUM; ++i)
        if (testFlag(flags.m_vs, i))
            vs_num += g_shader_driver_vs_info[i].count;
    for (int i = 0; i < PS_ID_NUM; ++i)
        if (testFlag(flags.m_ps, i))
            ps_num += g_shader_driver_ps_info[i].count;
}

const EmShaderDriverInfo* emGetShaderDriverVsInfo(EmShaderDriverVsId id) { return &g_shader_driver_vs_info[id]; }

const EmShaderDriverInfo* emGetShaderDriverPsInfo(EmShaderDriverPsId id) { return &g_shader_driver_ps_info[id]; }

const EmShaderParamInfo* emGetShaderPrameterInfo(EmShaderParamId id) { return &g_shader_param_info[id]; }

}  // namespace Eva
}  // namespace XG
