#include <math.h>
#include "Eva/EmDrawContext.h"
#include "Eva/EmCanvasImpl.h"
#include "Eva/EmTexture.h"
#include "Eva/EmSampler.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmConstantBuffer.h"
#include "Eva/EmGenericBuffer.h"
#include "Eva/EmShaderDriver.h"
#include "Eva/EmMaterialContainerList.h"
#include "Eva/EmModel.h"
#include "Eva/EmCamera.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

EmDrawContextArray::EmDrawContextArray(unsigned int count) {
    m_data = XG_NEW_ALIGNED(16) EmDrawContext[count];
    m_count = count;
}

// Expanded in GetInstance (0x18001b7c0); on its own at 0x18001ae80.
inline EmDraw::EmDraw()
    : m_contexts(nullptr),
      m_width(0x500),
      m_height(0x2d0),
      m_reset_count(0),
      m_lost_count(0),
      m_flags(0),
      m_lost_device_callback(nullptr),
      m_reset_device_callback(nullptr),
      m_reset_device_arg(0) {}

EmDraw::~EmDraw() {}

void EmDraw::Initialize(const EmDrawDesc& desc) {
    m_contexts = reinterpret_cast<EmDrawContext**>(XG_NEW_ALIGNED(16) EmDrawContextArray(desc.context_num));
    for (unsigned int i = 0; i < desc.context_num; i++) {
        contextArray()->m_data[i].Create(i);
    }
    m_flags = desc.flags;
    EmCanvasMemoryPool::Initialize(desc.canvas_shift);
    EmTextureMemoryPool::Initialize(desc.texture_shift);
    EmSamplerMemoryPool::Initialize(desc.sampler_shift);
    EmVertexBufferMemoryPool::Initialize(desc.vertex_buffer_shift);
    EmIndexBufferMemoryPool::Initialize(desc.index_buffer_shift);
    EmConstantBufferMemoryPool::Initialize(desc.constant_buffer_shift);
    EmGenericBufferMemoryPool::Initialize(desc.generic_buffer_shift);
    EmShaderDriverMemoryPool::Initialize(desc.shader_driver_shift);
    EmGlobalDriverMemoryPool::Initialize(desc.global_driver_shift);
    EmMaterialContainerList::Initialize(desc.material_container_num);
}

void EmDraw::Finalize() {
    if (m_contexts) {
        CleanupResources();
        EmDrawContextArray* contexts = contextArray();
        for (unsigned int i = 0; i < contexts->m_count; i++) {
            contexts->m_data[i].Release();
        }
    }
    delete contextArray();
    m_contexts = nullptr;
    EmCanvasMemoryPool::Finalize();
    EmTextureMemoryPool::Finalize();
    EmSamplerMemoryPool::Finalize();
    EmVertexBufferMemoryPool::Finalize();
    EmIndexBufferMemoryPool::Finalize();
    EmConstantBufferMemoryPool::Finalize();
    EmGenericBufferMemoryPool::Finalize();
    EmShaderDriverMemoryPool::Finalize();
    EmGlobalDriverMemoryPool::Finalize();
    EmMaterialContainerList::Finalize();
}

// Expanded in LostDevice (0x18001b5e0); on its own at 0x18001b510.
inline void EmDraw::CleanupResources() {
    contextArray()->m_data->m_ge_device_context.m_res_buffer.ReleaseDirectAll();
}

void EmDraw::ResetDevice() {
    EmCanvasPortfolio::GetInstance()->ResetDevice();
    EmVertexBufferMemoryPool::m_pInstance->LostDevice();
    EmIndexBufferMemoryPool::m_pInstance->ResetDevice();
    contextArray()->m_data->m_shader_context.SetScreenSize2D(m_width, m_height);
    if (m_reset_device_callback) m_reset_device_callback(m_reset_device_arg);
    m_reset_count++;
}

void EmDraw::LostDevice() {
    if (m_lost_device_callback) m_lost_device_callback();
    EmCanvasPortfolio::GetInstance()->LostDevice();
    EmVertexBufferMemoryPool::m_pInstance->LostDevice();
    EmIndexBufferMemoryPool::m_pInstance->LostDevice();
    CleanupResources();
    m_lost_count++;
}

