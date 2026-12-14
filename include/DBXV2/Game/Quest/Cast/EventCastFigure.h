#pragma once
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {
namespace Lobby {
struct LobbyCharaEntry;
}  // namespace Lobby
namespace Quest {
namespace Cast {

// RTTI EventCastFigure (vtable dat_14110c838, 152 slots, 0x478 bytes): a
// cast that stands for a figure in the quest (state 3). It reports the
// events it receives to the per-player quest statistics before passing them
// on to EventCast. GUESS: slot and field names.
class EventCastFigure : public EventCast {
public:
    EventCastFigure();            // 0x1407d0060
    ~EventCastFigure() override;  // 0x1407d00a0; deleting 0x1407d00b0

    void vf01() override {}
    void vf06(void* target, void* source) override;     // 0x1407d0320
    void vf44(int value, float time, int extra) override;  // 0x1407d0150
    void vf46(int which) override;                      // 0x1407d01c0
    void vf53(int which) override;                      // 0x1407d0100
    void vf54(int which, int extra) override;           // 0x1407d03e0
    void vf113(int value) override { m_value470 = value; }
    int vf114() override { return m_value470; }
    virtual void vf151(Lobby::LobbyCharaEntry* entry) {}

    int m_value470;
};

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
