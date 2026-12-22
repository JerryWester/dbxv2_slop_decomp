#pragma once
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Counters of a player's record, as the search service sends them.
struct RecordStatsData {
    RecordStatsData();                             // 0x14071d310, clears it
    RecordStatsData(const RecordStatsData& data);  // 0x14071d140

    unsigned char unknown000[0x3d0];
    int rank3d0, rank3d4;                          // RecordTop shows them plus one, negative: none
    short title3d8, sub_title3da;                  // numbers of the names under the player
    unsigned char unknown3dc[0x420 - 0x3dc];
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
    unsigned char unknown4a4[0x508 - 0x4a4];
};
static_assert(offsetof(RecordStatsData, count450) == 0x450, "counters");
static_assert(offsetof(RecordStatsData, count4a0) == 0x4a0, "counters");
static_assert(sizeof(RecordStatsData) == 0x508, "allocation of RecordStats");

// Fills the record of the own player.
void sub_1406553e0(RecordStatsData* data);
}}}  // namespace XG::Game::Menu
