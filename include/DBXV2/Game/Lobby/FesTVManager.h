#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Lobby/CProc.h"
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include <memory>

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTexture;
}

namespace Game {
namespace Menu {
class FesTV;
class FesTVHUD;
}

namespace Lobby {

// GUESS: names. What the screen can show; plain data on the heap whose contents are not known here.
struct FesTVData52b330 { int m_unk0; };
struct FesTVData52b3a0 { int m_unk0; };
struct FesTVData52b280 { int m_unk0; };

// The festival screen of the lobby (maps 13 to 15) and of the battle stage 0x40: it shows a menu movie
// or, without data for one, a picture. RTTI: XG::Game::Lobby::FesTVManager, vtables 0x141088950 and
// 0x141088960. GUESS: the names of the methods and members.
class FesTVManager : public Singleton<FesTVManager>, public CProc<FesTVManager> {
public:
    FesTVManager();           // 0x1403ee1b0
    virtual ~FesTVManager();  // expanded in the deleting destructor 0x1403ee630

    void Draw(Eva::EmDrawContext* context);  // 0x1403ee6f0
    int IsScreenMap();                       // 0x1403ee750 uses no member
    int CanZoom();                           // 0x1403ee790
    int IsScreenStage();                     // 0x1403ee7b0 uses no member
    void Release();                          // 0x1403ee7d0
    void Restart();                          // 0x1403ee7e0
    // Takes over the data; at most one of the three is used.
    void Start(FesTVData52b330* data58, FesTVData52b3a0* data60, FesTVData52b280* data68, int use_hud);  // 0x1403ee820
    void Update();  // 0x1403ee8d0

    static void DrawPicture(int unused, Eva::EmDrawContext* context);  // 0x1403ee320

private:
    typedef int (FesTVManager::*Condition)();

    // The steps, in the order in which they run.
    void ProcRelease();      // 0x1403eeb00
    void ProcWaitPlace();    // 0x1403ef080
    void ProcCreateHud();    // 0x1403eea40
    void ProcCreateMovie();  // 0x1403ee8e0
    void ProcLoadPicture();  // 0x1403eec30
    void ProcMakePicture();  // 0x1403eecb0
    void ProcSetPicture();   // 0x1403eef80
    void ProcShow();         // 0x1403eef00
    void ProcRun();          // 0x1403eefe0

    Menu::FesTV* m_movie48;
    Menu::FesTVHUD* m_hud50;
    std::unique_ptr<FesTVData52b330> m_data58;
    std::unique_ptr<FesTVData52b3a0> m_data60;
    std::unique_ptr<FesTVData52b280> m_data68;
    Battle::CharacterFileTable m_files70;
    Eva::EmTexture* m_picture90;
    unsigned int m_sampler98;
    Condition m_conditionA0;  // whether the player still is at a place with the screen
    int m_use_hudB8;
};
static_assert(sizeof(FesTVManager) == 0xc0, "FesTVManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
