#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Job/Helper.h"
#include <cstddef>
#include "XG/Monitor.h"
#include <string>
#include <vector>

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Common {
namespace Message {
struct MsgData;
}
}  // namespace Common
namespace Menu {
class Talk;
}

namespace Quest {

class QuestTalkFile;

// GUESS: names. The 0x50-byte talk panel (ctor sub_1407be8b0); all methods
// are external and their meanings unrecovered.
class BattleTalkPanel {
public:
    BattleTalkPanel();
    virtual ~BattleTalkPanel();
    void Reset();          // 0x14001f580 (empty; folded with ICharaState::vf04)
    int IsReady();         // 0x14001fa10 (folded)
    void Update();         // 0x1407bf520
    int IsFinished();      // 0x1407bea90
    void Advance();        // 0x1407beaa0
    int GetResult();       // 0x140046ee0 (folded with ao::CSysMsg::GetResult)
    void Close();          // 0x1407bea40
    void SetChoiceText(int index, const void* text);  // 0x1407bed50
    void sub_1407bed40();
    void SetVisible(int visible);  // 0x1401f2630 (folded)
    void Open(const Common::Message::MsgData* messages, int line, int choices, int state,
              int speaker, int costume, int image, const wchar_t* name, int cast);  // 0x1407bed60
    Menu::Talk* GetTalk() const { return m_talk08; }
private:
    Menu::Talk* m_talk08;
    unsigned char m_opaque10[0x40];
};

class QuestBattleTalk : public Menu::OggyBaseSe {
public:
    QuestBattleTalk();
    virtual ~QuestBattleTalk();
    void vf02(Job::HandlePrefix* job) override;
    void vf03() override;
    void vf04() override;
    void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* ctx) override;

    // GUESS: names from what the bodies do.
    int GetState() const { return m_state208; }
    void NextEntry();                      // 0x1407b5410 next message of the talk
    void Stop(int advance, int stop_voice);  // 0x1407b5800
    static int FindVoiceSheet(std::string cue);  // 0x1407b5a80
    void GetLookOfFighter(int speaker, int* costume, int* face, int fixed);  // 0x1407b5e30
    void GetLookOfCast(int cast, int speaker, int* costume, int* face, int fixed);  // 0x1407b5f70
    static const QuestTalkFile* GetTalkFile();  // 0x1407b6030
    int GetSelected();                     // 0x1407b6050
    int GetChoiceCount(int choice);        // 0x1407b6070
    int FindLine(const char* name);        // 0x1407b6210
    const char* GetCueName(int table, const char* name);  // 0x1407b6270
    int IsFree();                          // 0x1407b64a0 the panel shows nothing
    int IsChoiceMade(int talk);            // 0x1407b64c0
    int IsTalkFinished(int talk);          // 0x1407b64f0
    int IsStockLineFinished(int line);     // 0x1407b6520
    int IsShowing(int state);              // 0x1407b6550
    void PlayVoice(int table, int line, int notify);  // 0x1407b65a0
    void AddFinishedTalk(int talk);        // 0x1407b6770
    void sub_1407b67b0();
    void SetChoiceText(int index, int table, int line, int page);  // 0x1407b67d0
    void StartNpcTalk(int talk, int line, int cast, int value);  // 0x1407b6870
    void StartGreeting(int cast);          // 0x1407b6ae0
    void Show(int table, int line, int choices, int state, int speaker, int costume, int face,
              int cast);                   // 0x1407b6bb0
    void Start(int table, int talk, int state, int line, int speaker, int costume, int face,
               int cast, int value, int entry);  // 0x1407b7090
    void StartStockLine(int line);         // 0x1407b7550
    void SetVisible(int visible);          // 0x1407b7940
    void UpdateChoice();                   // 0x1407b7d40

private:
    // An NPC talk that ended, with the value of its start.
    struct FinishedChoice {
        int talk;
        int value;
    };
    static const Common::Message::MsgData* GetMessages(int table);
    static int FindLineIn(int table, const char* name);
    static const Common::Message::MsgData* GetCueNames(int table);

    Job::HandlePrefix* m_job1f0;          // 0x1f0 draw job submitted by vf03
    int m_talk1f8;                        // talk that runs, in the talk file
    int m_choice1fc;                      // choice that runs
    int m_entry200;                       // next message of the talk
    int m_state204;                       // 0x204 current talk state, -1 idle
    int m_state208;                       // 0x208 previous state
    unsigned char m_pad20c[0x04];
    BattleTalkPanel* m_panel;             // 0x210 owned
    unsigned int m_flags218;
    int m_choiceStep21c;                  // 0 shown, 1 answer shown, 2 without an answer
    int m_hasVoice220;
    int m_voiceSheet224;
    int m_cast228;
    int m_talkId22c;                      // goes to m_vec248 at the end
    int m_choiceId230;                    // goes to m_vec260 at the end
    int m_npc234;
    int m_npcValue238;
    int m_stockLine23c;                   // goes to m_vec278 at the end
    float m_timer240;
    std::vector<int> m_vec248;       // 0x248..0x25f
    std::vector<FinishedChoice> m_vec260;  // 0x260..0x277
    std::vector<int> m_vec278;       // 0x278..0x28f
    int m_priority290;               // 0x290 draw priority user
    unsigned char m_pad294[0x04];
    Monitor m_monitor;               // 0x298..0x2bf
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
