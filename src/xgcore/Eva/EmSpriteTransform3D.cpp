#include <math.h>
#include "Eva/EmSprite.h"
#include "Eva/EmSpriteWork.h"

namespace XG {
namespace Eva {

EmSpriteTransform3D::EmSpriteTransform3D()
    : m_translate_x(0.0f), m_translate_y(0.0f), m_center_x(0.0f), m_center_y(0.0f),
      m_rotate(0.0f), m_eye_x(0.0f), m_eye_y(0.0f) {
    m_axis.Set(0.0f, 1.0f, 0.0f, 1.0f);
    m_axis_normalize.Set(0.0f, 1.0f, 0.0f, 1.0f);
    m_fovy = 0.52359879f;
    m_matrix = EmMathConst::mIdentity;
}

EmSpriteTransform3D::EmSpriteTransform3D(const EmSpriteTransform3D& other) {
    *this = other;
}
EmSpriteTransform3D& EmSpriteTransform3D::operator=(const EmSpriteTransform3D& other) = default;
EmSpriteTransform3D::~EmSpriteTransform3D() {}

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


static inline void flipY(EmMatrix& m) {
    EmVector flip;
    flip.v = _mm_setr_ps(1.0f, -1.0f, 1.0f, 1.0f);
    m.Row(0) = m.Row(0) * flip;
    m.Row(1) = m.Row(1) * flip;
    m.Row(2) = m.Row(2) * flip;
    m.Row(3) = m.Row(3) * flip;
}

void EmSpriteTransform3D::Calc() {
    m_matrix.Row(0) = EmMathConst::mIdentity.Row(0);
    m_matrix.Row(1) = EmMathConst::mIdentity.Row(1);
    m_matrix.Row(2) = EmMathConst::mIdentity.Row(2);
    m_matrix.Row(3) = EmMathConst::mIdentity.Row(3);
    TranslateMatrix(&m_matrix, &m_matrix, m_translate_x, m_translate_y, 0.0f);
    TranslateMatrix(&m_matrix, &m_matrix, -m_center_x, -m_center_y, 0.0f);
    flipY(m_matrix);
    float c = cosf(m_rotate);
    float s = sinf(m_rotate);
    EmMatrix work;
    RotationAxisMatrix(&work, &m_axis_normalize, s, c);
    MultiplyMatrix(&m_matrix, &work);
    flipY(m_matrix);
    TranslateMatrix(&m_matrix, &m_matrix, m_center_x, m_center_y, 0.0f);

    EmSpriteScreen screen;
    GetSpriteWork()->GetScreen(&screen);
    float half_height = screen.height * 0.5f;
    float distance = half_height / tanf(m_fovy * 0.5f);
    if (distance < 2.0f) distance = 2.0f;
    float near_z = distance - screen.width;
    if (near_z < 1.0f) near_z = 1.0f;
    float scale = near_z / distance;
    TranslateMatrix(&m_matrix, &m_matrix, -m_eye_x, -m_eye_y, distance);
    flipY(m_matrix);

    float far_z = screen.width + distance;
    work = EmMathConst::mIdentity;
    work.m[0][0] = (near_z + near_z) / (scale * screen.width);
    work.m[1][1] = (near_z + near_z) / (scale * screen.height);
    float q = 1.0f / (far_z - near_z);
    work.m[2][2] = q * far_z;
    work.m[2][3] = 1.0f;
    work.m[3][2] = -(far_z * near_z * q);
    work.m[3][3] = 0.0f;
    MultiplyMatrix(&m_matrix, &work);

    float x = (m_eye_x - screen.width * 0.5f + screen.x) * (2.0f / screen.width);
    float y = (half_height - m_eye_y - screen.y) * (2.0f / screen.height);
    TranslateMatrix(&m_matrix, &m_matrix, x, y, 0.0f);
    _MM_TRANSPOSE4_PS(m_matrix.r[0], m_matrix.r[1], m_matrix.r[2], m_matrix.r[3]);
}

}  // namespace Eva
}  // namespace XG
