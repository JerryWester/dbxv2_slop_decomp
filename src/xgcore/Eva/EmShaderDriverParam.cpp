// The per-material shader parameter drivers: one class per vertex and pixel
// shader constant (EmShaderDriverVsId, EmShaderDriverPsId). Each keeps its
// material parameters (EmShaderParamId), saves them as EMM parameter records
// and uploads them, combined with the scene state, when the material is drawn.
//
// The classes of one parameter group share their Get/Set/Save code (the linker
// folded the copies), so the groups are base classes here. Class names are
// GUESSES built from the driver names.
#include "Eva/EmMaterial.h"
#include "Eva/EmShaderDriver.h"
#include "GE/Device.h"

namespace XG {
namespace Eva {

extern const EmShaderParamInfo g_shader_param_info[0x66];       // dat_180111350
extern const EmShaderDriverInfo g_shader_driver_vs_info[0x25];  // dat_1801131d0

namespace {

// Group ids of GetParameter/SetParameter: all values of the driver at once.
enum {
    PARAM_ALL_MAT_DIF = 0x67,
    PARAM_ALL_MAT_SPC = 0x68,
    PARAM_ALL_MAT_AMB = 0x69,
    PARAM_ALL_SSS = 0x6a,
    PARAM_ALL_MAT_COL = 0x6b,     // + index, 8
    PARAM_ALL_MAT_SCALE = 0x73,   // + index, 2
    PARAM_ALL_MAT_OFFSET = 0x75,  // + index, 2
    PARAM_ALL_GLARE_COL = 0x77,
    PARAM_ALL_BRUSH = 0x78,
    PARAM_ALL_EDGE = 0x79,
    PARAM_ALL_VS_FLAG = 0x7a,
};

// The first entry of each driver's EmShaderDriverVsId block.
enum {
    VS_MAT_DIF = 0,
    VS_MAT_SPC = 4,
    VS_TEX_SCRL = 13,
    VS_MAT_COL = 17,
    VS_MAT_SCALE = 25,
    VS_MAT_OFFSET = 27,
};

// Parameter ids of the indexed drivers.
const int s_mat_col_r[8] = {27, 31, 35, 39, 43, 47, 51, 55};
const int s_mat_col_g[8] = {28, 32, 36, 40, 44, 48, 52, 56};
const int s_mat_col_b[8] = {29, 33, 37, 41, 45, 49, 53, 57};
const int s_mat_col_a[8] = {30, 34, 38, 42, 46, 50, 54, 58};
const int s_mat_scale_x[2] = {59, 63};
const int s_mat_scale_y[2] = {60, 64};
const int s_mat_scale_z[2] = {61, 65};
const int s_mat_scale_w[2] = {62, 66};
const int s_mat_offset_x[2] = {67, 71};
const int s_mat_offset_y[2] = {68, 72};
const int s_mat_offset_z[2] = {69, 73};
const int s_mat_offset_w[2] = {70, 74};
const int s_tex_scrl_u[4] = {19, 21, 23, 25};
const int s_tex_scrl_v[4] = {20, 22, 24, 26};

// EmDrawContextState::m_material_animation_channel bits that replace a
// material colour or a texture scroll with the animated value.
const unsigned int s_mat_col_channel[8] = {0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x80};
const unsigned int s_tex_scrl_channel[4] = {0x10000, 0x20000, 0x40000, 0x80000};

// EMM parameter records: name, type (0 float, 1 int), a zero, the value,
// big-endian when swap is set.
__forceinline void swapBytes(unsigned short& v) { v = (unsigned short)((v >> 8) | (v << 8)); }
__forceinline void swapBytes(unsigned int& v) {
    v = (v >> 24) | ((v >> 8) & 0xff00) | ((v << 8) & 0xff0000) | (v << 24);
}
__forceinline void swapBytes(float& v) { swapBytes(reinterpret_cast<unsigned int&>(v)); }
__forceinline void swapBytes(int& v) { swapBytes(reinterpret_cast<unsigned int&>(v)); }

template <class T>
__forceinline void writeValue(void* file, T value, int swap) {
    if (swap) swapBytes(value);
    DWORD written;
    WriteFile(file, &value, sizeof(T), &written, nullptr);
}

__forceinline void writeName(void* file, int id) {
    DWORD written;
    WriteFile(file, g_shader_param_info[id].name, 0x20, &written, nullptr);
}

__forceinline void writeParam(void* file, int id, const float& value, int swap) {
    writeName(file, id);
    writeValue<unsigned short>(file, 0, swap);
    writeValue<unsigned short>(file, 0, swap);
    writeValue(file, value, swap);
}

__forceinline void writeParam(void* file, int id, const int& value, int swap) {
    writeName(file, id);
    writeValue<unsigned short>(file, 1, swap);
    writeValue<unsigned short>(file, 0, swap);
    writeValue(file, value, swap);
}

inline GE::DeviceBase* device(EmDrawContext* context) { return context->m_shader_context.m_device; }

// EmShaderContext getters, inlined.
__forceinline void getLightDiffuse(EmVector& v, const EmShaderContext& shader, int index) {
    if (static_cast<unsigned int>(index) <= 3) {
        v = shader.m_light_diffuse[index];
        return;
    }
    v.v = _mm_setr_ps(1.0f, 0.0f, 0.0f, 1.0f);
}

__forceinline void getLightSpecular(EmVector& v, const EmShaderContext& shader, int index) {
    if (static_cast<unsigned int>(index) <= 3) {
        v = shader.m_light_specular[index];
        return;
    }
    v.v = _mm_setr_ps(1.0f, 0.0f, 0.0f, 1.0f);
}

__forceinline EmVector premultiplied(const EmVector& c) {
    EmVector r;
    __m128 v = c.v;
    r.v = _mm_mul_ps(v, _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3)))));
    return r;
}

__forceinline void getHemiSphereCoeffA(EmVector& v, const EmShaderContext& shader) {
    if (shader.m_light_dirty & 1) {
        EmVector c;
        c.v = _mm_mul_ps(
            _mm_sub_ps(_mm_add_ps(premultiplied(shader.m_hemisphere_lower).v, premultiplied(shader.m_hemisphere_upper).v),
                       _mm_mul_ps(premultiplied(shader.m_hemisphere_middle).v, _mm_set1_ps(2.0f))),
            _mm_set1_ps(0.25f));
        c = EmVector(c.x, c.y, c.z, 1.0f);
        shader.m_hemisphere_coeff[0] = c;
        shader.m_light_dirty &= ~1;
    }
    v = shader.m_hemisphere_coeff[0];
}