GE::CmdUnit* EmDraw::GetLastCommandUnit() {
    return reinterpret_cast<GE::CmdUnit*>(contextArray()->m_data->m_ge_device_context.m_cmd_unit);
}

void EmDraw::GetResourceInfo(EmDrawResInfo& info) const {
    info.canvas_bytes = EmCanvasPortfolio::GetInstance()->GetByteSizeTex();
    info.vertex_buffer_bytes = EmVertexBufferMemoryPool::m_pInstance->GetByteSize();
    info.index_buffer_bytes = EmIndexBufferMemoryPool::m_pInstance->GetByteSize();
    info.constant_buffer_bytes = EmConstantBufferMemoryPool::m_pInstance->GetByteSize();
    info.generic_buffer_bytes = EmGenericBufferMemoryPool::m_pInstance->GetByteSize();
    info.texture_bytes = EmTextureMemoryPool::m_pInstance->GetByteSize();
    info.unk08 = 0;
    info.canvas_num = EmCanvasPortfolio::GetInstance()->GetActiveNum();
    info.vertex_buffer_num = EmVertexBufferMemoryPool::m_pInstance->m_pool.m_count;
    info.index_buffer_num = EmIndexBufferMemoryPool::m_pInstance->m_pool.m_count;
    info.constant_buffer_num = EmConstantBufferMemoryPool::m_pInstance->m_pool.m_count;
    info.generic_buffer_num = EmGenericBufferMemoryPool::m_pInstance->m_pool.m_count;
    info.texture_num = EmTextureMemoryPool::m_pInstance->m_pool.m_count;
    info.sampler_num = EmSamplerMemoryPool::m_pInstance->m_pool.m_count;
    info.canvas_max = EmCanvasPortfolio::GetInstance()->GetMaxNum();
    info.vertex_buffer_max = EmVertexBufferMemoryPool::m_pInstance->m_pool.m_capacity;
    info.index_buffer_max = EmIndexBufferMemoryPool::m_pInstance->m_pool.m_capacity;
    info.constant_buffer_max = EmConstantBufferMemoryPool::m_pInstance->m_pool.m_capacity;
    info.generic_buffer_max = EmGenericBufferMemoryPool::m_pInstance->m_pool.m_capacity;
    info.texture_max = EmTextureMemoryPool::m_pInstance->m_pool.m_capacity;
    info.sampler_max = EmSamplerMemoryPool::m_pInstance->m_pool.m_capacity;
}

EmDraw* EmDraw::Instantiate(const char* file, int line, const char* name) {
    (void)file;
    (void)line;
    (void)name;
    return GetInstance();
}

EmDraw* EmDraw::GetInstance() {
    static EmDraw s_instance;
    return &s_instance;
}

int EmDraw::IsInitialized() const {
    return m_contexts != nullptr;
}

unsigned int EmDraw::IsOptimizeMatrixPalette() const {
    return m_flags & 2;
}

unsigned int EmDraw::GetContextNum() const {
    return contextArray()->m_count;
}

void EmDraw::SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context) {
    m_device = device;
    m_device_context = device_context;
    EmDrawContext* ctx = contextArray()->m_data;
    ctx->m_device = device;
    ctx->m_device_context = device_context;
}

void EmDraw::SetFullScreenSize(unsigned int width, unsigned int height) {
    m_width = (width > 640u) ? width : 640u;
    m_height = (height > 360u) ? height : 360u;
}

void EmDraw::SetDeviceEventProc(void (*lost_cb)(), void (*reset_cb)(unsigned int), unsigned int arg) {
    m_lost_device_callback = lost_cb;
    m_reset_device_callback = reset_cb;
    m_reset_device_arg = arg;
}

// Expanded in the two functions below; on its own at 0x180017860.
inline const EmDrawContext* EmDraw::GetContext(unsigned int index) const {
    EmDrawContextArray* contexts = contextArray();
    if (index < contexts->m_count) return &contexts->m_data[index];
    return contexts->m_data;
}

