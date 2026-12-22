#pragma once
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/SearchList.h"

namespace XG { namespace Game { namespace Menu {

// GUESS: names. One member of a party; decoded by SearchItemManager.
struct SearchSource1ee0 {
    unsigned char unknown[0xe0];
};

// GUESS: names. State of a party as the network session keeps it. The
// constructor and the copy are external.
struct PartyInfo {
    struct MemberArray {
        const SearchSource1ee0* begin() const { return entries; }
        const SearchSource1ee0* end() const { return entries + count; }
        SearchSource1ee0 entries[3];
        int count;
    };

    PartyInfo();                              // 0x14071cf40
    void sub_140721040(const PartyInfo* source);  // copies it

    unsigned char unknown000[0x10];
    MemberArray members010;
    unsigned __int64 leader_id2b8;
    unsigned char unknown2c0[0x10];
};
static_assert(sizeof(PartyInfo) == 0x2d0, "party extent");

// Flow of the member list of the current party; opens the record screen of the
// selected member. GUESS: method and member names.
class FlowPartyMemberList : public FlowBase {
public:
    FlowPartyMemberList();
    ~FlowPartyMemberList() override;
    void vf09(float elapsed) override;           // folded: FlowFavoriteList 0x14052d430
    void vf11(Eva::EmDrawContext* ctx) override; // folded: FlowFavoriteList 0x14052d370
    void Start() override;                       // folded: FlowAvatarSearch 0x14052cbe0
    void OpenRecord() override;
    void CloseRecord() override;                 // folded: FlowFavoriteList 0x14052d800
    virtual void OpenList();                     // [27]
    virtual void ResumeList();                   // [28]
    virtual void FillList();                     // [29]
    virtual void UpdateList();                   // [30]

private:
    unsigned char m_unknown218[8];
    SearchList* m_list220;
    PartyInfo m_party228;
    unsigned __int64 m_own_id4f8;
};
static_assert(sizeof(FlowPartyMemberList) == 0x500, "member list extent");
}}}