__forceinline void getHemiSphereCoeffB(EmVector& v, const EmShaderContext& shader) {
    if (shader.m_light_dirty & 2) {
        EmVector c;
        c.v = _mm_mul_ps(_mm_sub_ps(premultiplied(shader.m_hemisphere_upper).v, premultiplied(shader.m_hemisphere_lower).v),
                         _mm_set1_ps(0.5f));
        c = EmVector(c.x, c.y, c.z, 1.0f);
        shader.m_hemisphere_coeff[1] = c;
        shader.m_light_dirty &= ~2;
    }
    v = shader.m_hemisphere_coeff[1];
}

__forceinline void getHemiSphereCoeffC(EmVector& v, const EmShaderContext& shader) {
    if (shader.m_light_dirty & 4) {
        EmVector c;
        c.v = _mm_mul_ps(
            _mm_add_ps(_mm_mul_ps(premultiplied(shader.m_hemisphere_middle).v, _mm_set1_ps(2.0f)),
                       _mm_add_ps(premultiplied(shader.m_hemisphere_lower).v, premultiplied(shader.m_hemisphere_upper).v)),
            _mm_set1_ps(0.25f));
        c = EmVector(c.x, c.y, c.z, 1.0f);
        shader.m_hemisphere_coeff[2] = c;
        shader.m_light_dirty &= ~4;
    }
    v = shader.m_hemisphere_coeff[2];
}

}  // namespace

// Material colour under one light: light 0 takes the material colour, the
// others only the light's (sub_1800727f0, sub_1800727b0).
void LightMaterialColor(float* out, const EmVector& light, const float* material) {
    out[0] = light.x * material[0] * light.w;
    out[1] = light.y * material[1] * light.w;
    out[2] = light.z * material[2] * light.w;
    out[3] = 1.0f;
}

void LightColor(float* out, const EmVector& light, const float*) {
    out[0] = light.x * light.w;
    out[1] = light.y * light.w;
    out[2] = light.z * light.w;
    out[3] = 1.0f;
}

namespace {
typedef void (*LightColorFunc)(float* out, const EmVector& light, const float* material);
const LightColorFunc s_light_color[4] = {LightMaterialColor, LightColor, LightColor, LightColor};  // dat_18034e578
}  // namespace

// IEmShaderDriverParam ------------------------------------------------------------

__forceinline IEmShaderDriverParam::~IEmShaderDriverParam() {
    unsigned int handle = m_handle;
    EmShaderDriverMemoryPool* pool = EmShaderDriverMemoryPool::m_pInstance;
    GE::EngineLock lock;
    pool->m_pool.Remove(handle);
}

// Shared parts of the parameter accessors.
#define EM_PARAM_COPY_OUT(n)                                     \
    {                                                            \
        for (int i = 0; i < count; ++i) *values++ = m_values[i]; \
        return 1;                                                \
    }
#define EM_PARAM_COPY_IN(n)                                      \
    {                                                            \
        for (int i = 0; i < count; ++i) m_values[i] = *values++; \
        return 1;                                                \
    }
#define EM_PARAM_GET(param, n)    \
    if (id == (param)) {          \
        *values = m_values[n];    \
        return 1;                 \
    }
#define EM_PARAM_SET(param, n)    \
    if (id == (param)) {          \
        m_values[n] = *values;    \
        return 1;                 \
    }

#define EM_PARAM_BASE_BEGIN(Name)                                                  \
    class __declspec(novtable) Name : public IEmShaderDriverParam {                \
    public:                                                                        \
        __forceinline ~Name() {}                                                   \
        virtual int GetParameter(EmShaderParamId id, float* values, int count);    \
        virtual int SetParameter(EmShaderParamId id, const float* values, int count); \
        virtual int Save(void* file, int swap);

// Light colours: MatDif0-3, MatSpc0-3 ----------------------------------------------

EM_PARAM_BASE_BEGIN(EmShaderDriverParamMatDifBase)
    EmShaderDriverParamMatDifBase(unsigned int handle, int index) : IEmShaderDriverParam(handle) {
        m_values[0] = m_values[1] = m_values[2] = m_values[3] = 1.0f;
        m_index = index;
    }
    float m_values[4];  // 0x18  MatDifR, G, B, Scale
    int m_index;        // 0x28  light
};

int EmShaderDriverParamMatDifBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_MAT_DIF) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(0, 0)
    EM_PARAM_GET(1, 1)
    EM_PARAM_GET(2, 2)
    EM_PARAM_GET(3, 3)
    return 0;
}

int EmShaderDriverParamMatDifBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_MAT_DIF) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(0, 0)
    EM_PARAM_SET(1, 1)
    EM_PARAM_SET(2, 2)
    EM_PARAM_SET(3, 3)
    return 0;
}

int EmShaderDriverParamMatDifBase::Save(void* file, int swap) {
    int count = (int)g_shader_driver_vs_info[VS_MAT_DIF + m_index].count;
    for (int i = 0; i < count; ++i) writeParam(file, 0 + i, m_values[i], swap);
    return count;
}

EM_PARAM_BASE_BEGIN(EmShaderDriverParamMatSpcBase)
    EmShaderDriverParamMatSpcBase(unsigned int handle, int index) : IEmShaderDriverParam(handle) {
        m_values[0] = m_values[1] = m_values[2] = m_values[3] = 1.0f;
        m_index = index;
    }
    float m_values[4];  // 0x18  MatSpcR, G, B
    int m_index;        // 0x28  light
};

int EmShaderDriverParamMatSpcBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_MAT_SPC) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(4, 0)
    EM_PARAM_GET(5, 1)
    EM_PARAM_GET(6, 2)
    return 0;
}

int EmShaderDriverParamMatSpcBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_MAT_SPC) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(4, 0)
    EM_PARAM_SET(5, 1)
    EM_PARAM_SET(6, 2)
    return 0;
}

int EmShaderDriverParamMatSpcBase::Save(void* file, int swap) {
    int count = (int)g_shader_driver_vs_info[VS_MAT_SPC + m_index].count;
    for (int i = 0; i < count; ++i) writeParam(file, 4 + i, m_values[i], swap);
    return count;
}

#define EM_LIGHT_COLOR_DRIVER(Name, Base, getLight, SetConstant, reg)                         \
    class Name : public Base {                                                                \
    public:                                                                                   \
        Name(unsigned int handle, int index) : Base(handle, index) {}                         \
        virtual ~Name() {}                                                                    \
        virtual void Apply(EmDrawContext* context);                                           \
    };                                                                                        \
    void Name::Apply(EmDrawContext* context) {                                                \
        EmVector light;                                                                       \
        getLight(light, context->m_shader_context, m_index);                                  \
        float color[4];                                                                       \
        s_light_color[m_index](color, light, m_values);                                       \
        device(context)->SetConstant(reg, color, 1);                                          \
    }

EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif0_VS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetVertexShaderConstantFloat, 0x3b)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif1_VS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetVertexShaderConstantFloat, 0x3e)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif2_VS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetVertexShaderConstantFloat, 0x41)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif3_VS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetVertexShaderConstantFloat, 0x44)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc0_VS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetVertexShaderConstantFloat, 0x3c)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc1_VS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetVertexShaderConstantFloat, 0x3f)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc2_VS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetVertexShaderConstantFloat, 0x42)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc3_VS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetVertexShaderConstantFloat, 0x45)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif0_PS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetPixelShaderConstantFloat, 0x16)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif1_PS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetPixelShaderConstantFloat, 0x19)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif2_PS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetPixelShaderConstantFloat, 0x1c)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatDif3_PS, EmShaderDriverParamMatDifBase, getLightDiffuse, SetPixelShaderConstantFloat, 0x1f)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc0_PS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetPixelShaderConstantFloat, 0x17)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc1_PS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetPixelShaderConstantFloat, 0x1a)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc2_PS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetPixelShaderConstantFloat, 0x1d)
EM_LIGHT_COLOR_DRIVER(EmShaderDriverParamMatSpc3_PS, EmShaderDriverParamMatSpcBase, getLightSpecular, SetPixelShaderConstantFloat, 0x20)

// Ambient: MatAmbUni, MatAmb ---------------------------------------------------------

EM_PARAM_BASE_BEGIN(EmShaderDriverParamMatAmbBase)
    explicit EmShaderDriverParamMatAmbBase(unsigned int handle) : IEmShaderDriverParam(handle) {
        m_values[0] = m_values[1] = m_values[2] = m_values[3] = 1.0f;
    }
    float m_values[4];  // 0x18  MatAmbR, G, B, Scale
};

int EmShaderDriverParamMatAmbBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_MAT_AMB) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(7, 0)
    EM_PARAM_GET(8, 1)
    EM_PARAM_GET(9, 2)
    EM_PARAM_GET(10, 3)
    return 0;
}

int EmShaderDriverParamMatAmbBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_MAT_AMB) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(7, 0)
    EM_PARAM_SET(8, 1)
    EM_PARAM_SET(9, 2)
    EM_PARAM_SET(10, 3)
    return 0;
}

int EmShaderDriverParamMatAmbBase::Save(void* file, int swap) {
    for (int i = 0; i < 4; ++i) writeParam(file, 7 + i, m_values[i], swap);
    return 4;
}

#define EM_SIMPLE_DRIVER_CLASS(Name, Base)                 \
    class Name : public Base {                             \
    public:                                                \
        explicit Name(unsigned int handle) : Base(handle) {} \
        virtual ~Name() {}                                 \
        virtual void Apply(EmDrawContext* context);        \
    };

#define EM_MAT_AMB_UNI_DRIVER(Name, SetConstant, reg)                                                \
    EM_SIMPLE_DRIVER_CLASS(Name, EmShaderDriverParamMatAmbBase)                                      \
    void Name::Apply(EmDrawContext* context) {                                                       \
        EmVector middle = context->m_shader_context.m_hemisphere_middle;                             \
        EmVector color;                                                                              \
        color.x = middle.x * m_values[0] * middle.w;                                                 \
        color.y = middle.y * m_values[1] * middle.w;                                                 \
        color.z = middle.z * m_values[2] * middle.w;                                                 \
        color.w = 1.0f;                                                                              \
        device(context)->SetConstant(reg, &color.x, 1);                                              \
    }

#define EM_MAT_AMB_DRIVER(Name, SetConstant, reg)                                                    \
    EM_SIMPLE_DRIVER_CLASS(Name, EmShaderDriverParamMatAmbBase)                                      \
    void Name::Apply(EmDrawContext* context) {                                                       \
        const EmShaderContext& shader = context->m_shader_context;                                   \
        EmVector a, b, c;                                                                            \
        getHemiSphereCoeffA(a, shader);                                                              \
        getHemiSphereCoeffB(b, shader);                                                              \
        getHemiSphereCoeffC(c, shader);                                                              \
        EmVector color;                                                                              \
        color.x = a.x * m_values[0];                                                                 \
        color.y = a.y * m_values[1];                                                                 \
        color.z = a.z * m_values[2];                                                                 \
        color.w = 1.0f;                                                                              \
        device(context)->SetConstant(reg, &color.x, 1);                                              \
        color.x = b.x * m_values[0];                                                                 \
        color.y = b.y * m_values[1];                                                                 \
        color.z = b.z * m_values[2];                                                                 \
        color.w = 1.0f;                                                                              \
        device(context)->SetConstant(reg + 1, &color.x, 1);                                          \
        color.x = c.x * m_values[0];                                                                 \
        color.y = c.y * m_values[1];                                                                 \
        color.z = c.z * m_values[2];                                                                 \
        color.w = 1.0f;                                                                              \
        device(context)->SetConstant(reg + 2, &color.x, 1);                                          \
    }

EM_MAT_AMB_UNI_DRIVER(EmShaderDriverParamMatAmbUni_VS, SetVertexShaderConstantFloat, 0x35)
EM_MAT_AMB_DRIVER(EmShaderDriverParamMatAmb_VS, SetVertexShaderConstantFloat, 0x37)
EM_MAT_AMB_UNI_DRIVER(EmShaderDriverParamMatAmbUni_PS, SetPixelShaderConstantFloat, 0x10)
EM_MAT_AMB_DRIVER(EmShaderDriverParamMatAmb_PS, SetPixelShaderConstantFloat, 0x12)

// Drivers that upload their values as they are ---------------------------------------

#define EM_FIXED_PARAM_BASE(Name, n, first, all, ...)  /* all: the saved count, the driver table's */                                               \
    EM_PARAM_BASE_BEGIN(Name)                                                                       \
        explicit Name(unsigned int handle) : IEmShaderDriverParam(handle) {                         \
            const float init[] = {__VA_ARGS__};                                                     \
            for (int i = 0; i < (int)(sizeof(init) / sizeof(init[0])); ++i) m_values[i] = init[i];  \
        }                                                                                           \
        float m_values[n];                                                                          \
    };                                                                                              \
    int Name::Save(void* file, int swap) {                                                          \
        for (int i = 0; i < (all); ++i) writeParam(file, (first) + i, m_values[i], swap);           \
        return all;                                                                                   \
    }

#define EM_SIMPLE_APPLY(Name, SetConstant, reg) \
    void Name::Apply(EmDrawContext* context) { device(context)->SetConstant(reg, m_values, 1); }

