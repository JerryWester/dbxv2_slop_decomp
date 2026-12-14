#pragma once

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

// GUESS: the character's account view (+0x40).
struct AttachAccount {
    int GetPadIndex() const;  // ICF 0x1400431a0 (called directly)

    void* m_vtable00;
};

struct AttachChara {
    int GetPlayerIndex();                         // sub_1407de420
    int IsSpawned();                              // sub_1407dea90
    void SetName(const char* name, int notify);   // sub_1407def40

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
    virtual void vf021();
    virtual void vf022();
    virtual void vf023();
    virtual void vf024();
    virtual void SetState(int state, int value);  // [25] +0xc8
    virtual void vf026();
    virtual void SetSubState(int state);          // [27] +0xd8
    virtual void vf028();
    virtual void vf029();
    virtual void vf030();
    virtual void vf031();
    virtual void vf032();
    virtual void vf033();
    virtual void vf034();
    virtual void vf035();
    virtual void vf036();
    virtual struct AttachBody* GetBody();   // [37] +0x128
    virtual void vf038();
    virtual void vf039();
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
    virtual void vf060();
    virtual void vf061();
    virtual void vf062();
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
    virtual void vf078();
    virtual void vf079();
    virtual void vf080();
    virtual void vf081();
    virtual void vf082();
    virtual void vf083();
    virtual void vf084();
    virtual int GetTeam();                  // [85] +0x2a8
    virtual void vf086();
    virtual int GetCharaCode();  // [87] +0x2b8
    virtual void vf088();
    virtual void SetMaster(int master);     // [89] +0x2c8
    virtual void vf090();
    virtual void vf091();
    virtual void vf092();
    virtual void vf093();
    virtual void vf094();
    virtual void vf095();
    virtual void vf096();
    virtual void vf097();
    virtual void vf098();
    virtual void vf099();
    virtual void vf100();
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
    unsigned char m_unknown048[0x2f8 - 0x48];
    // Attachment flags (+0x2f8). 0x2: power up active; 0x4: mastered;
    // 0x10: ?; 0x10000: regenerate active; 0x20000: powered up;
    // 0x40000: master notified; 0x80000: hypno related.
    unsigned int m_flags2f8;
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x308 - 0x300];
    float m_life308;
    unsigned char m_unknown30c[0x314 - 0x30c];
    float m_lifeMax314;
    unsigned char m_unknown318[0x468 - 0x318];
    unsigned int m_flags468;
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
