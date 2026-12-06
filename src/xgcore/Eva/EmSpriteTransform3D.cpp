#include <math.h>
#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

const EmVector& EmSpriteTransform3D::GetRotateAxisNormalize() const { return m_axis_normalize; }

void EmSpriteTransform3D::SetRotate(float rotate) { m_rotate = rotate; }

void EmSpriteTransform3D::SetTranslate(float x, float y) {
    m_translate_x = x;
    m_translate_y = y;
}

void EmSpriteTransform3D::SetTranslate(const EmVector& translate) {
    m_translate_x = translate.x;
    m_translate_y = translate.y;
}

float EmSpriteTransform3D::GetTranslateX() const { return m_translate_x; }
float EmSpriteTransform3D::GetTranslateY() const { return m_translate_y; }

void EmSpriteTransform3D::SetRotateCenter(const EmVector& center) {
    m_center_x = center.x;
    m_center_y = center.y;
}

void EmSpriteTransform3D::SetRotateAxis(float x, float y, float z) {
    if (x == 0.0f && y == 0.0f && z == 0.0f) {
        m_axis_normalize.Set(0.0f, 1.0f, 0.0f, 1.0f);
        m_axis.x = x;
        m_axis.y = y;
        m_axis.z = z;
        m_axis.w = 1.0f;
        return;
    }
    m_axis.x = m_axis_normalize.x = x;
    m_axis.y = m_axis_normalize.y = y;
    m_axis.z = m_axis_normalize.z = z;
    m_axis.w = m_axis_normalize.w = 1.0f;
    float length = sqrtf(x * x + y * y + z * z);
    if (length != 0.0f) {
        float inv = 1.0f / length;
        m_axis_normalize.v = _mm_mul_ps(_mm_set1_ps(inv), m_axis_normalize.v);
    }
}

void EmSpriteTransform3D::SetRotateAxis(const EmVector& axis) { SetRotateAxis(axis.x, axis.y, axis.z); }

float EmSpriteTransform3D::GetRotate() const { return m_rotate; }

void EmSpriteTransform3D::SetEyePosition(float x, float y) {
    m_eye_x = x;
    m_eye_y = y;
}

void EmSpriteTransform3D::SetEyePosition(const EmVector& eye) {
    m_eye_x = eye.x;
    m_eye_y = eye.y;
}

float EmSpriteTransform3D::GetEyePositionY() const { return m_eye_y; }
void EmSpriteTransform3D::SetFovy(float fovy) { m_fovy = fovy; }
float EmSpriteTransform3D::GetFovy() const { return m_fovy; }

}  // namespace Eva
}  // namespace XG
