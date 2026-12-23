#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Game {
namespace Common {
namespace Procedure {

// Single<T> of the larger figure battle phases. RTTI: derives directly from
// SingleBase, not from Single<T>, but has the same members.
// It lives here because Game/Common/Procedure belongs to other work.
template <class T>
class TtlSingle : public SingleBase {
public:
    typedef void (T::*State)();

    TtlSingle() {
        SetState(nullptr);
        m_state_set40 = 0;
    }
    virtual ~TtlSingle() {}
    void vf01() override;

protected:
    void SetState(State state) {
        m_state28 = state;
        ResetCount();
        RestartTimer();
        m_state_set40 = 1;
    }
    int IsState(State state) const { return m_state28 == state; }

private:
    State m_state28;    // +0x28
    int m_state_set40;  // +0x40
};

}  // namespace Procedure
}  // namespace Common
}  // namespace Game
}  // namespace XG
