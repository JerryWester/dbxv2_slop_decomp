#include "Game/Common/CharaIkHolder.h"
#include <cstddef>
#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaIkBody.h"

namespace XG {
namespace Game {
namespace Common {

CharaIkHolder::CharaIkHolder() : m_body00(nullptr) {}

CharaIkHolder::~CharaIkHolder() {
    if (m_body00 != nullptr) {
        delete m_body00;
        m_body00 = nullptr;
    }
}

void CharaIkHolder::Setup(IChara* chara) {
    if (chara == nullptr) return;
    if (chara->vf166() == nullptr) return;
    if (m_body00 != nullptr) {
        delete m_body00;
        m_body00 = nullptr;
    }
    m_body00 = new (nullptr, -1, nullptr) CharaIkBody(chara);
}

void CharaIkHolder::Update(void* unused) {
    if (m_body00 == nullptr) return;
    m_body00->ResetHeight();
    if (m_body00->m_disabled04 != 0) return;
    m_body00->Apply(unused);
    m_body00->MeasureFeet();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
