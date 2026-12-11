#include "Game/Menu/PartnerCustomize.h"

namespace XG {
namespace Game {
namespace Menu {

int sub_14066d5a0(OggyBase* self);
void sub_14064bce0(PartnerPoly* panel, float elapsed);

PartnerCustomize::~PartnerCustomize() {
    if (m_buf268 != nullptr) {
        delete[] m_buf268;
        m_buf268 = nullptr;
    }
    if (m_buf260 != nullptr) {
        delete[] m_buf260;
        m_buf260 = nullptr;
    }
    if (m_buf248 != nullptr) {
        delete[] m_buf248;
        m_buf248 = nullptr;
    }
    if (m_buf240 != nullptr) {
        delete[] m_buf240;
        m_buf240 = nullptr;
    }

    if (m_sub2f8 != nullptr) {
        m_sub2f8->Finalize();
    }
    if (m_sub2f8 != nullptr) {
        delete m_sub2f8;
        m_sub2f8 = nullptr;
    }

    if (m_obj2d8 != nullptr) { delete m_obj2d8; m_obj2d8 = nullptr; }
    if (m_obj2d0 != nullptr) { delete m_obj2d0; m_obj2d0 = nullptr; }
    if (m_obj2c8 != nullptr) { delete m_obj2c8; m_obj2c8 = nullptr; }
    if (m_obj2c0 != nullptr) { delete m_obj2c0; m_obj2c0 = nullptr; }
    if (m_obj2b8 != nullptr) { delete m_obj2b8; m_obj2b8 = nullptr; }
    if (m_obj2b0 != nullptr) { delete m_obj2b0; m_obj2b0 = nullptr; }
    if (m_obj2a8 != nullptr) { delete m_obj2a8; m_obj2a8 = nullptr; }
    if (m_obj2a0 != nullptr) { delete m_obj2a0; m_obj2a0 = nullptr; }
    if (m_obj298 != nullptr) { delete m_obj298; m_obj298 = nullptr; }
    if (m_obj278 != nullptr) { delete m_obj278; m_obj278 = nullptr; }
    if (m_obj2f0 != nullptr) { delete m_obj2f0; m_obj2f0 = nullptr; }

    Finalize();

    PartnerSys8230* sys = g_partner_sys_8230;
    sys->Func17AB80(m_unk308);
    sys->Func7D760(0);

    Common::OggyBase::vf04();
}

void PartnerCustomize::vf09(float elapsed) {
    Common::Procedure::Single<PartnerCustomize>::Update();
    if (m_obj278 != nullptr) m_obj278->vf09(elapsed);
    if (m_obj298 != nullptr) m_obj298->vf09(elapsed);
    if (m_obj2a0 != nullptr) m_obj2a0->vf09(elapsed);
    if (m_obj2a8 != nullptr) m_obj2a8->vf09(elapsed);
    if (m_obj2b0 != nullptr) m_obj2b0->vf09(elapsed);
    if (m_obj2b8 != nullptr) m_obj2b8->vf09(elapsed);
    if (m_obj2c0 != nullptr) m_obj2c0->vf09(elapsed);
    if (m_obj2c8 != nullptr) {
        if (sub_14066d5a0(m_obj2c8)) {
            if (m_obj2c8 != nullptr) {
                delete m_obj2c8;
                m_obj2c8 = nullptr;
            }
        } else {
            m_obj2c8->vf09(elapsed);
        }
    }
    if (m_obj2d0 != nullptr) m_obj2d0->vf09(elapsed);
    if (m_obj2d8 != nullptr) m_obj2d8->vf09(elapsed);
    if (m_obj2f0 != nullptr) sub_14064bce0(m_obj2f0, elapsed);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
