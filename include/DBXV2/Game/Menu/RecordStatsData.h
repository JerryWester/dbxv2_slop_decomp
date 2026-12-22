#pragma once
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Packed progress with one master; the methods stay external.
struct RecordMasterProgress {
    int sub_140726220() const;            // nonzero when the master is known
    int sub_1407229a0() const;            // nonzero when the second level counts
    unsigned char sub_1407229b0() const;
    unsigned short sub_140726d60() const;
    int sub_140726f00(int quest) const;   // state of a master quest
    unsigned int bits;
};

// GUESS: names. Packed result of one tournament.
struct RecordTournament {
    unsigned char packed[0x10];
};

// GUESS: names. Counters of a player's record, as the search service sends them.
struct RecordStatsData {
    RecordStatsData();                             // 0x14071d310, clears it
    RecordStatsData(const RecordStatsData& data);  // 0x14071d140
    RecordStatsData& operator=(const RecordStatsData& data);  // 0x140721180

    enum { kMasterCount = 40, kLastMaster = kMasterCount - 1 };
    RecordMasterProgress masters000[kMasterCount];
    RecordTournament tournaments0a0[50];           // GUESS: length
    unsigned char unknown3c0[0x3d0 - 0x3c0];
    int rank3d0, rank3d4;                          // RecordTop shows them plus one, negative: none
    short title3d8, sub_title3da;                  // numbers of the names under the player
    int tournament_count3dc;
    unsigned char unknown3e0[0x420 - 0x3e0];
    int count420;
    int count424;
    unsigned char unknown428[0x44c - 0x428];
    int count44c;
    int count450;
    int count454, count458;
    int count45c;
    int count460, count464;
    int count468;
    int count46c, count470;
    int count474;
    unsigned char unknown478[0x480 - 0x478];
    int count480;                                  // taken from the session for the own record
    int count484;
    int count488, count48c;
    int count490, count494, count498, count49c, count4a0;
    unsigned char unknown4a4[0x4fc - 0x4a4];
    int training_points4fc;
    short master500;                               // current master
    unsigned char unknown502[2];
    unsigned char training_steps504;               // the gauge shows six minus this
    unsigned char unknown505[3];
};
static_assert(offsetof(RecordStatsData, count450) == 0x450, "counters");
static_assert(offsetof(RecordStatsData, count4a0) == 0x4a0, "counters");
static_assert(sizeof(RecordStatsData) == 0x508, "allocation of RecordStats");

// Fills the record of the own player.
void sub_1406553e0(RecordStatsData* data);
}}}  // namespace XG::Game::Menu
