#include "Eva/EmCamera.h"

namespace XG {
namespace Eva {

// 0x18000f5d0
void EmCamera::Calculate() {
    if (m_dirty & 1) {
        calcViewMatrix();
        m_dirty &= ~1u;
    }
    if (m_dirty & 2) {
        MatrixPerspective(&m_proj, m_projA, m_projB, m_projC, m_projD);
        m_dirty &= ~2u;
    }
    if (m_dirty & 4) {
        calcFrustum();
        m_dirty &= ~4u;
    }
}

}  // namespace Eva
}  // namespace XG
