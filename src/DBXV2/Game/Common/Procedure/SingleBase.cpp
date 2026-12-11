#include "Game/Common/Procedure/Single.h"
#include "XG/Heap.h"
#include "XG/TimeBase.h"

namespace XG {
namespace Game {
namespace Common {
namespace Procedure {

SingleBase::SingleBase()
    : m_prev_count08(0), m_elapsed0c(0), m_unk10(0), m_count14(0),
      m_start18(0), m_restart20(0) {}

SingleBase::~SingleBase() {}

void SingleBase::Update() {
    const unsigned int limit = ~0u;
    m_prev_count08 = m_count14;
    if (m_count14 < limit) ++m_count14;

    const unsigned __int64 now =
        GetTimeBaseCount() * 1000 / GetTimeBaseFrequency();
    unsigned int elapsed = limit;
    if (m_restart20 != 0) {
        elapsed = 0;
        m_start18 = now;
        m_restart20 = 0;
    } else {
        const unsigned __int64 start = m_start18;
        const unsigned __int64 delta = now - start;
        const unsigned int low_delta = static_cast<unsigned int>(now) -
                                       static_cast<unsigned int>(start);
        elapsed = delta <= limit ? low_delta : limit;
    }
    m_elapsed0c = elapsed;
    vf01();
}

void SingleBase::ResetCount() {
    m_count14 = 0;
}

void SingleBase::RestartTimer() {
    m_restart20 = 1;
}

}  // namespace Procedure
}  // namespace Common
}  // namespace Game
}  // namespace XG