const EmShaderContext* EmDraw::GetShaderContext(unsigned int index) const {
    return &GetContext(index)->m_shader_context;
}

const EmGeDeviceContext* EmDraw::GetGeDeviceContext(unsigned int index) const {
    return &GetContext(index)->m_ge_device_context;
}

void EmDraw::GetFullScreenSize(unsigned int& width, unsigned int& height) const {
    width = m_width;
    height = m_height;
}

namespace {

inline int floatBits(float f) { return *reinterpret_cast<int*>(&f); }

inline EmVector transformCoord(const EmMatrix* m, const EmVector& p) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.y), m->r[1]), _mm_mul_ps(_mm_set1_ps(p.x), m->r[0])),
                                _mm_mul_ps(_mm_set1_ps(p.z), m->r[2])),
                     m->r[3]);
    return r;
}

}  // namespace

// 0: outside the frustum, 1: inside, -1: crossing a plane. out gets the
// bounding center in view space. Names of the frustum's side terms are GUESSES.
int emCalcViewFrustumCulling(EmVector* out, const EmMatrix* world, const EmMatrix* view, const EmFrustum* frustum,
                             const EMG_BOUNDING* bounding) {
    const float* b = reinterpret_cast<const float*>(bounding);
    EmVector center;
    center.x = b[0];
    center.y = b[1];
    center.z = b[2];
    *out = transformCoord(world, center);
    *out = transformCoord(view, *out);

    EmVector extent;
    extent.v = _mm_sub_ps(_mm_setr_ps(b[8], b[9], b[10], 0.0f), _mm_setr_ps(b[4], b[5], b[6], 0.0f));
    const float* m = &world->m[0][0];
    EmVector scale;
    scale.v = _mm_div_ps(_mm_setr_ps(sqrtf(m[1] * m[1] + m[0] * m[0] + m[2] * m[2]),
                                     sqrtf(m[5] * m[5] + m[4] * m[4] + m[6] * m[6]),
                                     sqrtf(m[9] * m[9] + m[8] * m[8] + m[10] * m[10]), 0.0f),
                         _mm_set1_ps(2.0f));
    extent.v = _mm_mul_ps(extent.v, scale.v);
    float radius = sqrtf(extent.y * extent.y + extent.x * extent.x + extent.z * extent.z);
    float radius_sq = radius * radius;

    float z = out->z;
    float near_dist = z - frustum->near_clip + radius;
    if (!(near_dist >= 0.0f)) return 0;
    float far_dist = z - frustum->far_clip - radius;
    if (far_dist > 0.0f) return 0;

    float y_term = frustum->unk10[2] * out->y;
    float top = y_term + z * frustum->unk10[3];
    float bottom = z * frustum->unk10[3] - y_term;
    float x_term = frustum->unk10[0] * out->x;
    float right = x_term + z * frustum->unk10[1];
    float left = z * frustum->unk10[1] - x_term;
    float top_sq = top * top - radius_sq;
    float bottom_sq = bottom * bottom - radius_sq;
    float right_sq = right * right - radius_sq;
    float left_sq = left * left - radius_sq;

    // A negative distance whose square exceeds the radius: fully outside that plane.
    if (((floatBits(top) & ~floatBits(top_sq)) | (floatBits(bottom) & ~floatBits(bottom_sq)) |
         (floatBits(right) & ~floatBits(right_sq)) | (floatBits(left) & ~floatBits(left_sq))) < 0)
        return 0;
    if ((floatBits(left_sq) | floatBits(right_sq) | floatBits(bottom_sq) | floatBits(top_sq)) < 0) return -1;
    float margin = b[11];
    if (near_dist >= margin && -far_dist >= margin) return 1;
    return -1;
}

float emConvertToPlatformMipMapBias(float bias) {
    float c;
    if (bias < -1.0f) c = -1.0f; else c = bias < 1.0f ? bias : 1.0f;
    return c * (c < 0.0f ? 16.0f : 15.96875f);
}

}  // namespace Eva
}  // namespace XG
