#pragma once
// Layout is a guess from the three functions in src/xgcore/Eva/EmCamera.cpp.
namespace XG {
struct Matrix44 { float m[4][4]; };
void MatrixPerspective(Matrix44* out, float a, float b, float c, float d);  // GUESS: sub_18000f810

namespace Eva {
class EmCamera {
public:
    explicit EmCamera(void* owner);
    void Interpolate(const EmCamera* a, const EmCamera* b, float t);
    void Calculate();

protected:
    void calcViewMatrix() const;
    void calcFrustum() const;

    unsigned char m_unk00[0x50];
    Matrix44 m_proj;              // 0x50
    unsigned char m_unk90[0x3c];
    float m_projC;                // 0xcc  (3rd arg)
    float m_projD;                // 0xd0  (4th arg)
    unsigned char m_unkD4[0x10];
    float m_projB;                // 0xe4  (2nd arg)
    float m_projA;                // 0xe8  (1st arg)
    unsigned int m_dirty;         // 0xec  bit0 view, bit1 proj, bit2 frustum
};
}  // namespace Eva
}  // namespace XG
