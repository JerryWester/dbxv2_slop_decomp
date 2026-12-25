#pragma once
#include "Game/Lobby/CProc.h"

namespace XG {
namespace Game {
namespace Lobby {

// RTTI: XG::Game::Lobby::CLobbyCtrlProc<T>. A procedure that also keeps the number of its step.
// GUESS: the names of the methods and members.
template <class T>
class CLobbyCtrlProc : public CProc<T> {
public:
    // 0x1403e3a00 for CControl.
    void SetStep(int step, typename CProc<T>::ProcFunc func) {
        if (m_step != step) {
            m_prev_step = m_step;
            m_step = step;
            this->SetProc(func);
        }
    }
    int GetStep() const { return m_step; }

protected:
    int m_step;       // +0x40
    int m_prev_step;  // +0x44
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
