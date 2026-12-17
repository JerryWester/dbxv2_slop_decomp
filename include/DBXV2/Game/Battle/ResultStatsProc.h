#pragma once
#include <string>
#include <vector>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// 0x14-byte item drop entry appended to result drop vectors (+0xd0/+0xe8/+0x148/+0x160/+0x178/+0x190).
// GUESS: names.
struct ResultDropItem20 {
    int m_type00;       // +0x00
    int m_id04;         // +0x04
    int m_count08;      // +0x08
    int m_playerIdx0c;  // +0x0c
    int m_flag10;       // +0x10
};
static_assert(sizeof(ResultDropItem20) == 0x14, "ResultDropItem20 size");

// 0x30-byte equipment/skill drop entry appended to result equip vectors (+0x118/+0x130).
// GUESS: names.
struct ResultDropEquip30 {
    int m_val00;          // +0x00
    int m_val04;          // +0x04
    int m_val08;          // +0x08
    int m_val0c;          // +0x0c
    std::string m_str10;  // +0x10
};
static_assert(sizeof(ResultDropEquip30) == 0x30, "ResultDropEquip30 size");

struct ResultStatTable;
struct ResultStatsData;

// RTTI ResultStatsProc (vtable 0x140f96428, 1 slot, 0x08 bytes):
// evaluates battle result bonus/achievement stat conditions against the loaded
// stats table and provides battle result drop, bonus-rate, voice, and stat helpers.
// GUESS: method and struct names.
class ResultStatsProc {
public:
    ResultStatsProc();             // 0x14023cdf0
    virtual ~ResultStatsProc() {}  // deleting 0x14023ce00

    int CheckStatThreshold(int entryIndex, int value);  // 0x14023ce40

    int Check_cec0(int entryIndex);  // 0x14023cec0
    int Check_cef0(int entryIndex);  // 0x14023cef0
    int Check_cf60(int entryIndex);  // 0x14023cf60
    int Check_cfd0(int entryIndex);  // 0x14023cfd0
    int Check_d040(int entryIndex);  // 0x14023d040
    int Check_d070(int entryIndex);  // 0x14023d070
    int Check_d0a0(int entryIndex);  // 0x14023d0a0
    int Check_d110(int entryIndex);  // 0x14023d110
    int Check_d130(int entryIndex);  // 0x14023d130
    int Check_d230(int entryIndex);  // 0x14023d230
    int Check_d2c0(int entryIndex);  // 0x14023d2c0
    int Check_d2f0(int entryIndex);  // 0x14023d2f0
    int Check_d360(int entryIndex);  // 0x14023d360
    int Check_d390(int entryIndex);  // 0x14023d390
    int Check_d400(int entryIndex);  // 0x14023d400
    int Check_d470(int entryIndex);  // 0x14023d470
    int Check_d490(int entryIndex);  // 0x14023d490
    int Check_d4c0(int entryIndex);  // 0x14023d4c0
    int Check_d530(int entryIndex);  // 0x14023d530
    int Check_d5a0(int entryIndex);  // 0x14023d5a0
    int Check_d610(int entryIndex);  // 0x14023d610
    int Check_d630(int entryIndex);  // 0x14023d630
    int Check_d730(int entryIndex);  // 0x14023d730
    int Check_d760(int entryIndex);  // 0x14023d760
    int Check_d790(int entryIndex);  // 0x14023d790
    int Check_d7b0(int entryIndex);  // 0x14023d7b0
    int Check_d7d0(int entryIndex);  // 0x14023d7d0
    int Check_d800(int entryIndex);  // 0x14023d800
    int Check_d820(int entryIndex);  // 0x14023d820
    int Check_d850(int entryIndex);  // 0x14023d850
    int Check_d880(int entryIndex);  // 0x14023d880
    int Check_d8f0(int entryIndex);  // 0x14023d8f0
    int Check_d960(int entryIndex);  // 0x14023d960
    int Check_d990(int entryIndex);  // 0x14023d990
    int Check_da00(int entryIndex);  // 0x14023da00
    int Check_da30(int entryIndex);  // 0x14023da30
    int Check_daa0(int entryIndex);  // 0x14023daa0
    int Check_dad0(int entryIndex);  // 0x14023dad0
    int Check_db00(int entryIndex);  // 0x14023db00
    int Check_db30(int entryIndex);  // 0x14023db30
    int Check_db50(int entryIndex);  // 0x14023db50
    int Check_db70(int entryIndex);  // 0x14023db70
    int Check_db90(int entryIndex);  // 0x14023db90
    int Check_dbc0(int entryIndex);  // 0x14023dbc0
    int Check_dc30(int entryIndex);  // 0x14023dc30
    int Check_dc60(int entryIndex);  // 0x14023dc60
    int Check_dc90(int entryIndex);  // 0x14023dc90
    int Check_dd50(int entryIndex);  // 0x14023dd50
    int Check_dd80(int entryIndex);  // 0x14023dd80
    int Check_ddb0(int entryIndex);  // 0x14023ddb0
    int Check_dde0(int entryIndex);  // 0x14023dde0
    int Check_de10(int entryIndex);  // 0x14023de10
    int Check_de40(int entryIndex);  // 0x14023de40
    int Check_de70(int entryIndex);  // 0x14023de70
    int Check_dee0(int entryIndex);  // 0x14023dee0
    int Check_df50(int entryIndex);  // 0x14023df50
    int Check_dfc0(int entryIndex);  // 0x14023dfc0
    int Check_e030(int entryIndex);  // 0x14023e030
    int Check_e050(int entryIndex);  // 0x14023e050
    int Check_e0c0(int entryIndex);  // 0x14023e0c0
    int Check_e130(int entryIndex);  // 0x14023e130
    int Check_e1a0(int entryIndex);  // 0x14023e1a0
    int Check_e1c0(int entryIndex);  // 0x14023e1c0
    int Check_e230(int entryIndex);  // 0x14023e230
    int Check_e2a0(int entryIndex);  // 0x14023e2a0
    int Check_e2c0(int entryIndex);  // 0x14023e2c0
    int Check_e330(int entryIndex);  // 0x14023e330
    int Check_e3a0(int entryIndex);  // 0x14023e3a0
    int Check_e410(int entryIndex);  // 0x14023e410
    int Check_e440(int entryIndex);  // 0x14023e440
    int Check_e470(int entryIndex);  // 0x14023e470
    int Check_e4a0(int entryIndex);  // 0x14023e4a0
    int Check_e4d0(int entryIndex);  // 0x14023e4d0
    int Check_e4f0(int entryIndex);  // 0x14023e4f0
    int Check_e510(int entryIndex);  // 0x14023e510
    int Check_e530(int entryIndex);  // 0x14023e530
    int Check_e550(int entryIndex);  // 0x14023e550
    int Check_e580(int entryIndex);  // 0x14023e580
    int Check_e5b0(int entryIndex);  // 0x14023e5b0
    int Check_e5e0(int entryIndex);  // 0x14023e5e0
    int Check_e600(int entryIndex);  // 0x14023e600
    int Check_e620(int entryIndex);  // 0x14023e620
    int Check_e650(int entryIndex);  // 0x14023e650
    int Check_e680(int entryIndex);  // 0x14023e680
    int Check_e6b0(int entryIndex);  // 0x14023e6b0
    int Check_e6e0(int entryIndex);  // 0x14023e6e0
    int Check_e700(int entryIndex);  // 0x14023e700
    int Check_e730(int entryIndex);  // 0x14023e730
    int Check_e760(int entryIndex);  // 0x14023e760
    int Check_e850(int entryIndex);  // 0x14023e850
    int Check_e930(int entryIndex);  // 0x14023e930
    int Check_e9a0(int entryIndex);  // 0x14023e9a0
    int Check_ea10(int entryIndex);  // 0x14023ea10
    int Check_ea80(int entryIndex);  // 0x14023ea80
    int Check_eaf0(int entryIndex);  // 0x14023eaf0
    int Check_eb60(int entryIndex);  // 0x14023eb60
    int Check_ebd0(int entryIndex);  // 0x14023ebd0
    int Check_ec40(int entryIndex);  // 0x14023ec40
    int Check_ecb0(int entryIndex);  // 0x14023ecb0
    int Check_ecd0(int entryIndex);  // 0x14023ecd0
    int Check_ed40(int entryIndex);  // 0x14023ed40