// Spc: SpcCoeff, SpcPower. Rim_VS uses the same class, so it sets the specular
// parameters (GUESS: a copy and paste slip in the game).
EM_FIXED_PARAM_BASE(EmShaderDriverParamSpcBase, 2, 11, 2, 1.0f, 8.0f)
int EmShaderDriverParamSpcBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(11, 0)
    EM_PARAM_GET(12, 1)
    return 0;
}
int EmShaderDriverParamSpcBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(11, 0)
    EM_PARAM_SET(12, 1)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamRimBase, 2, 13, 2, 0.0f, 8.0f)
int EmShaderDriverParamRimBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(13, 0)
    EM_PARAM_GET(14, 1)
    return 0;
}
int EmShaderDriverParamRimBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(13, 0)
    EM_PARAM_SET(14, 1)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamSssBase, 4, 15, 4, 1.0f, 0.5f, 0.5f, 0.5f)
int EmShaderDriverParamSssBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_SSS) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(15, 0)
    EM_PARAM_GET(16, 1)
    EM_PARAM_GET(17, 2)
    EM_PARAM_GET(18, 3)
    return 0;
}
int EmShaderDriverParamSssBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_SSS) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(15, 0)
    EM_PARAM_SET(16, 1)
    EM_PARAM_SET(17, 2)
    EM_PARAM_SET(18, 3)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamReflectionBase, 4, 0x4f, 3, 1.0f, 0.0f, 1.0f, 0.0f)
int EmShaderDriverParamReflectionBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(0x4f, 0)
    EM_PARAM_GET(0x50, 1)
    EM_PARAM_GET(0x51, 2)
    return 0;
}
int EmShaderDriverParamReflectionBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(0x4f, 0)
    EM_PARAM_SET(0x50, 1)
    EM_PARAM_SET(0x51, 2)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamFadeBase, 4, 0x52, 2, 0.0f, 0.0f, 0.0f, 0.0f)
int EmShaderDriverParamFadeBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(0x52, 0)
    EM_PARAM_GET(0x53, 1)
    return 0;
}
int EmShaderDriverParamFadeBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(0x52, 0)
    EM_PARAM_SET(0x53, 1)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamIncdBase, 4, 0x54, 2, 8.0f, 1.0f, 8.0f, 0.0f)
int EmShaderDriverParamIncdBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(0x54, 0)
    EM_PARAM_GET(0x55, 1)
    EM_PARAM_GET(0x56, 2)
    return 0;
}
int EmShaderDriverParamIncdBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(0x54, 0)
    EM_PARAM_SET(0x55, 1)
    EM_PARAM_SET(0x56, 2)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamGradBase, 4, 0x57, 3, 0.0f, 0.0f, 0.0f, 0.0f)
int EmShaderDriverParamGradBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(0x57, 0)
    EM_PARAM_GET(0x58, 1)
    return 0;
}
int EmShaderDriverParamGradBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(0x57, 0)
    EM_PARAM_SET(0x58, 1)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamGlareColBase, 4, 0x59, 4, 1.0f, 1.0f, 1.0f, 1.0f)
int EmShaderDriverParamGlareColBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_GLARE_COL) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(0x59, 0)
    EM_PARAM_GET(0x5a, 1)
    EM_PARAM_GET(0x5b, 2)
    EM_PARAM_GET(0x5c, 3)
    return 0;
}
int EmShaderDriverParamGlareColBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_GLARE_COL) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(0x59, 0)
    EM_PARAM_SET(0x5a, 1)
    EM_PARAM_SET(0x5b, 2)
    EM_PARAM_SET(0x5c, 3)
    return 0;
}

EM_FIXED_PARAM_BASE(EmShaderDriverParamBrushBase, 4, 0x5d, 4, 2.0f, 1.0f, 2.6f, 1.5f)
int EmShaderDriverParamBrushBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_BRUSH) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(0x5d, 0)
    EM_PARAM_GET(0x5e, 1)
    EM_PARAM_GET(0x5f, 2)
    EM_PARAM_GET(0x60, 3)
    return 0;
}
int EmShaderDriverParamBrushBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_BRUSH) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(0x5d, 0)
    EM_PARAM_SET(0x5e, 1)
    EM_PARAM_SET(0x5f, 2)
    EM_PARAM_SET(0x60, 3)
    return 0;
}

// Edge: EdgeR, G, B, Scale, Offset. The colour starts premultiplied by the scale.
EM_PARAM_BASE_BEGIN(EmShaderDriverParamEdgeBase)
    explicit EmShaderDriverParamEdgeBase(unsigned int handle) : IEmShaderDriverParam(handle) {
        m_values[0] = m_values[1] = m_values[2] = m_values[3] = m_values[4] = 1.0f;
        m_values[0] *= m_values[3];
        m_values[1] *= m_values[3];
        m_values[2] *= m_values[3];
    }
    float m_values[5];  // 0x18
};
int EmShaderDriverParamEdgeBase::Save(void* file, int swap) {
    for (int i = 0; i < 5; ++i) writeParam(file, 0x61 + i, m_values[i], swap);
    return 5;
}
int EmShaderDriverParamEdgeBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_EDGE) EM_PARAM_COPY_OUT(5)
    EM_PARAM_GET(0x61, 0)
    EM_PARAM_GET(0x62, 1)
    EM_PARAM_GET(0x63, 2)
    EM_PARAM_GET(0x64, 3)
    EM_PARAM_GET(0x65, 4)
    return 0;
}
int EmShaderDriverParamEdgeBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_EDGE) EM_PARAM_COPY_IN(5)
    EM_PARAM_SET(0x61, 0)
    EM_PARAM_SET(0x62, 1)
    EM_PARAM_SET(0x63, 2)
    EM_PARAM_SET(0x64, 3)
    EM_PARAM_SET(0x65, 4)
    return 0;
}

#define EM_SIMPLE_DRIVER(Name, Base, SetConstant, reg) \
    EM_SIMPLE_DRIVER_CLASS(Name, Base)                  \
    EM_SIMPLE_APPLY(Name, SetConstant, reg)

