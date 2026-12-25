#pragma once
#include <string>

// The masters and the partners of the game by their numbers. The functions have
// no class in the RTTI; all names are GUESSES.
namespace XG {
namespace Game {

// The number of a master, from zero.
struct MasterIndex {
    int GetFlag(unsigned int* flag) const;  // 0x1404c0390 a bit of its own, for the first twelve only
    int GetNpcId() const;                   // 0x1404c03b0
    const char* GetCharaCode() const;       // 0x1404c03d0

    signed char m_index;
};

int FindMasterOfChara(int chara);        // 0x1404c03f0 the master a character is, or -1
int FindMasterByCode(const char* code);  // 0x1404c0410
int IsMasterNpc(const int& npc);         // 0x1404c0530
// The number that belongs to a name, 0 if there is none.
int FindMasterIdByName(const std::string& name);  // 0x1404c0560
int GetMasterValue(int master, int step);         // 0x1404c0d00 0 to 5; four steps

// The list of partners begins with the masters; unused places have the code "RSV".
int IsPartnerUnk14(int index);                // 0x1404c0dd0 the places from 47 on need a flag
int GetPartnerOfMaster(int master);           // 0x1404c0e10 the same number, or -1
const char* GetPartnerCode(int index);        // 0x1404c1370
int GetPartnerCharaId(int index);             // 0x1404c13a0
int GetPartnerUnk10(int index);               // 0x1404c14b0 0x44: none
int FindPartnerOfChara(int chara);            // 0x1404c14e0, or -1
int FindPartnerByCode(const char* code);      // 0x1404c1500, or -1
const wchar_t* GetPartnerName(int index);     // 0x1404c1600
const wchar_t* GetMasterName(int master);     // 0x1404c1690
int IsLaterPartner(int index);                // 0x1404c1720 from 47 on
int IsPartnerChara(int chara);                // 0x1404c1760
int IsPartnerCode(const char* code);          // 0x1404c1780
int IsPartnerIndex(unsigned int index);       // 0x1404c17a0 also for the unused places
int IsPartner(int index);                     // 0x1404c1840

}  // namespace Game
}  // namespace XG