    static int AddDropItem(int type, int id, int count, int playerIdx);       // 0x14023ee80
    static int AddDropEquip(int category, int id);                            // 0x14023f2f0
    static int FindResultBonus(int* outVal, int arg1, int arg2);              // 0x14023f490
    static float GetExpBonusRate();                                           // 0x14023f5b0
    static float GetZeniBonusRate();                                          // 0x14023f6a0
    static float GetScoreBonusRate();                                         // 0x14023f790
    static void RollQuestDropType5(int param);                                // 0x14023f880
    static void RollQuestDropType4(int flagIdx);                              // 0x14023fa80

    static void Func23FCB0(int arg);                                          // 0x14023fcb0
    static ResultStatsData* GetResultData();                                  // 0x14023fcd0
    static void* GetResultNetworkProc();                                      // 0x14023fcf0
    static void* GetResultDataSafe();                                         // 0x14023fd10
    static void Func23FD30(int arg);                                          // 0x14023fd30
    static int* GetStatArray();                                               // 0x14023fd50
    static void* Func23FD70();                                                // 0x14023fd70
    static ResultStatTable* GetStatsTable();                                  // 0x14023fd90
    static void* Func23FDB0();                                                // 0x14023fdb0
    static int GetStatValue(int statId);                                      // 0x14023fdd0
    static void Func23FE00();                                                 // 0x14023fe00

    static int CanPlayResultVoice(int questType, int questId);                // 0x14023fe20
    static int CheckArenaStat(unsigned int idx, unsigned int threshold);      // 0x14023ff00
    static int AddDropItemAlias(int type, int id, int count, int playerIdx);  // 0x140240080
    static void PlayResultVoice();                                            // 0x140240090
    static void AddMobDamageStats(int mobId);                                 // 0x140240380
    static void StopResultVoice();                                            // 0x1402403f0
};
static_assert(sizeof(ResultStatsProc) == 0x08, "ResultStatsProc size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