EM_SIMPLE_DRIVER(EmShaderDriverParamSpc_VS, EmShaderDriverParamSpcBase, SetVertexShaderConstantFloat, 0x47)
EM_SIMPLE_DRIVER(EmShaderDriverParamRim_VS, EmShaderDriverParamSpcBase, SetVertexShaderConstantFloat, 0x48)
EM_SIMPLE_DRIVER(EmShaderDriverParamReflection_VS, EmShaderDriverParamReflectionBase, SetVertexShaderConstantFloat, 0x5f)
EM_SIMPLE_DRIVER(EmShaderDriverParamFade_VS, EmShaderDriverParamFadeBase, SetVertexShaderConstantFloat, 0x5a)
EM_SIMPLE_DRIVER(EmShaderDriverParamIncd_VS, EmShaderDriverParamIncdBase, SetVertexShaderConstantFloat, 0x5b)
EM_SIMPLE_DRIVER(EmShaderDriverParamGrad_VS, EmShaderDriverParamGradBase, SetVertexShaderConstantFloat, 0x5c)
EM_SIMPLE_DRIVER(EmShaderDriverParamGlareCol_VS, EmShaderDriverParamGlareColBase, SetVertexShaderConstantFloat, 0x5e)
EM_SIMPLE_DRIVER(EmShaderDriverParamSpc_PS, EmShaderDriverParamSpcBase, SetPixelShaderConstantFloat, 0x22)
EM_SIMPLE_DRIVER(EmShaderDriverParamRim_PS, EmShaderDriverParamRimBase, SetPixelShaderConstantFloat, 0x23)
EM_SIMPLE_DRIVER(EmShaderDriverParamReflection_PS, EmShaderDriverParamReflectionBase, SetPixelShaderConstantFloat, 0x3a)
EM_SIMPLE_DRIVER(EmShaderDriverParamFade_PS, EmShaderDriverParamFadeBase, SetPixelShaderConstantFloat, 0x35)
EM_SIMPLE_DRIVER(EmShaderDriverParamIncd_PS, EmShaderDriverParamIncdBase, SetPixelShaderConstantFloat, 0x36)
EM_SIMPLE_DRIVER(EmShaderDriverParamGrad_PS, EmShaderDriverParamGradBase, SetPixelShaderConstantFloat, 0x37)
EM_SIMPLE_DRIVER(EmShaderDriverParamGlareCol_PS, EmShaderDriverParamGlareColBase, SetPixelShaderConstantFloat, 0x39)

// SSS: scaled by the colour of light 0.
#define EM_SSS_DRIVER(Name, SetConstant, reg)                                \
    EM_SIMPLE_DRIVER_CLASS(Name, EmShaderDriverParamSssBase)                 \
    void Name::Apply(EmDrawContext* context) {                               \
        EmVector light = context->m_shader_context.m_light_diffuse[0];       \
        EmVector color;                                                      \
        color.x = light.x * m_values[0];                                     \
        color.y = light.y * m_values[1];                                     \
        color.z = light.z * m_values[2];                                     \
        color.w = m_values[3];                                               \
        device(context)->SetConstant(reg, &color.x, 1);                      \
    }

EM_SSS_DRIVER(EmShaderDriverParamSSS_VS, SetVertexShaderConstantFloat, 0x49)
EM_SSS_DRIVER(EmShaderDriverParamSSS_PS, SetPixelShaderConstantFloat, 0x24)

// Brush: blended towards the scene's brush colour.
#define EM_BRUSH_DRIVER(Name, SetConstant, reg)                                                     \
    EM_SIMPLE_DRIVER_CLASS(Name, EmShaderDriverParamBrushBase)                                      \
    void Name::Apply(EmDrawContext* context) {                                                      \
        const EmShaderContext& shader = context->m_shader_context;                                  \
        EmVector color = shader.m_brush_color;                                                      \
        if (shader.m_brush_type == 0) {                                                             \
            device(context)->SetConstant(reg, m_values, 1);                                         \
        } else {                                                                                    \
            EmVector v(m_values[0], m_values[1], m_values[2], m_values[3]);                         \
            v.v = _mm_add_ps(v.v, _mm_mul_ps(_mm_sub_ps(color.v, v.v), _mm_set1_ps(shader.m_brush_param))); \
            device(context)->SetConstant(reg, &v.x, 1);                                             \
        }                                                                                           \
    }

EM_BRUSH_DRIVER(EmShaderDriverParamBrush_VS, SetVertexShaderConstantFloat, 0x60)
EM_BRUSH_DRIVER(EmShaderDriverParamBrush_PS, SetPixelShaderConstantFloat, 0x3b)

// Edge: blended towards the scene's edge colour, w is EdgeOffset.
#define EM_EDGE_DRIVER(Name, SetConstant, reg)                                                       \
    EM_SIMPLE_DRIVER_CLASS(Name, EmShaderDriverParamEdgeBase)                                        \
    void Name::Apply(EmDrawContext* context) {                                                       \
        const EmShaderContext& shader = context->m_shader_context;                                   \
        EmVector color = shader.m_edge_color;                                                        \
        EmVector v;                                                                                  \
        if (shader.m_edge_type == 0) {                                                               \
            v.x = m_values[0];                                                                       \
            v.y = m_values[1];                                                                       \
            v.z = m_values[2];                                                                       \
            v.w = m_values[4];                                                                       \
        } else {                                                                                     \
            EmVector r(m_values[0], m_values[1], m_values[2], 0.0f);                                 \
            color.v = _mm_mul_ps(_mm_set1_ps(color.w), color.v);                                     \
            r.v = _mm_add_ps(r.v, _mm_mul_ps(_mm_sub_ps(color.v, r.v),                               \
                                             _mm_set1_ps(shader.m_edge_width)));                     \
            v.x = r.x;                                                                               \
            v.y = r.y;                                                                               \
            v.w = m_values[4];                                                                       \
            v.z = r.z;                                                                               \
        }                                                                                            \
        device(context)->SetConstant(reg, &v.x, 1);                                                  \
    }

EM_EDGE_DRIVER(EmShaderDriverParamEdge_VS, SetVertexShaderConstantFloat, 0x61)
EM_EDGE_DRIVER(EmShaderDriverParamEdge_PS, SetPixelShaderConstantFloat, 0x3c)

// Indexed drivers: TexScrl0-3, MatCol0-7, MatScale0-1, MatOffset0-1 -----------------

EM_PARAM_BASE_BEGIN(EmShaderDriverParamTexScrlBase)
    EmShaderDriverParamTexScrlBase(unsigned int handle, int index) : IEmShaderDriverParam(handle) {
        m_index = index;
        m_values[0] = 0.0f;
        const EmShaderParamInfo& info = g_shader_param_info[s_tex_scrl_v[m_index]];
        m_values[1] = (float)info.def * info.scale;
        m_values[2] = 0.0f;
        m_values[3] = 0.0f;
    }
    int m_index;        // 0x18
    float m_values[4];  // 0x1c  TexScrlU, V
};

int EmShaderDriverParamTexScrlBase::GetParameter(EmShaderParamId id, float* values, int) {
    EM_PARAM_GET(s_tex_scrl_u[m_index], 0)
    EM_PARAM_GET(s_tex_scrl_v[m_index], 1)
    return 0;
}

int EmShaderDriverParamTexScrlBase::SetParameter(EmShaderParamId id, const float* values, int) {
    EM_PARAM_SET(s_tex_scrl_u[m_index], 0)
    EM_PARAM_SET(s_tex_scrl_v[m_index], 1)
    return 0;
}

