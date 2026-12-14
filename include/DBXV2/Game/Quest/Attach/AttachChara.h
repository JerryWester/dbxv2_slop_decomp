#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// GUESS: a view of the battle character the attachments act on, with only
// the virtual slots and fields they use. Slot names are GUESSes.
// GUESS: the battle body of a quest character (its state at +0x15c0).
struct AttachBody {
    unsigned char m_unknown0000[0x15c0];
    int m_state15c0;
};

// GUESS: the character's account and status view (+0x40). The twelve
// status values are copied between characters by AttachHypno; the setters
// ignore negative values and the last two clamp to g_141112ee0.
extern float g_141112ee0;

struct AttachAccount {
    int GetPadIndex() const;  // ICF 0x1400431a0 (called directly)
    int GetSkin();            // shared_vfunc_14017aae0 (called directly)

    float GetStatus00();   // sub_140107460
    float GetStatus01();   // sub_1400c8be0
    float GetStatus02();   // sub_1407e6290
    float GetStatus03();   // sub_1407e62b0
    float GetStatus04();   // sub_1407e61c0
    float GetStatus05();   // sub_1407e60f0
    float GetStatus06();   // sub_1407e61f0
    float GetStatus07();   // sub_1407e6280
    float GetStatus08();   // sub_1407e62a0
    float GetStatus09();   // sub_1407e61b0
    float GetStatus10();   // sub_1407e61e0
    float GetStatus11();   // sub_1407e6140
    void SetStatus00(float value);  // sub_1407e6450
    void SetStatus01(float value);  // sub_1407e64e0
    void SetStatus02(float value);  // sub_1407e6500
    void SetStatus03(float value);  // sub_1407e6520
    void SetStatus04(float value);  // sub_1407e6490
    void SetStatus05(float value);  // sub_1401c43a0
    void SetStatus06(float value);  // sub_1407e64d0
    void SetStatus07(float value);  // sub_1407e64f0
    void SetStatus08(float value);  // sub_1407e6510
    void SetStatus09(float value);  // sub_1407e6480
    void SetStatus10(float value);  // sub_1407e64c0
    void SetStatus11(float value);  // sub_1407e6460

    void* m_vtable00;
};

struct AttachChara {
    int GetPlayerIndex();                         // sub_1407de420
    int IsSpawned();                              // sub_1407dea90
    void SetName(const char* name, int notify);   // sub_1407def40
    int IsActionDone();                           // sub_1407de8c0
    int IsDown();                                 // sub_1407dea00
    int IsLeaving();                              // sub_1407ded20
    void ResetMotion();                           // sub_1407dfa90
    void SetGuard(int guard);                     // sub_1407dfc20
    void Warp(int stage, int flag);               // sub_1407dee50
    int IsBusy();                                 // sub_1407de510
    int IsActionReady();                          // sub_1407de960
    void StandUp();                               // sub_1407dddb0

