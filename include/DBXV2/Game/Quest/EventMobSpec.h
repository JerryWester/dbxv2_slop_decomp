#pragma once
// RTTI EventMobSpec (vtable dat_14110fc38): the stats and skill set an event
// quest gives one of its mobs (NPC fighters). A spec starts from the base
// record the quest data supplies (Load), takes script overrides through the
// many one-line setters, and is then applied to a fighter's battle
// parameters (ApplyStats) and skill list (ApplySkills).
//
// GUESS: names. The skill slot meanings come from the skill categories
// ApplySkills adds to each slot's id (sub_1402c5b70: 0 super, 1 ultimate,
// 2 evasive, 4 blast, 5 awoken). The stat meanings come from the battle
// parameter fields each stat is written to.

#include <cstring>
#include <string>

namespace XG {
namespace Game {
namespace Quest {

// Skill-id base of a skill category (0 super, 1 ultimate, 2 evasive,
// 4 blast, 5 awoken).
int sub_1402c5b70(int category);
int sub_1402900c0(int chara_id);       // nonzero for created (avatar) characters
int sub_140290000(const char* code);   // character code to id
int sub_140818df0(int flag);           // quest flag test
int sub_1408178f0();
int sub_1408174e0();
int sub_140816010();
int sub_140817390();
int sub_1408178a0();
int sub_1408158e0(int chara_id);
int sub_1408175a0();
int sub_140819690();
int sub_140819710();
void sub_140855fd0(int index, int kind, int value);
void sub_140183ff0(const char* format, ...);  // debug print

// The 0xc8-byte parameter block of a spec. A negative stat means "keep the
// value from the base record"; the rates multiply.
struct EventMobParam {
    EventMobParam() { Init(); }
    void Init();                              // 0x1407e5cf0
    void Copy(const EventMobParam& source);   // 0x1407e5e70: both skill sets take source's first set

    int m_type00;
    float m_stats04[16];   // hp, scale, ki, stamina, then the twelve combat stats
    float m_value44;       // copied to the battle parameter's +0x310
    short m_skills48[9];   // 4 supers, 2 ultimates, evasive, blast, awoken
    short m_skills5a[9];   // second skill set, same slots
    float m_rates6c[23];
};

// GUESS: name. The fighter battle parameters ApplyStats writes (0x340 bytes,
// see RaidSpawnParams).
struct EventMobBattleParam {
    unsigned char m_unknown000[0x50];
    float m_hpMax50;
    float m_hp54;
    unsigned char m_unknown058[0x04];
    float m_kiMax5c;
    float m_ki60;
    unsigned char m_unknown064[0x88 - 0x64];
    float m_stats88[4];
    float m_stats98[4];
    unsigned char m_unknown0a8[0xbc - 0xa8];
    float m_staminaMaxbc;
    float m_staminac0;
    unsigned char m_unknown0c4[0xd0 - 0xc4];
    float m_statd0;
    float m_statd4;
    unsigned char m_unknown0d8[0x12c - 0xd8];
    float m_stat12c;
    unsigned char m_unknown130[0x13c - 0x130];
    float m_stat13c;
    unsigned char m_unknown140[0x310 - 0x140];
    float m_value310;
    int m_values314[7];
    unsigned char m_unknown330[0x10];
};

// GUESS: name. The fighter setup ApplySkills writes.
struct EventMobSkillSet {
    int m_chara00;
    unsigned char m_unknown04[0x2c];
    int m_costume30;
    short m_skills34[18];
    unsigned char m_unknown58[0xb4 - 0x58];
    int m_partsb4;
    int m_partsb8;
};

// GUESS: name. The quest data record Load reads.
struct EventMobRecord {
    int m_value00;
    char m_code04[4];
    int m_costume08;
    int m_value0c;
    int m_type10;
    float m_stats14[8];
    float m_stats34[4];
    float m_stat44;
    float m_stats48[3];
    float m_value54;
    int m_value58;
    short m_skills5c[9];
    short m_value6e;
    int m_value70;
    int m_value74;
    short m_value78;
    short m_value7a;
    short m_value7c;
    short m_value7e;
    short m_value80;
};

class EventMobSpec {
public:
    // Base stats copied from the record; overrides and rates act on these.
    struct Base {
        Base() : m_fc(-1.0f), m_100(-1.0f) {
            Clear();
            ResetStats();
        }
        void Clear() {
            m_2c = -1;
            m_30 = 0;
            m_104 = 0;
            m_108 = 0;
            m_10c = -1;
            m_10e = -1;
            m_110 = -1;
            m_114 = -1;
            m_param.Init();
        }
        void ResetStats() {
            m_stats118[0] = 300.0f;
            m_stats118[1] = 300.0f;
            m_stats118[2] = 300.0f;
            m_stats118[3] = 1.0f;
            m_stats118[4] = 1.0f;
            m_stats118[5] = 1.0f;
            m_stats118[6] = 1.0f;
            m_stats118[7] = 1.0f;
            m_stats118[8] = 1.0f;
            m_stats118[9] = 1.0f;
            m_stats118[10] = 1.0f;
            m_stats118[11] = 1.0f;
            m_stats118[12] = 1.0f;
            m_stats118[13] = 1.0f;
            m_stats118[14] = 1.0f;
        }

        int m_2c;
        int m_30;
        EventMobParam m_param;  // +0x34
        float m_fc;
        float m_100;
        int m_104;
        int m_108;
        short m_10c;
        short m_10e;
        int m_110;
        short m_114;
        float m_stats118[15];  // hp, ki, stamina, then the twelve combat stats
    };

