// XG::Eva::EmCamera: look-at camera with lazily rebuilt view/projection
// matrices and frustum.
#include "Eva/EmCamera.h"
#include "Eva/EmMotion.h"
#include "XG/Heap.h"
#include <cfloat>
#include <new>

namespace XG {
namespace Eva {

// Small enough that the LTCG build inlines it everywhere.
inline void EmCamera::calcProjectionMatrix() const {
    MatrixPerspective(&m_projection, m_frustum.fov_y, m_frustum.aspect, m_frustum.near_clip,
                      m_frustum.far_clip);
}

EmCamera::EmCamera(void* owner) {
    m_position.Set(0.0f, 0.0f, -3.0f, 1.0f);
    m_interest.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_up.Set(0.0f, 1.0f, 0.0f, 0.0f);
    m_roll = 0.0f;
    m_frustum.Setup(3.14159265f / 4.0f, 16.0f / 9.0f, 0.1f, 1000.0f);
    calcViewMatrix();
    calcProjectionMatrix();
    calcFrustum();
    m_dirty = 0;
    m_flags = 0;
    if (owner) m_flags = *static_cast<const unsigned int*>(owner);
}

EmCamera* EmCamera::Instantiate(const char* name, int line, const char* file, void* owner) {
    return new (XG::g_heap.Alloc(sizeof(EmCamera), 16, name, line, file)) EmCamera(owner);
}

static const float kDegToRad = 0.017453292f;

int EmCamera::AssignMotion(const EmMotion* motion) {
    if (!motion || !motion->m_info || motion->m_info->kind != 1) return 0;
    const EmMotionValue* key = motion->m_values->data;
    if (key->flags & 0x10001) SetPosition(key->v0);
    if (key->flags & 0x20002) SetInterest(key->v1);
    if (key->flags & 0x40004) {
        SetRoll(key->roll * kDegToRad);
        SetFovY(key->fov_y * kDegToRad);
    }
    m_up.Set(0.0f, 1.0f, 0.0f, 0.0f);
    return 1;
}

namespace {

inline int radToBamInt(float rad) {
    static const float kRadToBam = 10430.3779296875f;  // 65536 / (2 * pi)
    static const float kHalfMinusEps = 0.4999999403953552f;
    float s = rad * kRadToBam;
    float r = static_cast<float>(static_cast<int>(s >= 0.0f ? s + 0.5f : s - kHalfMinusEps));
    return static_cast<int>(r);
}

inline float length3(const EmVector& v) {
    return sqrtf((v.y * v.y + v.x * v.x) + v.z * v.z);
}

inline EmVector lerpVec(const EmVector& a, const EmVector& b, float t) {
    EmVector r;
    r.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(t)), a.v);
    return r;
}

static __declspec(noinline) void matrixLookAt(EmMatrix* out, const EmVector* eye,
                                              const EmVector* at, const EmVector* up) {
    EmVector z = *at - *eye;
    float len = sqrtf((z.y * z.y + z.x * z.x) + z.z * z.z);
    if (len != 0.0f) {
        z.v = _mm_mul_ps(z.v, _mm_set1_ps(1.0f / len));
    }
    EmVector x;
    x.x = up->y * z.z - up->z * z.y;
    x.y = up->z * z.x - up->x * z.z;
    x.z = up->x * z.y - up->y * z.x;
    x.w = 0.0f;
    float xlen = sqrtf((x.y * x.y + x.x * x.x) + x.z * x.z);
    if (xlen != 0.0f) {
        x.v = _mm_mul_ps(x.v, _mm_set1_ps(1.0f / xlen));
    }
    EmVector y;
    y.x = z.y * x.z - z.z * x.y;
    y.y = z.z * x.x - z.x * x.z;
    y.z = z.x * x.y - z.y * x.x;
    y.w = 0.0f;
    out->m[0][0] = x.x; out->m[0][1] = y.x; out->m[0][2] = z.x; out->m[0][3] = 0.0f;
    out->m[1][0] = x.y; out->m[1][1] = y.y; out->m[1][2] = z.y; out->m[1][3] = 0.0f;
    out->m[2][0] = x.z; out->m[2][1] = y.z; out->m[2][2] = z.z; out->m[2][3] = 0.0f;
    out->m[3][0] = -(x.x * eye->x + x.y * eye->y + x.z * eye->z);
    out->m[3][1] = -(y.x * eye->x + y.y * eye->y + y.z * eye->z);
    out->m[3][2] = -(z.x * eye->x + z.y * eye->y + z.z * eye->z);
    out->m[3][3] = 1.0f;
}

}  // namespace

