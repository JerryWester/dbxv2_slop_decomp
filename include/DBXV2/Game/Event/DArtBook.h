#pragma once
#include "XG/SingletonObj.h"
#include "Game/Common/System/ResetManager.h"
#include "Game/Event/IPhase.h"
#include "XG/Singleton.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: view of a track in the list of the art book. The meaning of the value
// is open; tracks with 9 and 11 get another button guide.
struct DArtSoundTrackView {
    int unknown00;
    int value04;
    int IsOther() const { return !(value04 == 9 || value04 == 11); }
};

// Sounds of the art book (vtable 0x1410a9ff0). GUESS: method names.
class MenuDArtSound : public Singleton<MenuDArtSound> {
public:
    virtual ~MenuDArtSound();  // 0x1404db350

    void Release();            // 0x1404dbc00
    void Update(float delta);  // 0x1404dbd90
    void sub_1404dbbf0();      // GUESS: ends the preview; the body is not read
    // GUESS: the list of the tracks; folded with other getters of a member.
    std::vector<DArtSoundTrackView*>& sub_1403d0e40();
    // GUESS: stops the music of the book, fading for this many milliseconds.
    void sub_1404dbd50(int milliseconds);
};

}  // namespace Menu

namespace Event {

// GUESS: global services whose refresh hook is an empty, folded member (0x14001f580).
struct EditService {
    void Refresh();
};
extern EditService* g_141568330;
extern EditService* g_141568338;

// Phase of the digital art book (vtable 0x140fd8fc0). GUESS: member and method
// names.
class DArtBook : public IPhase {
public:
    // Event factory (referenced from the creator table).
    static IPhase* Create(int mode);

    DArtBook()
        : m_menu(nullptr), m_reset_locked(0), m_finished(0), m_next_phase(-1), m_state(nullptr), m_singletons(nullptr) {}
    virtual ~DArtBook() {
        if (SingletonObjList* list = m_singletons) {
            delete list;
            m_singletons = nullptr;
        }
        Finish();
    }
    virtual void Start();  // 0x140396f30: uses the save system, not written
    virtual void Update();
    virtual int IsFinished();  // folded: 0x1400431e0
    // Inline: the destructor contains it.
    virtual void Finish() {
        if (m_finished == 0) {
            g_141568338->Refresh();
            g_141568330->Refresh();
        }
        m_finished = 1;
        if (m_menu != nullptr) {
            delete m_menu;
            m_menu = nullptr;
        }
        if (m_reset_locked != 0) {
            Common::System::ResetManager::GetInstance()->SetPermission(1);
            m_reset_locked = 0;
        }
        if (Menu::MenuDArtSound* sound = Menu::MenuDArtSound::GetInstancePtr()) sound->Release();
    }
    virtual int GetNextPhase();

private:
    typedef void (DArtBook::*State)();

    IPhase* m_menu;                  // +0x08 the menu; only its destructor is known
    int m_reset_locked;              // +0x10 the reset of the game is forbidden
    int m_finished;                  // +0x14
    int m_next_phase;                // +0x18 -1: not decided
    State m_state;                   // +0x20
    SingletonObjList* m_singletons;  // +0x28 what the menu needs, deleted last to first
};
static_assert(sizeof(DArtBook) == 0x30, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
