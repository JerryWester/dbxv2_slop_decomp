#pragma once
// XG::Game::Demo::MainSystem: the demo (cutscene) system singleton.
#include "Game/Demo/Player.h"
#include "XG/Heap.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Demo {

class MainSystem : public XG::Singleton<MainSystem> {
public:
    // GUESS: names of the states and of all methods.
    enum State {
        STATE_NONE = 0,
        STATE_REQUEST_FILE = 1,
        STATE_LOAD = 2,
        STATE_WAIT_LOADED = 3,
        STATE_READY = 4,
        STATE_PLAY = 5,
        STATE_END = 6
    };
    // Where a cutscene plays.
    enum Place {
        PLACE_BATTLE = 0,
        PLACE_LOBBY = 1,
        PLACE_OTHER = 2,
        PLACE_GIVEN = 3  // Initialize got a number
    };

    MainSystem();  // 0x1403791b0
    // Only the deleting destructor exists in the image (0x140379220), so the
    // destructor is inline. It releases the owned object when active.
    virtual ~MainSystem() {
        if (m_active08 != 0) {
            if (m_player18 != nullptr) {
                delete m_player18;
                m_player18 = nullptr;
            }
            m_isPlaying0c = 0;
            m_place10 = 0;
            m_active08 = 0;
            m_state20 = STATE_NONE;
            m_unk24 = 0;
            m_unk28 = nullptr;
        }
    }

    void CreatePlayer(const PlayParam& param);  // 0x1403792c0
    void End();                                 // 0x140379360
    void Update();                              // 0x140379370
    void Finalize();                            // 0x140379440
    int GetPlace() const;                       // 0x1403794b0, a Place
    void Initialize(int place);                 // 0x1403794f0
    int IsFinished() const;                     // 0x140379540, folded
    int IsReady() const;                        // 0x140379550, also without a player
    int IsPaused() const;                       // 0x1403795a0
    void SetPaused(int paused);                 // 0x1403795b0
    void Start();                               // 0x1403795c0
    int sub_140379600();                        // not read

    int m_active08;
    int m_isPlaying0c;
    int m_place10;
    Player* m_player18;
    int m_state20;
    int m_unk24;
    void* m_unk28;
};
static_assert(sizeof(MainSystem) == 0x30, "observed field extent");

inline Player* Player::GetCurrent() { return MainSystem::GetInstancePtr()->m_player18; }

}  // namespace Demo
}  // namespace Game
}  // namespace XG
