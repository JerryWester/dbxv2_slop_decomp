#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Effect movie of the character creation menus (the original class name
// spells "Avater"). RTTI names Menu::OggyBase as the only parent; owners
// allocate 0x210 bytes. It plays one of the AVATAR_MAKE_FOG_FRONT movies (IN,
// OUT or FADEOUT) and forwards the movie's two-number events to registered
// callbacks. GUESS: method and member names.
class CSAvaterEffect : public OggyBase {
public:
    // What a callback asks the effect to do next.
    enum ResultType {
        kResultRemove = 1,  // drop this callback and keep looking
        kResultStop = 2,
        kResultSetValue = 3,  // write `value` to UI value slot `index`
    };
    struct Result {
        int type;
        int index;
        int value;
    };
    typedef Result (*Callback)(int argument, void* user);

    CSAvaterEffect(int kind, int play_on_create, int suspend_on_end, int value);  // 0x1404dea50
    ~CSAvaterEffect() override {                                // inlined in ??_G 0x1404deb40
        std::vector<Handler>().swap(m_handlers);
    }
    void vf09(float elapsed) override;                          // 0x1404dedd0
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf12() override { SetMenuFlagMask(1, 1); }
    void vf17(const OggyEventPrefix* event) override;           // 0x1404dec20

    int Play(int value);                                        // 0x1404ded20
    void AddHandler(int event, Callback callback, void* user);  // 0x1404ded80

private:
    struct Handler {
        int event;
        Callback callback;
        void* user;
    };

    int StartPlay(int value);

    unsigned char m_unknown1d8[8];
    int m_state;           // +0x1e0: 0 loading, 1 ready, 2 playing
    int m_play_on_create;  // +0x1e4: play as soon as the movie is ready
    int m_value;           // +0x1e8: value played by m_play_on_create
    int m_suspend_on_end;     // +0x1ec: the end event sets flag 1 (suspended) instead of becoming ready
    std::vector<Handler> m_handlers;  // +0x1f0
};
}}}  // namespace XG::Game::Menu