int EmShaderDriverParamTexScrlBase::Save(void* file, int swap) {
    int count = (int)g_shader_driver_vs_info[VS_TEX_SCRL + m_index].count;
    for (int i = 0; i < count; ++i) writeParam(file, s_tex_scrl_u[m_index] + i, m_values[i], swap);
    return count;
}

EM_PARAM_BASE_BEGIN(EmShaderDriverParamMatColBase)
    EmShaderDriverParamMatColBase(unsigned int handle, int index) : IEmShaderDriverParam(handle) {
        m_index = index;
        m_values[0] = m_values[1] = m_values[2] = m_values[3] = 1.0f;
    }
    int m_index;        // 0x18
    float m_values[4];  // 0x1c  MatColR, G, B, A
};

int EmShaderDriverParamMatColBase::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_MAT_COL + m_index) EM_PARAM_COPY_OUT(4)
    EM_PARAM_GET(s_mat_col_r[m_index], 0)
    EM_PARAM_GET(s_mat_col_g[m_index], 1)
    EM_PARAM_GET(s_mat_col_b[m_index], 2)
    EM_PARAM_GET(s_mat_col_a[m_index], 3)
    return 0;
}

int EmShaderDriverParamMatColBase::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_MAT_COL + m_index) EM_PARAM_COPY_IN(4)
    EM_PARAM_SET(s_mat_col_r[m_index], 0)
    EM_PARAM_SET(s_mat_col_g[m_index], 1)
    EM_PARAM_SET(s_mat_col_b[m_index], 2)
    EM_PARAM_SET(s_mat_col_a[m_index], 3)
    return 0;
}

int EmShaderDriverParamMatColBase::Save(void* file, int swap) {
    int count = (int)g_shader_driver_vs_info[VS_MAT_COL + m_index].count;
    for (int i = 0; i < count; ++i) writeParam(file, s_mat_col_r[m_index] + i, m_values[i], swap);
    return count;
}

#define EM_VECTOR_PARAM_BASE(Name, all, ids_x, ids_y, ids_z, ids_w, first, init)                       \
    EM_PARAM_BASE_BEGIN(Name)                                                                          \
        Name(unsigned int handle, int index) : IEmShaderDriverParam(handle) {                          \
            m_values[0] = m_values[1] = m_values[2] = 0.0f;                                            \
            m_values[0] = m_values[1] = m_values[2] = init;                                            \
            m_values[3] = 1.0f;                                                                        \
            m_index = index;                                                                           \
        }                                                                                              \
        float m_values[4]; /* 0x18 */                                                                  \
        int m_index;       /* 0x28 */                                                                  \
    };                                                                                                 \
    int Name::GetParameter(EmShaderParamId id, float* values, int count) {                             \
        if (id == (all) + m_index) EM_PARAM_COPY_OUT(4)                                                \
        EM_PARAM_GET(ids_x[m_index], 0)                                                                \
        EM_PARAM_GET(ids_y[m_index], 1)                                                                \
        EM_PARAM_GET(ids_z[m_index], 2)                                                                \
        EM_PARAM_GET(ids_w[m_index], 3)                                                                \
        return 0;                                                                                      \
    }                                                                                                  \
    int Name::SetParameter(EmShaderParamId id, const float* values, int count) {                       \
        if (id == (all) + m_index) EM_PARAM_COPY_IN(4)                                                 \
        EM_PARAM_SET(ids_x[m_index], 0)                                                                \
        EM_PARAM_SET(ids_y[m_index], 1)                                                                \
        EM_PARAM_SET(ids_z[m_index], 2)                                                                \
        EM_PARAM_SET(ids_w[m_index], 3)                                                                \
        return 0;                                                                                      \
    }                                                                                                  \
    int Name::Save(void* file, int swap) {                                                             \
        int count = (int)g_shader_driver_vs_info[(first) + m_index].count;                             \
        for (int i = 0; i < count; ++i) writeParam(file, ids_x[m_index] + i, m_values[i], swap);       \
        return count;                                                                                  \
    }

EM_VECTOR_PARAM_BASE(EmShaderDriverParamMatScaleBase, PARAM_ALL_MAT_SCALE, s_mat_scale_x, s_mat_scale_y, s_mat_scale_z,
                     s_mat_scale_w, VS_MAT_SCALE, 1.0f)
EM_VECTOR_PARAM_BASE(EmShaderDriverParamMatOffsetBase, PARAM_ALL_MAT_OFFSET, s_mat_offset_x, s_mat_offset_y,
                     s_mat_offset_z, s_mat_offset_w, VS_MAT_OFFSET, 0.0f)

#define EM_INDEXED_DRIVER_CLASS(Name, Base)                                  \
    class Name : public Base {                                               \
    public:                                                                  \
        Name(unsigned int handle, int index) : Base(handle, index) {}        \
        virtual ~Name() {}                                                   \
        virtual void Apply(EmDrawContext* context);                          \
    };

// Material colours and texture scrolls, replaced by the animated values when
// their channel is on.
#define EM_ANIMATED_DRIVER(Name, Base, channels, table, SetConstant, reg)                          \
    EM_INDEXED_DRIVER_CLASS(Name, Base)                                                             \
    void Name::Apply(EmDrawContext* context) {                                                      \
        const EmShaderContext& shader = context->m_shader_context;                                  \
        const float* values;                                                                        \
        EmVector v;                                                                                 \
        if (context->m_state.m_material_animation_channel & channels[m_index]) {                    \
            if (static_cast<unsigned int>(m_index) <= 3)                                            \
                v = reinterpret_cast<const EmVector&>(shader.table[m_index]);                       \
            values = &v.x;                                                                          \
        } else {                                                                                    \
            values = m_values;                                                                      \
        }                                                                                           \
        shader.m_device->SetConstant(reg, values, 1);                                               \
    }

#define EM_TEX_SCRL_DRIVER(Name, SetConstant, reg) \
    EM_ANIMATED_DRIVER(Name, EmShaderDriverParamTexScrlBase, s_tex_scrl_channel, m_material_anim_uv, SetConstant, reg)
#define EM_MAT_COL_DRIVER(Name, SetConstant, reg)                                                                  \
    EM_ANIMATED_DRIVER(Name, EmShaderDriverParamMatColBase, s_mat_col_channel, m_material_anim_color, SetConstant, \
                       reg)

EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl0_VS, SetVertexShaderConstantFloat, 0x4a)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl1_VS, SetVertexShaderConstantFloat, 0x4b)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl2_VS, SetVertexShaderConstantFloat, 0x4c)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl3_VS, SetVertexShaderConstantFloat, 0x4d)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol0_VS, SetVertexShaderConstantFloat, 0x4e)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol1_VS, SetVertexShaderConstantFloat, 0x4f)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol2_VS, SetVertexShaderConstantFloat, 0x50)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol3_VS, SetVertexShaderConstantFloat, 0x51)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol4_VS, SetVertexShaderConstantFloat, 0x52)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol5_VS, SetVertexShaderConstantFloat, 0x53)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol6_VS, SetVertexShaderConstantFloat, 0x54)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol7_VS, SetVertexShaderConstantFloat, 0x55)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl0_PS, SetPixelShaderConstantFloat, 0x25)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl1_PS, SetPixelShaderConstantFloat, 0x26)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl2_PS, SetPixelShaderConstantFloat, 0x27)
EM_TEX_SCRL_DRIVER(EmShaderDriverParamTexScrl3_PS, SetPixelShaderConstantFloat, 0x28)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol0_PS, SetPixelShaderConstantFloat, 0x29)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol1_PS, SetPixelShaderConstantFloat, 0x2a)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol2_PS, SetPixelShaderConstantFloat, 0x2b)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol3_PS, SetPixelShaderConstantFloat, 0x2c)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol4_PS, SetPixelShaderConstantFloat, 0x2d)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol5_PS, SetPixelShaderConstantFloat, 0x2e)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol6_PS, SetPixelShaderConstantFloat, 0x2f)
EM_MAT_COL_DRIVER(EmShaderDriverParamMatCol7_PS, SetPixelShaderConstantFloat, 0x30)

#define EM_INDEXED_SIMPLE_DRIVER(Name, Base, SetConstant, reg) \
    EM_INDEXED_DRIVER_CLASS(Name, Base)                         \
    EM_SIMPLE_APPLY(Name, SetConstant, reg)

EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatScale0_VS, EmShaderDriverParamMatScaleBase, SetVertexShaderConstantFloat, 0x56)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatScale1_VS, EmShaderDriverParamMatScaleBase, SetVertexShaderConstantFloat, 0x57)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatOffset0_VS, EmShaderDriverParamMatOffsetBase, SetVertexShaderConstantFloat, 0x58)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatOffset1_VS, EmShaderDriverParamMatOffsetBase, SetVertexShaderConstantFloat, 0x59)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatScale0_PS, EmShaderDriverParamMatScaleBase, SetPixelShaderConstantFloat, 0x31)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatScale1_PS, EmShaderDriverParamMatScaleBase, SetPixelShaderConstantFloat, 0x32)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatOffset0_PS, EmShaderDriverParamMatOffsetBase, SetPixelShaderConstantFloat, 0x33)
EM_INDEXED_SIMPLE_DRIVER(EmShaderDriverParamMatOffset1_PS, EmShaderDriverParamMatOffsetBase, SetPixelShaderConstantFloat, 0x34)

// VsFlag: four integer switches (VsFlag0-3), uploaded as bools ----------------------

class EmShaderDriverParamVsFlag : public IEmShaderDriverParam {
public:
    explicit EmShaderDriverParamVsFlag(unsigned int handle) : IEmShaderDriverParam(handle) {
        m_flags[0] = m_flags[1] = m_flags[2] = m_flags[3] = 0;
    }
    virtual ~EmShaderDriverParamVsFlag() {}
    virtual int GetParameter(EmShaderParamId id, float* values, int count);
    virtual int SetParameter(EmShaderParamId id, const float* values, int count);
    virtual int Save(void* file, int swap);
    virtual void Apply(EmDrawContext* context);

    int m_flags[4];  // 0x18
};

int EmShaderDriverParamVsFlag::GetParameter(EmShaderParamId id, float* values, int count) {
    if (id == PARAM_ALL_VS_FLAG) {
        for (int i = 0; i < count; ++i) *values++ = (float)m_flags[i];
        return 1;
    }
    if (id == 0x4b) { *values = (float)m_flags[0]; return 1; }
    if (id == 0x4c) { *values = (float)m_flags[1]; return 1; }
    if (id == 0x4d) { *values = (float)m_flags[2]; return 1; }
    if (id == 0x4e) { *values = (float)m_flags[3]; return 1; }
    return 0;
}

int EmShaderDriverParamVsFlag::SetParameter(EmShaderParamId id, const float* values, int count) {
    if (id == PARAM_ALL_VS_FLAG) {
        for (int i = 0; i < count; ++i) m_flags[i] = (int)*values++;
        return 1;
    }
    if (id == 0x4b) { m_flags[0] = (int)*values; return 1; }
    if (id == 0x4c) { m_flags[1] = (int)*values; return 1; }
    if (id == 0x4d) { m_flags[2] = (int)*values; return 1; }
    if (id == 0x4e) { m_flags[3] = (int)*values; return 1; }
    return 0;
}

int EmShaderDriverParamVsFlag::Save(void* file, int swap) {
    for (int i = 0; i < 4; ++i) writeParam(file, 0x4b + i, m_flags[i], swap);
    return 4;
}

void EmShaderDriverParamVsFlag::Apply(EmDrawContext* context) { device(context)->SetVertexShaderConstantBool(8, m_flags, 4); }

// Factories -----------------------------------------------------------------------

// EmShaderDriverMemoryPool has no Alloc of its own: the game calls
// EmGlobalDriverMemoryPool::Alloc on it, the two pools being the same code.
#define EM_PARAM_ALLOC()                                                                            \
    EmShaderDriverMemoryPool* pool = EmShaderDriverMemoryPool::m_pInstance;                          \
    IEmShaderDriverParam* driver = nullptr;                                                         \
    unsigned int handle = reinterpret_cast<EmGlobalDriverMemoryPool*>(pool)->Alloc();               \
    void* buffer = pool->m_pool.Find(handle);

