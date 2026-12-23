#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Lobby/CLobbyStatueChara.h"
#include "Game/Lobby/CProc.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/ILobbyCharaManager.h"
#include "Game/Lobby/LobbyCharaEntry.h"

namespace XG {
namespace DynToon {
class DynToonPropertyBundle;
}

namespace Game {
namespace Lobby {

// GUESS: name. One of the four places for a statue.
struct LobbyStatuePlace {
    LobbyStatuePlace() : m_chara00(nullptr), m_id08(-1), m_changed0c(0), m_state10(6) {}

    ILobbyChara* m_chara00;
    int m_id08;       // the number in the manager, -1: none
    int m_changed0c;  // the scale has to be taken over
    int m_state10;    // 5, 6 after the start
};
static_assert(sizeof(LobbyStatuePlace) == 0x18, "LobbyStatuePlace size");

// GUESS: name. An entry the manager owns.
struct LobbyStatueEntry {
    LobbyStatueEntry() : m_entry(nullptr) {}

    LobbyCharaEntry* m_entry;
};

// GUESS: name. The contents of data/stage/PLBY/PLBY_stt.gsp; the short form
// ends after the first vector.
struct LobbyStatueParams {
    float m_scale00[2];
    Eva::EmVector m_unk10;
    Eva::EmVector m_unk20;
};
static_assert(sizeof(LobbyStatueParams) == 0x30, "LobbyStatueParams size");

// XG::Game::Lobby::CLobbyStatueManager, vtables 0x1410a2860, 0x1410a28f8 and
// 0x1410a2908. Keeps the four statues of the lobby; a step of CProc loads the
// files while a map with statues is shown. Method names are GUESSES.
class CLobbyStatueManager : public ILobbyCharaManager, public CSingleton<CLobbyStatueManager>, public CProc<CLobbyStatueManager> {
public:
    CLobbyStatueManager();                                    // 0x1404b17a0
    virtual ~CLobbyStatueManager();                           // 0x1404b1bf0, not reviewed
    virtual void Initialize(unsigned int capacity) override;  // 0x1404b23a0
    virtual void vf03() override;                             // 0x1404b22b0
    virtual void Clear() override;                            // 0x1404b2620
    virtual void RemoveFinished() override;                   // 0x1404b2760

    void ReleaseEntries();                 // 0x1404b2230
    const char* GetPlaceName(int index);   // 0x1404b2370 0..3, -1: the effect at the entrance
    void ReleaseStatue(int index);         // 0x1404b2570
    void Restart();                        // 0x1404b26e0
    int GetNextPhase();                    // 0x1404b2790 1, 2, 3 in turn
    void ShowEffect(int show, int index);  // 0x1404b2c40
    void sub_1404b2f80();                  // 0x1404b2f80, not reviewed

private:
    // The steps, in the order in which they follow each other.
    void ProcWaitForMap();      // 0x1404b2bd0
    void ProcRequestFiles();    // 0x1404b28b0
    void ProcLoadToon();        // 0x1404b2b00
    void ProcLoadParams();      // 0x1404b2970
    void ProcWaitForLeaving();  // 0x1404b2840
    void ProcReleaseFiles();    // 0x1404b27c0

    float m_scale598[2];                       // +0x598
    LobbyStatuePlace m_places5a0[4];           // +0x5a0
    int m_effects600[4];                       // +0x600 1 or 3: an effect can be shown at the place
    LobbyStatueEntry m_entries610[18];         // +0x610
    Battle::CharacterFileTable m_toonFile6a0;  // +0x6a0
    DynToon::DynToonPropertyBundle* m_toon6c0; // +0x6c0
    int m_hasParamFile6c8;                     // +0x6c8
    unsigned char m_pad6cc[0x4];
    Battle::CharacterFileTable m_paramFile6d0; // +0x6d0
    int m_unk6f0;                              // +0x6f0
    unsigned char m_pad6f4[0xc];
    LobbyStatueParams m_params700;             // +0x700
    int m_unk730;                              // +0x730 600
    int m_unk734;                              // +0x734
    unsigned char m_pad738[0x8];
};
static_assert(sizeof(CLobbyStatueManager) == 0x740, "CLobbyStatueManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
