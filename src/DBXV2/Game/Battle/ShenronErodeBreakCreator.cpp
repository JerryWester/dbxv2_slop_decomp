#include "Game/Battle/ShenronErodeBreakCreator.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronErodeBreakCreator::ShenronErodeBreakCreator(int initialCount)
    : m_count08(initialCount) {}

ShenronErodeBreakCreator::~ShenronErodeBreakCreator() {}

int ShenronErodeBreakCreator::Create(ShenronErode** out, const ShenronErodeCreateParam* param) {
    if (param->m_type08 != 1) {
        return 0;
    }

    const ShenronErodeBreakCreateParam* breakParam =
        static_cast<const ShenronErodeBreakCreateParam*>(param);
    ShenronErodeBreak* obj = new (nullptr, -1, nullptr) ShenronErodeBreak(
        static_cast<unsigned char>(m_count08++),
        breakParam->m_maxHp18,
        breakParam->m_unk1c,
        breakParam->m_name10);
    *out = obj;
    return obj != nullptr;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
