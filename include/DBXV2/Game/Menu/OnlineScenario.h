#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Menu/OsqArchive.h"
#include "Game/Menu/OsqDetail.h"
#include "Game/Menu/OsqViewParam.h"

namespace XG { namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Quest {
// Owner of the archive with the quest flow scripts. Opaque; GUESS: all names.
class OsqFlowScripts {
public:
    OsqFlowScripts();                     // 0x1408048b0
    ~OsqFlowScripts();                    // 0x140804950
    void Release();                       // 0x1408049c0
private:
    unsigned char m_unknown00[0x18];
};
}
namespace Menu {
class CmnMenuFade;
class FesReceptionState;
class OsqSound;

// RTTI names the class; it is out of scope and stays opaque.
class OsqReward {
public:
    OsqReward();                          // 0x140639ba0
    virtual ~OsqReward();                 // 0x140639bc0
    void sub_14063a6c0();                 // releases its files
private:
    unsigned char m_unknown08[0x18];
};

// The screen of the offline story quests: owns the map with the chapters (OsqArchive) and the
// page of one quest (OsqDetail). RTTI names Single<OnlineScenario> and OggyBase as the parents.
// Partial: the states that load, use the save data or show rewards are only declared.
// GUESS: all names.
class OnlineScenario : public Common::Procedure::Single<OnlineScenario>, public OggyBase {
public:
    // The owner answers the last two with Func630420 or Func630440.
    enum Decision { DECISION_NONE, DECISION_START, DECISION_MENU };

    explicit OnlineScenario(int quest);   // 0x14062e4b0
    OnlineScenario();                     // 0x14062e5e0
    ~OnlineScenario() override;           // 0x14062e710, ??_G 0x14062e870
    void vf09(float elapsed) override;    // 0x1406315e0, not part of this unit
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1406300f0
    void vf12() override;                 // 0x140630150, closes the screen

    void Request(int quest);              // 0x1406301c0, opens the quest once loaded
    void Request();                       // 0x140630250
    void Release();                       // 0x1406302e0
    int IsClosed();                       // 0x140630400
    void Func630420();                    // 0x140630420, the archive ends its choice
    void Func630440();                    // 0x140630440, the player chooses again
    void SetSound(OsqSound* sound);       // 0x140631390
    void Open(int quest);                 // 0x140631510, -1: the map
    int GetDecision();                    // folded: 0x1405f2c60
    int GetSelected();                    // folded: 0x1401c9940
    int IsLoaded();                       // folded: 0x1403bdbb0

private:
    enum { kFileCount = 1 };

    int GetQuestIndex(int number);        // 0x14062e990

    void StateChoose();                   // 0x140630460, the map
    void StateDetail();                   // 0x140630630, a quest chosen on the map
    void StateWaitAnswer();               // 0x1406307c0
    void StateSingleDetail();             // 0x1406308b0, a quest without the map
    void StateClose();                    // 0x140630990
    void StateWait();                     // 0x1406309f0
    void StateEndArchive();               // 0x1406312d0
    void sub_140630af0();                 // external states
    void sub_140630ef0();
    void sub_140630fb0();

    unsigned char m_unknown228[8];        // not initialized, as in CmnMenuFade
    int m_quest230;                       // number of the quest, -1: the map
    int m_is_open234;                     // opens when loaded
    int m_is_loading238;
    int m_is_loaded23c;
    int m_decision240;                    // see Decision
    int m_is_resumed244;
    int m_is_ended248;
    FesReceptionState* m_textures250;     // owned
    CmnMenuFade* m_fade258;               // owned
    int m_is_faded260;
    OggyBase* m_menu268;                  // owned
    OsqViewParam m_param270;
    OsqDetail m_detail15a0;
    OsqArchive m_archive2c70;
    OsqReward m_reward47b0;
    Quest::OsqFlowScripts m_scripts47d0;
    Battle::CharacterFileHandle* m_files47e8[kFileCount];  // owned
    OsqSound* m_sound47f0;                // not owned
};
static_assert(sizeof(OnlineScenario) == 0x4800, "member size in Event::Archive");
}}}  // namespace XG::Game::Menu
