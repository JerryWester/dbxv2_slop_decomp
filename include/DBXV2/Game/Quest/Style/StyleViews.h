#pragma once

// GUESS: names. Local views of the battle and quest objects that the quest
// styles (Style::StyleHypnoBattle and its siblings) use; only the members
// they touch.

namespace XG {
namespace Game {
namespace Quest {

class QuestBGM;

namespace Style {

// A random source the character owns (+0x90).
struct StyleRandom {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual unsigned int Next();  // [3]
    virtual float NextFloat();    // [4]
};

struct StyleChara {
    virtual void vf000() = 0;
    virtual void vf001() = 0;
    virtual void vf002() = 0;
    virtual void vf003() = 0;
    virtual void vf004() = 0;
    virtual void vf005() = 0;
    virtual void vf006() = 0;
    virtual void vf007() = 0;
    virtual void vf008() = 0;
    virtual void vf009() = 0;
    virtual void vf010() = 0;
    virtual void vf011() = 0;
    virtual void vf012() = 0;
    virtual void vf013() = 0;
    virtual void vf014() = 0;
    virtual void vf015() = 0;
    virtual void vf016() = 0;
    virtual void vf017() = 0;
    virtual void vf018() = 0;
    virtual void vf019() = 0;
    virtual void vf020() = 0;
    virtual void vf021() = 0;
    virtual void vf022() = 0;
    virtual void vf023() = 0;
    virtual void vf024() = 0;
    virtual void vf025() = 0;
    virtual void vf026() = 0;
    virtual void vf027() = 0;
    virtual void vf028() = 0;
    virtual void vf029() = 0;
    virtual void vf030() = 0;
    virtual void vf031() = 0;
    virtual void vf032() = 0;
    virtual void vf033() = 0;
    virtual void vf034() = 0;
    virtual void vf035() = 0;
    virtual void vf036() = 0;
    virtual void vf037() = 0;
    virtual void vf038() = 0;
    virtual void vf039() = 0;
    virtual void vf040() = 0;
    virtual void vf041() = 0;
    virtual void vf042() = 0;
    virtual void vf043() = 0;
    virtual void vf044() = 0;
    virtual void vf045() = 0;
    virtual void vf046() = 0;
    virtual void vf047() = 0;
    virtual void vf048() = 0;
    virtual void vf049() = 0;
    virtual void vf050() = 0;
    virtual void vf051() = 0;
    virtual void vf052() = 0;
    virtual void vf053() = 0;
    virtual void vf054() = 0;
    virtual void vf055() = 0;
    virtual void vf056() = 0;
    virtual void vf057() = 0;
    virtual void vf058() = 0;
    virtual void vf059() = 0;
    virtual void vf060() = 0;
    virtual void vf061() = 0;
    virtual int IsDown() = 0;  // [62]

    void SetControl(int enable);  // sub_1400d9990

    unsigned char m_unknown0008[0x90 - 0x08];
    StyleRandom m_random90;
    unsigned char m_unknown0098[0x15c0 - 0x98];
    int m_state15c0;
    unsigned char m_unknown15c4[0x2300 - 0x15c4];
    int m_id2300;  // the character's quest cast index
};

// A character the quest placed (its cast).
struct StyleCast {
    virtual void vf000() = 0;
    virtual void vf001() = 0;
    virtual void vf002() = 0;
    virtual void vf003() = 0;
    virtual void vf004() = 0;
    virtual void vf005() = 0;
    virtual void vf006() = 0;
    virtual void vf007() = 0;
    virtual void vf008() = 0;
    virtual void vf009() = 0;
    virtual void vf010() = 0;
    virtual void vf011() = 0;
    virtual void vf012() = 0;
    virtual void vf013() = 0;
    virtual void vf014() = 0;
    virtual void vf015() = 0;
    virtual void vf016() = 0;
    virtual void vf017() = 0;
    virtual void vf018() = 0;
    virtual void vf019() = 0;
    virtual void vf020() = 0;
    virtual void vf021() = 0;
    virtual void Activate() = 0;                       // [22]
    virtual void vf023() = 0;
    virtual void vf024() = 0;
    virtual void vf025() = 0;
    virtual void vf026() = 0;
    virtual void vf027() = 0;
    virtual void vf028() = 0;
    virtual void vf029() = 0;
    virtual void vf030() = 0;
    virtual void vf031() = 0;
    virtual void vf032() = 0;
    virtual void vf033() = 0;
    virtual void vf034() = 0;
    virtual void vf035() = 0;
    virtual void vf036() = 0;
    virtual StyleChara* GetChara() = 0;                // [37]
    virtual void vf038() = 0;
    virtual void vf039() = 0;
    virtual void vf040() = 0;
    virtual void vf041() = 0;
    virtual void vf042() = 0;
    virtual void vf043() = 0;
    virtual void vf044() = 0;
    virtual void vf045() = 0;
    virtual void vf046() = 0;
    virtual void vf047() = 0;
    virtual void vf048() = 0;
    virtual void vf049() = 0;
    virtual void vf050() = 0;
    virtual void vf051() = 0;
    virtual void vf052() = 0;
    virtual void vf053() = 0;
    virtual void vf054() = 0;
    virtual void vf055() = 0;
    virtual void vf056() = 0;
    virtual void vf057() = 0;
    virtual void vf058() = 0;
    virtual void vf059() = 0;
    virtual void vf060() = 0;
    virtual void vf061() = 0;
    virtual void vf062() = 0;
    virtual void vf063() = 0;
    virtual void vf064() = 0;
    virtual void vf065() = 0;
    virtual void vf066() = 0;
    virtual void vf067() = 0;
    virtual void vf068() = 0;
    virtual void vf069() = 0;
    virtual void vf070() = 0;
    virtual void vf071() = 0;
    virtual void vf072() = 0;
    virtual void vf073() = 0;
    virtual void vf074() = 0;
    virtual void vf075() = 0;
    virtual void vf076() = 0;
    virtual void vf077() = 0;
    virtual void vf078() = 0;
    virtual void vf079() = 0;
    virtual void vf080() = 0;
    virtual void vf081() = 0;
    virtual void vf082() = 0;
    virtual void vf083() = 0;
    virtual void vf084() = 0;
    virtual int GetTeam() = 0;                         // [85]
    virtual void vf086() = 0;
    virtual int GetStage() = 0;                        // [87]
    virtual void vf088() = 0;
    virtual void vf089() = 0;
    virtual void vf090() = 0;
    virtual void vf091() = 0;
    virtual void vf092() = 0;
    virtual int IsBusy() = 0;                          // [93]
    virtual void vf094() = 0;
    virtual void vf095() = 0;
    virtual void vf096() = 0;
    virtual void vf097() = 0;
    virtual void vf098() = 0;
    virtual void vf099() = 0;
    virtual void vf100() = 0;
    virtual void vf101() = 0;
    virtual void vf102() = 0;
    virtual void vf103() = 0;
    virtual void vf104() = 0;
    virtual void vf105() = 0;
    virtual void vf106() = 0;
    virtual void vf107() = 0;
    virtual void vf108() = 0;
    virtual void vf109() = 0;
    virtual void vf110() = 0;
    virtual void vf111() = 0;
    virtual void vf112() = 0;
    virtual void vf113() = 0;
    virtual void vf114() = 0;
    virtual void vf115() = 0;
    virtual void vf116() = 0;
    virtual void vf117() = 0;
    virtual void vf118() = 0;
    virtual void vf119() = 0;
    virtual void vf120() = 0;
    virtual void vf121() = 0;
    virtual void vf122() = 0;
    virtual void vf123() = 0;
    virtual void vf124() = 0;
    virtual void vf125() = 0;
    virtual void Hit(int damage, int kind, float power, int flags, int attacker) = 0;  // [126]
    virtual void vf127() = 0;
    virtual void Reset(int a, int b, int c) = 0;       // [128]

