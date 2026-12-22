#pragma once
#include "Game/Menu/FlowBase.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
struct AvatarSearchParam;
struct PartySearchParam;
struct PartyInfo;

// GUESS: names. Record of a recently met player; only its size is used.
struct SearchSourceDea40 {
    unsigned char unknown[0xc8];
};

// GUESS: names. Entry of the favorite players.
struct SearchSource1ce0 {
    SearchSource1ce0();                                  // 0x14071b690
    SearchSource1ce0(const SearchSource1ce0& other);     // 0x14071b650
    void sub_140727660(const RecordPlayerInfo* player);  // fills it from a record
    const char* sub_140726a10(int index);                // name
    unsigned char unknown00[0xa8];
    unsigned __int64 id;
    unsigned char unknownb0[0x20];
};
static_assert(sizeof(SearchSource1ce0) == 0xd0, "favorite allocation");

// GUESS: names. Listeners of the finished searches.
class SearchListenerList {
public:
    void sub_1406b52f0(Agent::Client::ISearchListener* listener);  // adds it
    void sub_1406b70c0(Agent::Client::ISearchListener* listener);  // removes it
};

// View of the network session (global 0x14158d110) with the parts that the
// search and list flows use. The functions are external.
struct SearchSession {
    PartyInfo* sub_1407301b0();                         // current party
    void sub_140730520(std::vector<SearchSourceDea40>* out);  // recent players
    int sub_140730d10();
    int sub_140730e80();
    int sub_140730ec0(unsigned __int64 id);
    int sub_140730f00();
    int sub_140731050();
    int sub_140731200(const SearchSource1ce0* favorite);  // adds a favorite
    int sub_140731a30();                                // requests the favorites
    int sub_140732550(unsigned __int64 id);             // requests the record of a player
    int sub_140732970(unsigned __int64 id);             // removes a favorite
    int sub_140732a80();                                // avatar search without conditions
    int sub_140732a90(const AvatarSearchParam* param);  // avatar search with conditions
    void sub_140732ae0();                               // stops the search
    int sub_140732af0(const PartySearchParam* param);   // party search

    unsigned char unknown0000[0x6530];
    unsigned __int64 own_id6530;
    unsigned char unknown6538[0x69ce - 0x6538];
    unsigned char value69ce;  // icon number shown by RecordStatus
    unsigned char unknown69cf[0x6a6c - 0x69cf];
    int value6a6c;            // counter shown by RecordStats
    unsigned char unknown6a70[0x7ca8 - 0x6a70];
    SearchListenerList listeners7ca8;
};
extern SearchSession* g_14158d110;

void sub_1406a3b90();
void sub_1406a3f20();

// Scoped session lock.
struct SessionLock {
    SessionLock() { sub_1406a3b90(); }
    ~SessionLock() { sub_1406a3f20(); }
};
}}}
