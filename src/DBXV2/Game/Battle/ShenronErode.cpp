#include "Game/Battle/ShenronErode.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronErode::ShenronErode(unsigned char type, int unk0c)
    : m_type08(type), m_unk0c(unk0c) {
    m_subject10 = new (nullptr, -1, nullptr) ShenronErodeSubject();
}

ShenronErodeSubject::ShenronErodeSubject() : ShenronSubject<ShenronErodeCommand>() {}

ShenronErode::~ShenronErode() {
    if (m_subject10 != nullptr) {
        delete m_subject10;
        m_subject10 = nullptr;
    }
}

unsigned char ShenronErode::GetType() const {
    return m_type08;
}

ShenronErodeSubject* ShenronErode::GetSubject() const {
    return m_subject10;
}

ShenronErodeObject::ShenronErodeObject()
    : m_vec10(Eva::EmMathConst::vW), m_vec20(Eva::EmMathConst::vW) {}

ShenronErodeObject::~ShenronErodeObject() {}

ShenronErodeVfxOwner::ShenronErodeVfxOwner(ShenronErodeObject* object)
    : m_object08(object) {}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
