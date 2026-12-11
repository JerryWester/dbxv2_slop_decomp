// XG::Eva::EmCamera: look-at camera with lazily rebuilt view/projection
// matrices and frustum.
#include "Eva/EmCamera.h"
#include "Eva/EmMotion.h"
#include "XG/Heap.h"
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
    EmMatrix* view = &m_view;
    const EmVector* up = &m_up;
    if (m_interest.x == m_position.x && m_interest.z == m_position.z) up = &EmMathConst::vZ;
    MatrixLookAt(view, &m_position, &m_interest, up);
    float roll = -m_roll;
    MatrixRotateZ(view, view, sinf(roll), cosf(roll));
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