    EventMobSpec();             // 0x1407e5a30
    virtual ~EventMobSpec();    // 0x1407e5c80, deleting 0x1407e5ca0

    void ClampForRaid(EventMobBattleParam* param);   // 0x1407e6070
    void* GetQuestChara();                           // 0x1407e6100
    const wchar_t* GetName();                        // 0x1407e6120
    float GetScale();                                // 0x1407e6150
    void SetStats(const EventMobBattleParam* param); // 0x1407e6350
    void ResetOverride();                            // 0x1407e6410
    void SetQuestChara(int id);                      // 0x1407e6540
    void SetChara(int code, int costume);            // 0x1407e66a0
    void GetPoolStats(float* hp, float* stamina, float* ki);  // 0x1407e6760
    void ApplyStats(EventMobBattleParam* param, int keepStamina, int scaled,
                    int fixedStamina, int resetStamina, int flags);  // 0x1407e68d0
    void LoadParts(int alternate);                   // 0x1407e7250
    int Load(const EventMobRecord* record, int level);  // 0x1407e7350
    void ApplySkills(EventMobSkillSet* skills, int unlocked, int keep, int avatar);  // 0x1407e7920
    void ApplySubSkills(EventMobSkillSet* skills);   // 0x1407e7f40
    int ReplaceSkill(int slot, int skill);           // 0x1407e81a0

    int GetType();
    int GetQuestCharaId();  // ICF 0x140046ee0: m_questChara28
    char* GetCode();        // ICF 0x14004b9b0: m_code08
    int GetChara();         // ICF 0x1400431a0: m_chara0c
    int GetCostume();       // ICF 0x1400433d0: m_costume10
    int GetParts();         // ICF 0x1401131a0: m_parts1c
    void SetParts(int parts);  // ICF 0x140385160
    int GetParts20();       // ICF 0x1402a6bb0: m_parts20
    float GetValue24();     // ICF 0x1402a6b50: m_value24
    int GetValue14();       // ICF 0x1400431e0: m_value14
    int HasChara();         // ICF 0x14007d150: m_chara0c >= 0
    int GetValue18();       // ICF 0x14017aae0: m_value18
    void SetStat2(float value);  // 0x1407e66f0
    void SetScaled(int scaled) { m_scaled240 = scaled; }
    float GetStat6();
    float GetStat7();
    float GetStat8();
    float GetStat9();
    float GetStat10();
    float GetStat11();
    float GetStat12();
    float GetStat13();
    float GetStat14();
    float GetStat15();
    short GetSkill0();
    short GetSkill1();
    short GetSkill2();
    short GetSkill3();
    short GetSkill4();
    short GetSkill5();
    short GetSkill6();
    short GetSkill7();
    short GetSubSkill0();
    short GetSubSkill1();
    short GetSubSkill2();
    short GetSubSkill3();
    short GetSubSkill4();
    short GetSubSkill5();
    short GetSubSkill6();
    short GetSubSkill7();
    short GetSubSkill8();

    void SetType(int type);
    void SetStat0(float value);
    void SetStat3(float value);
    void SetStat4(float value);  // ICF 0x140109a80
    void SetStat5(float value);  // ICF 0x1400d95d0
    void SetStat6(float value);
    void SetStat7(float value);
    void SetStat8(float value);
    void SetStat9(float value);
    void SetStat10(float value);
    void SetStat11(float value);
    void SetStat12(float value);
    void SetStat13(float value);
    void SetStat14(float value);
    void SetStat15(float value);
    void SetValue(float value);
    void SetSkill0(short skill);
    void SetSkill1(short skill);
    void SetSkill2(short skill);
    void SetSkill3(short skill);
    void SetSkill4(short skill);
    void SetSkill5(short skill);
    void SetSkill6(short skill);
    void SetSkill7(short skill);
    void SetSkill8(short skill);
    void SetSubSkill0(short skill);
    void SetSubSkill1(short skill);
    void SetSubSkill2(short skill);
    void SetSubSkill3(short skill);
    void SetSubSkill4(short skill);
    void SetSubSkill5(short skill);
    void SetSubSkill6(short skill);
    void SetSubSkill7(short skill);
    void SetSubSkill8(short skill);
    void SetRate0(float rate);
    void SetRate1(float rate);
    void SetRate2(float rate);
    void SetRate3(float rate);
    void SetRate4(float rate);
    void SetRate5(float rate);
    void SetRate6(float rate);
    void SetRate7(float rate);
    void SetRate8(float rate);
    void SetRate9(float rate);
    void SetRate10(float rate);
    void SetRate11(float rate);
    void SetRate12(float rate);
    void SetRate13(float rate);
    void SetRate14(float rate);

private:
    int SubSkill(int slot, int category);
    void RestoreOverride() {
        m_override.Init();
        m_override.Copy(m_base.m_param);
    }
    void Reset() {
        memset(m_code08, 0, sizeof(m_code08));
        m_base.Clear();
        m_override.Init();
        m_base.ResetStats();
    }

    char m_code08[4];
    int m_chara0c = -1;
    int m_costume10 = -1;
    int m_costume14 = -1;
    int m_value18 = 0;
    int m_parts1c = -1;
    int m_parts20 = 0;
    float m_value24 = -1.0f;
    int m_questChara28 = -1;
    Base m_base;               // +0x2c
    EventMobParam m_override;  // +0x154
    std::wstring m_name220;
    int m_scaled240 = 0;
    int m_noParts244 = 0;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