    int IsPlayable();          // sub_1407ded20
    int GetIndex();            // sub_1407de420 (m_index2d4)
    int GetPlayerIndex();      // sub_1407de430
    int IsHidden();            // sub_1407de8c0
    int IsSpawned();           // sub_1407dea90
    void Provoke();            // sub_1407df800
    void SetHypnotized(int on);  // sub_1407df740
    void Release(int stage, int from);  // sub_1407df7d0
    void SetMode(int mode);    // sub_1407de3a0
    void SetMaster(int index);  // sub_1407dda60

    struct Ai {
        void SetTarget(int target);  // sub_140385160
    };

    unsigned char m_unknown008[0x40 - 0x08];
    Ai m_ai40;
    unsigned char m_unknown041[0x2dc - 0x41];
    int m_kind2dc;
    unsigned char m_unknown2e0[0x2f8 - 0x2e0];
    unsigned int m_flags2f8;
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x308 - 0x300];
    float m_power308;
    unsigned char m_unknown30c[0x36c - 0x30c];
    int m_timer36c;
    unsigned char m_unknown370[0x3a0 - 0x370];
    float m_power3a0;
};

struct StyleQuestMap {
    StyleCast* GetPlayerCast();          // sub_1407e3290
    int GetCount();                      // sub_1407e2eb0
    StyleCast* GetCast(int index);       // sub_1407e2e30
    unsigned int GetAllyCount();         // sub_1407e35b0
    StyleCast* GetAlly(unsigned int index);  // sub_1407e3530
};

struct StyleQuestScript {
    int IsRunning();  // sub_140771dd0
};

struct StyleQuestSystem {
    int GetCastCount() { return m_map960 == nullptr ? 0 : m_map960->GetCount(); }
    StyleCast* GetCast(int index) {
        if (m_map960 != nullptr && index >= 0 && index < m_map960->GetCount()) {
            return m_map960->GetCast(index);
        }
        return nullptr;
    }
    StyleCast* GetAlly(unsigned int index) {
        return m_map960 == nullptr ? nullptr : m_map960->GetAlly(index);
    }
    int IsScriptRunning() { return m_script908 != nullptr && m_script908->IsRunning(); }

    StyleCast* FindObject(int index);        // sub_14006a7a0
    StyleCast* FindPlayerCast(int player);   // sub_140233560

    unsigned char m_unknown000[0x908];
    StyleQuestScript* m_script908;
    unsigned char m_unknown910[0x950 - 0x910];
    QuestBGM* m_bgm950;
    unsigned char m_unknown958[0x960 - 0x958];
    StyleQuestMap* m_map960;
};

struct StyleLocal {
    int GetIndex();  // sub_140092050
};

struct StyleBattleSystem {
    StyleChara* GetPlayer(int index) {
        if (static_cast<unsigned int>(index) < 14) {
            return m_players3a58[index];
        }
        return nullptr;
    }
    StyleChara* GetLocalChara() {
        int index = m_local7c.GetIndex();
        return static_cast<unsigned int>(index) >= 14 ? nullptr : m_players3a58[index];
    }
    int IsGbbMode();  // ICF 0x140086cb0

    unsigned char m_unknown0000[0x7c];
    StyleLocal m_local7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    StyleChara* m_players3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_stage6f20;
};

// The battle's effect manager.
struct StyleEffects {
    void Stop(int index);  // sub_140068570
};
StyleEffects* GetStyleEffects();  // sub_140064940
StyleCast* FindQuestCast(StyleChara* chara);  // sub_1408147f0

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
