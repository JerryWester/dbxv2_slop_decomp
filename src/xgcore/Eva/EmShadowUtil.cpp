// XG::Eva::EmShadowUtil: orthographic and LiSPSM shadow view/projection builders.
#include "Eva/EmShadowUtil.h"
#include "Eva/EmMatrixMath.h"
#include <math.h>
#include <xmmintrin.h>

namespace XG {
namespace Eva {

static __forceinline void SetOrthoLH(EmMatrix& m, float width, float height, float znear, float zfar) {
    m = EmMathConst::mIdentity;
    float inv_w = 1.0f / width;
    float inv_h = 1.0f / height;
    float range = zfar - znear;
    m.m[0][0] = inv_w + inv_w;
    m.m[1][1] = inv_h + inv_h;
    m.m[2][2] = 1.0f / range;
    m.m[3][2] = (-1.0f / range) * znear;
}

static __forceinline void SetPerspectiveFovLH(EmMatrix& m, float fovy, float aspect, float znear, float zfar) {
    m = EmMathConst::mIdentity;
    float ys = 1.0f / tanf(fovy * 0.5f);
    float range = zfar - znear;
    m.m[0][0] = ys / aspect;
    m.m[1][1] = ys;
    m.m[2][2] = zfar / range;
    m.m[2][3] = 1.0f;
    m.m[3][2] = (znear * zfar) * (-1.0f / range);
    m.m[3][3] = 0.0f;
}

static __forceinline void Normalize3(EmVector& v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    }
}

static __forceinline float Dot3(const EmVector& a, const EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// x * m.r[0] + y * m.r[1] + z * m.r[2]
static __forceinline __m128 RotateRows(float x, float y, float z, const EmMatrix& m) {
    __m128 row0 = _mm_mul_ps(_mm_set1_ps(x), m.r[0]);
    __m128 row1 = _mm_mul_ps(_mm_set1_ps(y), m.r[1]);
    __m128 row2 = _mm_mul_ps(_mm_set1_ps(z), m.r[2]);
    return _mm_add_ps(_mm_add_ps(row1, row0), row2);
}

static __forceinline void Cross3(EmVector& out, const EmVector& a, const EmVector& b) {
    out.Set(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

static __forceinline int IsZeroFloat(float f) {
    return (reinterpret_cast<unsigned int&>(f) & 0x7f800000) == 0;
}

static __forceinline int IsSpecialFloat(float f) {
    return (reinterpret_cast<unsigned int&>(f) & 0x7f800000) == 0x7f800000;
}

// NON_MATCHING: our build computes two of the cross products after the test.
// The point where three planes meet. No point if two of them are parallel.
// Internal linkage: the only caller keeps values in volatile registers.
static __declspec(noinline) int IntersectPlanes(EmVector& out, const EmVector& p0, const EmVector& p1, const EmVector& p2) {
    EmVector n12;
    EmVector n20;
    EmVector n01;
    Cross3(n12, p1, p2);
    Cross3(n20, p2, p0);
    Cross3(n01, p0, p1);
    float det = (p0.y * n12.y + p0.x * n12.x) + p0.z * n12.z;
    if (IsZeroFloat(det) || IsSpecialFloat(det)) return 0;
    n12.v = _mm_mul_ps(n12.v, _mm_set1_ps(p0.w));
    n20.v = _mm_mul_ps(n20.v, _mm_set1_ps(p1.w));
    n01.v = _mm_mul_ps(n01.v, _mm_set1_ps(p2.w));
    n12.v = _mm_add_ps(_mm_add_ps(n12.v, n20.v), n01.v);
    out.v = _mm_mul_ps((-n12).v, _mm_set1_ps(1.0f / det));
    out.w = 1.0f;
    return 1;
}

// The eight corners of the view volume of a projection matrix. Bit 0 of the
// index: near, bit 1: bottom, bit 2: left (GUESS).
static __declspec(noinline) void CalcFrustumCorners(EmVector* corners, const EmMatrix& proj) {
    EmVector c0(proj.m[0][0], proj.m[1][0], proj.m[2][0], proj.m[3][0]);
    EmVector c1(proj.m[0][1], proj.m[1][1], proj.m[2][1], proj.m[3][1]);
    EmVector c2(proj.m[0][2], proj.m[1][2], proj.m[2][2], proj.m[3][2]);
    EmVector c3(proj.m[0][3], proj.m[1][3], proj.m[2][3], proj.m[3][3]);
    EmVector planes[6];
    planes[0] = c3 - c0;
    c0.v = _mm_add_ps(c0.v, c3.v);
    planes[1].v = c0.v;
    planes[2] = c3 - c1;
    c1.v = _mm_add_ps(c1.v, c3.v);
    planes[3].v = c1.v;
    planes[4] = c3 - c2;
    c2.v = _mm_add_ps(c2.v, c3.v);
    planes[5].v = c2.v;
    for (int i = 0; i < 6; ++i) {
        EmVector& p = planes[i];
        float inv = 1.0f / sqrtf((p.y * p.y + p.x * p.x) + p.z * p.z);
        p.v = _mm_mul_ps(_mm_set1_ps(inv), p.v);
    }
    for (int i = 0; i < 8; ++i) {
        const EmVector& p0 = (i & 1) ? planes[4] : planes[5];
        const EmVector& p1 = (i & 2) ? planes[3] : planes[2];
        const EmVector& p2 = (i & 4) ? planes[0] : planes[1];
        IntersectPlanes(corners[i], p0, p1, p2);
    }
}

// Light space perspective shadow map: the view matrix looks along the light with
// the view direction of the camera as "up", and the projection is a perspective
// whose centre lies in front of the bounding box of the view volume.
// NON_MATCHING: the game compares the bounding box in a loop and divides twice by
// the depth range (see CalcOrtho); its frame is aligned to 64 bytes.
void BuildLspsm(EmMatrix& out_view, EmMatrix& out_proj, const EmVector& light_dir, const EmMatrix& cam_view,
                const EmMatrix& cam_proj, float znear, float zfar, float strength, float aspect) {
    float light_x = -light_dir.x;
    float light_y = -light_dir.y;
    float light_z = -light_dir.z;
    float cos_gamma = light_x * cam_view.m[0][2] + light_y * cam_view.m[1][2] + light_z * cam_view.m[2][2];
    EmVector corners[8];
    CalcFrustumCorners(corners, cam_proj);

    EmVector dir;
    dir.v = RotateRows(light_x, light_y, light_z, cam_view);
    EmVector left;
    Cross3(left, dir, EmVector(0.0f, 0.0f, -1.0f, 1.0f));
    Normalize3(left);
    EmVector up;
    Cross3(up, dir, left);
    left = -left;
    EmMatrix rotation;
    rotation.m[0][0] = left.x;
    rotation.m[0][1] = dir.x;
    rotation.m[0][2] = up.x;
    rotation.m[0][3] = 0.0f;
    rotation.m[1][0] = left.y;
    rotation.m[1][1] = dir.y;
    rotation.m[1][2] = up.y;
    rotation.m[1][3] = 0.0f;
    rotation.m[2][0] = left.z;
    rotation.m[2][1] = dir.z;
    rotation.m[2][2] = up.z;
    rotation.m[2][3] = 0.0f;
    rotation.r[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    for (int i = 0; i < 8; ++i) {
        __m128 corner = RotateRows(corners[i].x, corners[i].y, corners[i].z, rotation);
        corners[i].v = _mm_add_ps(corner, rotation.r[3]);
    }

    EmVector lower;
    EmVector upper;
    lower.x = upper.x = corners[0].x;
    lower.y = upper.y = corners[0].y;
    lower.z = upper.z = corners[0].z;
    for (int i = 1; i < 8; ++i) {
        if (lower.x >= corners[i].x) lower.x = corners[i].x;
        if (upper.x <= corners[i].x) upper.x = corners[i].x;
        if (lower.y >= corners[i].y) lower.y = corners[i].y;
        if (upper.y <= corners[i].y) upper.y = corners[i].y;
        if (lower.z >= corners[i].z) lower.z = corners[i].z;
        if (upper.z <= corners[i].z) upper.z = corners[i].z;
    }
    float front = lower.z;
    EmVector eye;
    eye.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(upper.v, lower.v), _mm_set1_ps(0.5f)), lower.v);

    // Near and far plane out of the camera's projection.
    float cam_near = -(cam_proj.m[3][2] / cam_proj.m[2][2]);
    float cam_far = -(cam_proj.m[2][2] * cam_near / (1.0f - cam_proj.m[2][2]));
    float n = cam_near > znear ? cam_near : znear;
    float f = cam_far < zfar ? cam_far : zfar;
    float half = 0.5f / sqrtf(1.0f - cos_gamma * cos_gamma);
    float optimal = half * ((sqrtf(f * n) + n) + (sqrtf(cam_far * cam_near) + cam_near)) + 0.1f;
    float distance = (optimal - 0.1f) * strength + 0.1f;
    eye.z = front - distance;

    float depth = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    for (int i = 0; i < 8; ++i) {
        EmVector d = corners[i] - eye;
        float inv = 1.0f / d.z;
        depth = d.z > depth ? d.z : depth;
        float x = fabsf(d.x * inv);
        float y = fabsf(d.y * inv);
        width = x > width ? x : width;
        height = y > height ? y : height;
    }

    EmMatrix translation = EmMathConst::mIdentity;
    translation.m[3][0] = -eye.x;
    translation.m[3][1] = -eye.y;
    translation.m[3][2] = -eye.z;

    EmMatrix perspective = EmMathConst::mIdentity;
    float range = depth - distance;
    perspective.m[0][0] = (distance + distance) / ((width + width) * distance);
    perspective.m[1][1] = (distance + distance) / ((height + height) * distance);
    perspective.m[2][2] = depth / range;
    perspective.m[2][3] = 1.0f;
    perspective.m[3][2] = (depth * distance) * (-1.0f / range);
    perspective.m[3][3] = 0.0f;

    // Turns the depth axis of the map into its y axis.
    EmMatrix swap;
    swap.r[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    swap.r[1] = _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f);
    swap.r[2] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    swap.r[3] = _mm_setr_ps(0.0f, -0.5f, 1.5f, 1.0f);
    EmMatrix ortho;
    SetOrthoLH(ortho, aspect, 1.0f, 0.5f, 2.5f);
    ortho = swap * ortho;

    out_proj = translation * perspective;
    out_proj = out_proj * ortho;
    out_view = cam_view * rotation;
}

void EmShadowUtil::CalcOrtho(EmMatrix& out_view, EmMatrix& out_proj, const ParamOrtho& param) {
    EmVector dir(-param.light_dir.x, -param.light_dir.y, -param.light_dir.z, -param.light_dir.w);
    dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(param.distance));
    dir.w = 1.0f;

    SetOrthoLH(out_proj, param.width, param.height, param.znear, param.zfar);

    EmVector eye;
    eye.v = _mm_add_ps(param.target.v, dir.v);
    eye.w = 1.0f;

    Normalize3(dir);
    float dot = Dot3(dir, EmMathConst::vUp);
    if (dot < 0.0f) dot = -dot;
    EmVector up;
    if (dot > 0.99f) {
        up.Set(0.0f, 0.0f, 1.0f, 0.0f);
    } else {
        up.Set(0.0f, 1.0f, 0.0f, 0.0f);
    }
    LookAtMatrix(&out_view, &eye, &param.target, &up);
}

void EmShadowUtil::CalcLspsm(EmMatrix& out_view, EmMatrix& out_proj, const ParamLspsm& param) {
    EmVector dir;
    dir.v = _mm_sub_ps(param.cam_at.v, param.cam_eye.v);
    Normalize3(dir);
    float dot = Dot3(dir, EmMathConst::vUp);
    if (dot < 0.0f) dot = -dot;
    EmVector up;
    if (dot > 0.99f) {
        up.Set(0.0f, 0.0f, 1.0f, 0.0f);
    } else {
        up.Set(0.0f, 1.0f, 0.0f, 0.0f);
    }
    EmMatrix cam_view;
    LookAtMatrix(&cam_view, &param.cam_eye, &param.cam_at, &up);

    EmMatrix cam_proj;
    float zf = param.zfar;
    float zn = param.znear;
    SetPerspectiveFovLH(cam_proj, param.fov_y, param.aspect, zn, zf);

    BuildLspsm(out_view, out_proj, param.light_dir, cam_view, cam_proj, zn, zf, param.unk3c, param.unk40);
}

}  // namespace Eva
}  // namespace XG
