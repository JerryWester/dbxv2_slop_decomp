#include "Eva/EmCamera.h"

namespace XG {
namespace Eva {

void EmFrustum::SetOrthoLH(float w, float h, float n, float f) {
    width = w;
    fov_y = -1.0f;
    unk10[0] = 1.0f;
    unk10[1] = 0.0f;
    unk10[2] = 1.0f;
    unk10[3] = 0.0f;
    height = h;
    aspect = w / h;
    near_clip = n;
    far_clip = f;
}

void EmFrustum::SetOrthoLH(const EmMatrix& projection) {
    const float half_width = 1.0f / projection.m[0][0];
    const float w = half_width + half_width;
    width = w;
    const float half_height = 1.0f / projection.m[1][1];
    const float h = half_height + half_height;
    height = h;
    const float n = -(projection.m[3][2] / projection.m[2][2]);
    near_clip = n;
    const float far = 1.0f / projection.m[2][2] + n;
    fov_y = -1.0f;
    unk10[0] = 1.0f;
    unk10[1] = 0.0f;
    unk10[2] = 1.0f;
    unk10[3] = 0.0f;
    aspect = w / h;
    far_clip = far;
}

void EmFrustum::SetPerspectiveLH(float w, float h, float n, float f) {
    near_clip = n;
    far_clip = f;
    width = w;
    height = h;

    const float inverse_height = 1.0f / h;
    const float y_scale = (n + n) * inverse_height;
    // Retail uses the reciprocal of tan here.
    const float half_fov = 1.0f / tanf(1.0f / y_scale);
    aspect = inverse_height * w;
    fov_y = half_fov + half_fov;
    Update();
}

void EmFrustum::SetPerspectiveLH(const EmMatrix& projection) {
    const float n = -(projection.m[3][2] / projection.m[2][2]);
    near_clip = n;
    far_clip = -(n * projection.m[2][2] / (1.0f - projection.m[2][2]));
    fov_y = 2.0f * atanf(1.0f / projection.m[1][1]);
    const float asp = projection.m[1][1] / projection.m[0][0];
    aspect = asp;
    const float h = tanf(fov_y * 0.5f) * (n + n);
    height = h;
    width = h * asp;
    Update();
}

void EmFrustum::SetPerspectiveFovLH(float fov, float asp, float n, float f) {
    fov_y = fov;
    far_clip = f;
    near_clip = n;
    aspect = asp;
    const float h = tanf(fov * 0.5f) * (n + n);
    height = h;
    width = h * asp;
    Update();
}

__declspec(noinline) void EmFrustum::Update() {
    const float w = width;
    const float n = near_clip;
    const float half_width = w * 0.5f;
    const float inverse_x = 1.0f / sqrtf(w * w * 0.25f + n * n);
    unk10[0] = n * inverse_x;
    unk10[1] = half_width * inverse_x;

    const float h = height;
    const float half_height = h * 0.5f;
    const float inverse_y = 1.0f / sqrtf(h * h * 0.25f + n * n);
    unk10[2] = n * inverse_y;
    unk10[3] = half_height * inverse_y;
}

}  // namespace Eva
}  // namespace XG
