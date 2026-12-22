#pragma once
#include <math.h>
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

class EmMotion;

// Unexported matrix helpers in xgcore. Names and argument meaning are GUESSES.
void MatrixPerspective(EmMatrix* out, float fov_y, float aspect, float near_clip, float far_clip);  // sub_18000f810
void MatrixRotateZ(EmMatrix* out, const EmMatrix* in, float s, float c);                         // sub_18000fa00
void MatrixLookAt(EmMatrix* out, const EmVector* eye, const EmVector* at, const EmVector* up);   // sub_18000fb00

// View frustum. The camera keeps its clip planes, aspect and FOV in here.
struct XGCORE_API EmFrustum {
    float width;      // 0x00  at the near plane
    float height;     // 0x04
    float near_clip;  // 0x08
    float far_clip;   // 0x0c
    float unk10[4];   // 0x10  normalized horizontal and vertical culling factors
    float aspect;     // 0x20
    float fov_y;      // 0x24

    void Update();
    void SetOrthoLH(float w, float h, float n, float f);
    void SetOrthoLH(const EmMatrix& projection);
    void SetPerspectiveLH(float w, float h, float n, float f);
    void SetPerspectiveLH(const EmMatrix& projection);
    void SetPerspectiveFovLH(float fov, float asp, float n, float f);

    void Setup(float fov, float asp, float n, float f) {
        fov_y = fov;
        aspect = asp;
        near_clip = n;
        far_clip = f;
        height = tanf(fov_y * 0.5f) * (n + n);
        width = height * asp;
        Update();
    }
};

class XGCORE_API EmCamera {
public:
    // Dirty bits.
    enum { kDirtyView = 1, kDirtyProjection = 2, kDirtyFrustum = 4 };

    explicit EmCamera(void* owner);
    virtual void Uninstantiate();  // [0]
    virtual ~EmCamera() {}         // [1]

    static EmCamera* Instantiate(const char* name, int line, const char* file, void* owner);

    int AssignMotion(const EmMotion* motion);
    void Interpolate(const EmCamera* a, const EmCamera* b, float t);
    void Interpolate(const EmCamera* b, float t);
    void Calculate();

    const EmMatrix& GetViewMatrix() const;
    const EmMatrix& GetProjectionMatrix() const;
    const EmFrustum& GetFrustum() const;

    const EmVector& GetPosition() const;
    void SetPosition(const EmVector& position);
    const EmVector& GetInterest() const;
    void SetInterest(const EmVector& interest);
    const EmVector& GetUpVector() const;
    void SetUpVector(const EmVector& up);
    float GetRoll() const;
    void SetRoll(float roll);
    float GetFovY() const;
    void SetFovY(float fov_y);
    float GetAspect() const;
    void SetAspect(float aspect);
    float GetNearClip() const;
    void SetNearClip(float near_clip);
    float GetFarClip() const;
    void SetFarClip(float far_clip);
    void GetClip(float& near_clip, float& far_clip) const;
    void SetClip(float near_clip, float far_clip);

protected:
    friend class EmTraceEngine;
    void calcViewMatrix() const;
    void calcProjectionMatrix() const;
    void calcFrustum() const;

    mutable EmMatrix m_view;        // 0x10
    mutable EmMatrix m_projection;  // 0x50
    EmVector m_position;            // 0x90
    EmVector m_interest;            // 0xa0
    EmVector m_up;                  // 0xb0
    float m_roll;                   // 0xc0
    mutable EmFrustum m_frustum;    // 0xc4
    mutable unsigned int m_dirty;   // 0xec
    unsigned int m_flags;           // 0xf0  bit0: matrices are set from outside
};

// Keep exported canonical setters while allowing ordinary inlining in xgcore.
#ifdef XGCORE_EXPORTS
inline void EmCamera::SetPosition(const EmVector& position) {
    m_position = position;
    m_dirty |= kDirtyView;
}

inline void EmCamera::SetInterest(const EmVector& interest) {
    m_interest = interest;
    m_dirty |= kDirtyView;
}

inline void EmCamera::SetRoll(float roll) {
    m_roll = roll;
    m_dirty |= kDirtyView;
}

inline void EmCamera::SetFovY(float fov_y) {
    m_frustum.fov_y = fov_y;
    m_dirty |= kDirtyProjection | kDirtyFrustum;
}
#endif

}  // namespace Eva
}  // namespace XG