void EmCamera::Interpolate(const EmCamera* a, const EmCamera* b, float t) {
    if (t <= 0.0f) {
        SetPosition(a->m_position);
        SetInterest(a->m_interest);
        SetRoll(a->m_roll);
        SetFovY(a->m_frustum.fov_y);
        m_up = a->m_up;
        m_dirty |= kDirtyView;
        return;
    }
    if (t >= 1.0f) {
        SetPosition(b->m_position);
        SetInterest(b->m_interest);
        SetRoll(b->m_roll);
        SetFovY(b->m_frustum.fov_y);
        m_up = b->m_up;
        m_dirty |= kDirtyView;
        return;
    }

    static const float kBamToRad = 9.58738019107841e-05f;  // (2 * pi) / 65536

    EmVector pos = lerpVec(a->m_position, b->m_position, t);

    float fov_a = static_cast<float>(static_cast<unsigned short>(radToBamInt(a->m_frustum.fov_y)));
    float fov_b = static_cast<float>(static_cast<unsigned short>(radToBamInt(b->m_frustum.fov_y)));
    float fov = static_cast<float>(static_cast<int>(fov_a + (fov_b - fov_a) * t)) * kBamToRad;

    int roll_a = radToBamInt(a->m_roll);
    int roll_b = radToBamInt(b->m_roll);
    int roll_diff = (roll_b - roll_a) & 0xffff;
    if (roll_diff > 0x8000) roll_diff -= 0x10000;
    float roll = static_cast<float>((roll_a + static_cast<int>(static_cast<float>(roll_diff) * t)) & 0xffff) * kBamToRad;

    EmVector dir_a = a->m_interest - a->m_position;
    EmVector dir_b = b->m_interest - b->m_position;
    EmVector dir = lerpVec(dir_a, dir_b, t);
    float len_a = length3(dir_a);
    float len_b = length3(dir_b);
    float len = len_a + (len_b - len_a) * t;
    float dir_len = length3(dir);
    if (dir_len < FLT_EPSILON) {
        dir.v = _mm_setr_ps(0.0f, -len, 0.0f, 0.0f);
    } else {
        dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(len / dir_len));
    }
    dir.v = _mm_add_ps(dir.v, pos.v);
    EmVector up = lerpVec(a->m_up, b->m_up, t);

    SetPosition(pos);
    SetInterest(dir);
    SetRoll(roll);
    m_up = up;
    m_dirty |= kDirtyView;
    SetFovY(fov);
}

void EmCamera::Interpolate(const EmCamera* b, float t) { Interpolate(this, b, t); }

void EmCamera::Calculate() {
    if (m_dirty & kDirtyView) {
        calcViewMatrix();
        m_dirty &= ~kDirtyView;
    }
    if (m_dirty & kDirtyProjection) {
        calcProjectionMatrix();
        m_dirty &= ~kDirtyProjection;
    }
    if (m_dirty & kDirtyFrustum) {
        calcFrustum();
        m_dirty &= ~kDirtyFrustum;
    }
}

void EmCamera::calcViewMatrix() const {
    const EmVector* up;
    if (m_position.x == m_interest.x && m_position.z == m_interest.z) {
        up = &EmMathConst::vZ;
    } else {
        up = &m_up;
    }
    matrixLookAt(&m_view, &m_position, &m_interest, up);
    float roll = -m_roll;
    MatrixRotateZ(&m_view, &m_view, sinf(roll), cosf(roll));
}

void EmCamera::calcFrustum() const {
    m_frustum.Setup(m_frustum.fov_y, m_frustum.aspect, m_frustum.near_clip, m_frustum.far_clip);
}

void EmCamera::SetUpVector(const EmVector& up) {
    m_up = up;
    m_dirty |= kDirtyView;
}





const EmMatrix& EmCamera::GetViewMatrix() const {
    if ((m_dirty & kDirtyView) && !(m_flags & 1)) {
        calcViewMatrix();
        m_dirty &= ~kDirtyView;
    }
    return m_view;
}

const EmMatrix& EmCamera::GetProjectionMatrix() const {
    if ((m_dirty & kDirtyProjection) && !(m_flags & 1)) {
        calcProjectionMatrix();
        m_dirty &= ~kDirtyProjection;
    }
    return m_projection;
}

const EmFrustum& EmCamera::GetFrustum() const {
    if ((m_dirty & kDirtyFrustum) && !(m_flags & 1)) {
        calcFrustum();
        m_dirty &= ~kDirtyFrustum;
    }
    return m_frustum;
}

void EmCamera::SetAspect(float aspect) {
    m_frustum.aspect = aspect;
    m_dirty |= kDirtyProjection | kDirtyFrustum;
}

void EmCamera::SetNearClip(float near_clip) {
    m_frustum.near_clip = near_clip;
    m_dirty |= kDirtyProjection | kDirtyFrustum;
}

void EmCamera::SetFarClip(float far_clip) {
    m_frustum.far_clip = far_clip;
    m_dirty |= kDirtyProjection | kDirtyFrustum;
}

void EmCamera::SetClip(float near_clip, float far_clip) {
    m_frustum.near_clip = near_clip;
    m_frustum.far_clip = far_clip;
    m_dirty |= kDirtyProjection | kDirtyFrustum;
}


const EmVector& EmCamera::GetPosition() const { return m_position; }
const EmVector& EmCamera::GetInterest() const { return m_interest; }
const EmVector& EmCamera::GetUpVector() const { return m_up; }
float EmCamera::GetRoll() const { return m_roll; }
float EmCamera::GetFovY() const { return m_frustum.fov_y; }
float EmCamera::GetAspect() const { return m_frustum.aspect; }
float EmCamera::GetNearClip() const { return m_frustum.near_clip; }
float EmCamera::GetFarClip() const { return m_frustum.far_clip; }

void EmCamera::GetClip(float& near_clip, float& far_clip) const {
    near_clip = m_frustum.near_clip;
    far_clip = m_frustum.far_clip;
}

}  // namespace Eva
}  // namespace XG
