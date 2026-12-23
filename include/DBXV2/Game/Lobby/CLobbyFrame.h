#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Lobby {

// RTTI, vtable 0x141088b28. The black bars above and below the picture while
// the lobby shows a scene. GUESS: all member and method names.
class CLobbyFrame : public CSingleton<CLobbyFrame> {
public:
    CLobbyFrame();  // 0x1403f0010
    virtual ~CLobbyFrame() { Reset(); }

    void Draw(Eva::EmDrawContext* context);  // 0x1403f00b0
    void Close();                            // 0x1403f0350
    void Open();                             // 0x1403f0380
    void Update(float elapsed);              // 0x1403f0390

private:
    enum State { kClosed, kOpening, kOpen, kClosing };

    void Reset() {
        m_state = kClosed;
        m_time = 0.0f;
        m_size = 0.0f;
    }

    State m_state;
    float m_time;  // +0x0c, a movement takes one second
    float m_size;  // +0x10, 0 to 1
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
