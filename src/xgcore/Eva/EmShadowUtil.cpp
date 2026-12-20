// XG::Eva::EmShadowUtil: orthographic and LiSPSM shadow view/projection builders.
#include "Eva/EmShadowUtil.h"
#include <math.h>
#include <xmmintrin.h>

extern "C" {
void sub_18000fb00(XG::Eva::EmMatrix& out, const XG::Eva::EmVector& eye, const XG::Eva::EmVector& at,
                   const XG::Eva::EmVector& up);
void sub_180073610(XG::Eva::EmMatrix& out_view, XG::Eva::EmMatrix& out_proj, const XG::Eva::EmVector& light_dir,
                   const XG::Eva::EmMatrix& cam_view, const XG::Eva::EmMatrix& cam_proj, float znear, float zfar,
                   float unk3c, float unk40);
}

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
    sub_18000fb00(out_view, eye, param.target, up);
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
    sub_18000fb00(cam_view, param.cam_eye, param.cam_at, up);

    EmMatrix cam_proj;
    float zf = param.zfar;
    float zn = param.znear;
    SetPerspectiveFovLH(cam_proj, param.fov_y, param.aspect, zn, zf);

    sub_180073610(out_view, out_proj, param.light_dir, cam_view, cam_proj, zn, zf, param.unk3c, param.unk40);
}

}  // namespace Eva
}  // namespace XG