    virtual void vf000();
    virtual void vf001();
    virtual void vf002();
    virtual void vf003();
    virtual void vf004();
    virtual void vf005();
    virtual void vf006();
    virtual void vf007();
    virtual void vf008();
    virtual void vf009();
    virtual void vf010();
    virtual void vf011();
    virtual void vf012();
    virtual void vf013();
    virtual void vf014();
    virtual void vf015();
    virtual void vf016();
    virtual void SetAction(int action, int arg);  // [17] +0x88
    virtual void vf018();
    virtual void vf019();
    virtual void vf020();
    virtual void JoinAlly();     // [21] +0xa8
    virtual void JoinEnemy();    // [22] +0xb0
    virtual void vf023();
    virtual void vf024();
    virtual void SetState(int state, int value);  // [25] +0xc8
    virtual void ClearState(int state);  // [26] +0xd0
    virtual void SetSubState(int state);          // [27] +0xd8
    virtual void StopAction();   // [28] +0xe0
    virtual void vf029();
    virtual void vf030();
    virtual void vf031();
    virtual void vf032();
    virtual void vf033();
    virtual void vf034();
    virtual void SetTeamSide(int side);  // [35] +0x118
    virtual void vf036();
    virtual struct AttachBody* GetBody();   // [37] +0x128
    virtual void vf038();
    virtual void SetTarget(int target);  // [39] +0x138
    virtual void vf040();
    virtual void vf041();
    virtual void vf042();
    virtual void vf043();
    virtual void vf044();
    virtual void vf045();
    virtual void vf046();
    virtual void vf047();
    virtual void vf048();
    virtual void vf049();
    virtual void vf050();
    virtual void vf051();
    virtual void vf052();
    virtual void vf053();
    virtual void vf054();
    virtual void vf055();
    virtual void vf056();
    virtual void vf057();
    virtual void vf058();
    virtual void vf059();
    virtual void SetPose(int kind, int motion, Eva::EmVector* pos, Eva::EmVector* dir);  // [60] +0x1e0
    virtual void MoveTo(int node);       // [61] +0x1e8
    virtual void SetGoal(int code);      // [62] +0x1f0
    virtual void vf063();
    virtual void vf064();
    virtual void vf065();
    virtual void vf066();
    virtual void vf067();
    virtual void vf068();
    virtual void vf069();
    virtual void vf070();
    virtual void vf071();
    virtual void vf072();
    virtual void vf073();
    virtual void vf074();
    virtual void vf075();
    virtual void vf076();
    virtual void vf077();
    virtual int IsEventControlled();     // [78] +0x270
    virtual void vf079();
    virtual void vf080();
    virtual void vf081();
    virtual void vf082();
    virtual void vf083();
    virtual void vf084();
    virtual int GetTeam();                  // [85] +0x2a8
    virtual void vf086();
    virtual int GetCharaCode();  // [87] +0x2b8
    virtual void SetMode(int mode);      // [88] +0x2c0
    virtual void SetMaster(int master);     // [89] +0x2c8
    virtual void vf090();
    virtual int IsPlayerSide();          // [91] +0x2d8
    virtual void vf092();
    virtual int IsLocal();               // [93] +0x2e8
    virtual void vf094();
    virtual void vf095();
    virtual void vf096();
    virtual void vf097();
    virtual void vf098();
    virtual void vf099();
    virtual void SetSkin(int skin);      // [100] +0x320
    virtual void vf101();
    virtual void vf102();
    virtual void vf103();
    virtual void vf104();
    virtual void vf105();
    virtual void vf106();
    virtual void vf107();
    virtual void vf108();
    virtual void vf109();
    virtual void vf110();
    virtual void vf111();
    virtual void vf112();
    virtual void vf113();
    virtual void vf114();
    virtual void vf115();
    virtual void vf116();
    virtual void vf117();
    virtual void vf118();
    virtual void vf119();
    virtual void vf120();
    virtual void vf121();
    virtual void vf122();
    virtual void vf123();
    virtual void vf124();
    virtual void vf125();
    virtual void vf126();
    virtual void vf127();
    virtual void PlayEffect(int id, int arg1, int arg2);  // [128] +0x400

    unsigned char m_unknown008[0x40 - 0x8];
    AttachAccount m_account40;
    unsigned char m_unknown048[0x2d8 - 0x48];
    int m_role2d8;
    int m_kind2dc;
    unsigned char m_unknown2e0[0x2f8 - 0x2e0];
    // Attachment flags (+0x2f8). 0x2: power up active; 0x4: mastered;
    // 0x10: ?; 0x10000: regenerate active; 0x20000: powered up;
    // 0x40000: master notified; 0x80000: hypno related.
    unsigned int m_flags2f8;
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x308 - 0x300];
    float m_life308;
    unsigned char m_unknown30c[0x314 - 0x30c];
    float m_lifeMax314;
    unsigned char m_unknown318[0x354 - 0x318];
    int m_class354;
    int m_state358;
    unsigned char m_unknown35c[0x384 - 0x35c];
    int m_move384;
    unsigned char m_unknown388[0x3a0 - 0x388];
    float m_lifeSaved3a0;
    unsigned char m_unknown3a4[0x3fc - 0x3a4];
    int m_skin3fc;
    unsigned char m_unknown400[0x468 - 0x400];
    unsigned int m_flags468;
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