IEmShaderDriverParam* EmShaderDriverChain::createDriverVsParam(EmShaderDriverVsId id) {
    EM_PARAM_ALLOC()
    switch (id) {
    case 0: driver = new (buffer) EmShaderDriverParamMatDif0_VS(handle, 0); break;
    case 1: driver = new (buffer) EmShaderDriverParamMatDif1_VS(handle, 1); break;
    case 2: driver = new (buffer) EmShaderDriverParamMatDif2_VS(handle, 2); break;
    case 3: driver = new (buffer) EmShaderDriverParamMatDif3_VS(handle, 3); break;
    case 4: driver = new (buffer) EmShaderDriverParamMatSpc0_VS(handle, 0); break;
    case 5: driver = new (buffer) EmShaderDriverParamMatSpc1_VS(handle, 1); break;
    case 6: driver = new (buffer) EmShaderDriverParamMatSpc2_VS(handle, 2); break;
    case 7: driver = new (buffer) EmShaderDriverParamMatSpc3_VS(handle, 3); break;
    case 8: driver = new (buffer) EmShaderDriverParamMatAmbUni_VS(handle); break;
    case 9: driver = new (buffer) EmShaderDriverParamMatAmb_VS(handle); break;
    case 10: driver = new (buffer) EmShaderDriverParamSpc_VS(handle); break;
    case 11: driver = new (buffer) EmShaderDriverParamRim_VS(handle); break;
    case 12: driver = new (buffer) EmShaderDriverParamSSS_VS(handle); break;
    case 13: driver = new (buffer) EmShaderDriverParamTexScrl0_VS(handle, 0); break;
    case 14: driver = new (buffer) EmShaderDriverParamTexScrl1_VS(handle, 1); break;
    case 15: driver = new (buffer) EmShaderDriverParamTexScrl2_VS(handle, 2); break;
    case 16: driver = new (buffer) EmShaderDriverParamTexScrl3_VS(handle, 3); break;
    case 17: driver = new (buffer) EmShaderDriverParamMatCol0_VS(handle, 0); break;
    case 18: driver = new (buffer) EmShaderDriverParamMatCol1_VS(handle, 1); break;
    case 19: driver = new (buffer) EmShaderDriverParamMatCol2_VS(handle, 2); break;
    case 20: driver = new (buffer) EmShaderDriverParamMatCol3_VS(handle, 3); break;
    case 21: driver = new (buffer) EmShaderDriverParamMatCol4_VS(handle, 4); break;
    case 22: driver = new (buffer) EmShaderDriverParamMatCol5_VS(handle, 5); break;
    case 23: driver = new (buffer) EmShaderDriverParamMatCol6_VS(handle, 6); break;
    case 24: driver = new (buffer) EmShaderDriverParamMatCol7_VS(handle, 7); break;
    case 25: driver = new (buffer) EmShaderDriverParamMatScale0_VS(handle, 0); break;
    case 26: driver = new (buffer) EmShaderDriverParamMatScale1_VS(handle, 1); break;
    case 27: driver = new (buffer) EmShaderDriverParamMatOffset0_VS(handle, 0); break;
    case 28: driver = new (buffer) EmShaderDriverParamMatOffset1_VS(handle, 1); break;
    case 29: driver = new (buffer) EmShaderDriverParamVsFlag(handle); break;
    case 30: driver = new (buffer) EmShaderDriverParamReflection_VS(handle); break;
    case 31: driver = new (buffer) EmShaderDriverParamFade_VS(handle); break;
    case 32: driver = new (buffer) EmShaderDriverParamIncd_VS(handle); break;
    case 33: driver = new (buffer) EmShaderDriverParamGrad_VS(handle); break;
    case 34: driver = new (buffer) EmShaderDriverParamGlareCol_VS(handle); break;
    case 35: driver = new (buffer) EmShaderDriverParamBrush_VS(handle); break;
    case 36: driver = new (buffer) EmShaderDriverParamEdge_VS(handle); break;
    }
    return driver;
}

IEmShaderDriverParam* EmShaderDriverChain::createDriverPsParam(EmShaderDriverPsId id) {
    EM_PARAM_ALLOC()
    switch (id) {
    case 0: driver = new (buffer) EmShaderDriverParamMatDif0_PS(handle, 0); break;
    case 1: driver = new (buffer) EmShaderDriverParamMatDif1_PS(handle, 1); break;
    case 2: driver = new (buffer) EmShaderDriverParamMatDif2_PS(handle, 2); break;
    case 3: driver = new (buffer) EmShaderDriverParamMatDif3_PS(handle, 3); break;
    case 4: driver = new (buffer) EmShaderDriverParamMatSpc0_PS(handle, 0); break;
    case 5: driver = new (buffer) EmShaderDriverParamMatSpc1_PS(handle, 1); break;
    case 6: driver = new (buffer) EmShaderDriverParamMatSpc2_PS(handle, 2); break;
    case 7: driver = new (buffer) EmShaderDriverParamMatSpc3_PS(handle, 3); break;
    case 8: driver = new (buffer) EmShaderDriverParamMatAmbUni_PS(handle); break;
    case 9: driver = new (buffer) EmShaderDriverParamMatAmb_PS(handle); break;
    case 10: driver = new (buffer) EmShaderDriverParamSpc_PS(handle); break;
    case 11: driver = new (buffer) EmShaderDriverParamRim_PS(handle); break;
    case 12: driver = new (buffer) EmShaderDriverParamSSS_PS(handle); break;
    case 13: driver = new (buffer) EmShaderDriverParamTexScrl0_PS(handle, 0); break;
    case 14: driver = new (buffer) EmShaderDriverParamTexScrl1_PS(handle, 1); break;
    case 15: driver = new (buffer) EmShaderDriverParamTexScrl2_PS(handle, 2); break;
    case 16: driver = new (buffer) EmShaderDriverParamTexScrl3_PS(handle, 3); break;
    case 17: driver = new (buffer) EmShaderDriverParamMatCol0_PS(handle, 0); break;
    case 18: driver = new (buffer) EmShaderDriverParamMatCol1_PS(handle, 1); break;
    case 19: driver = new (buffer) EmShaderDriverParamMatCol2_PS(handle, 2); break;
    case 20: driver = new (buffer) EmShaderDriverParamMatCol3_PS(handle, 3); break;
    case 21: driver = new (buffer) EmShaderDriverParamMatCol4_PS(handle, 4); break;
    case 22: driver = new (buffer) EmShaderDriverParamMatCol5_PS(handle, 5); break;
    case 23: driver = new (buffer) EmShaderDriverParamMatCol6_PS(handle, 6); break;
    case 24: driver = new (buffer) EmShaderDriverParamMatCol7_PS(handle, 7); break;
    case 25: driver = new (buffer) EmShaderDriverParamMatScale0_PS(handle, 0); break;
    case 26: driver = new (buffer) EmShaderDriverParamMatScale1_PS(handle, 1); break;
    case 27: driver = new (buffer) EmShaderDriverParamMatOffset0_PS(handle, 0); break;
    case 28: driver = new (buffer) EmShaderDriverParamMatOffset1_PS(handle, 1); break;
    case 29: driver = new (buffer) EmShaderDriverParamReflection_PS(handle); break;
    case 30: driver = new (buffer) EmShaderDriverParamFade_PS(handle); break;
    case 31: driver = new (buffer) EmShaderDriverParamIncd_PS(handle); break;
    case 32: driver = new (buffer) EmShaderDriverParamGrad_PS(handle); break;
    case 33: driver = new (buffer) EmShaderDriverParamGlareCol_PS(handle); break;
    case 34: driver = new (buffer) EmShaderDriverParamBrush_PS(handle); break;
    case 35: driver = new (buffer) EmShaderDriverParamEdge_PS(handle); break;
    }
    return driver;
}

}  // namespace Eva
}  // namespace XG
