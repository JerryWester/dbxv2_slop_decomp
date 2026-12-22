#pragma once
#include <cstddef>
#include <string>

namespace XG { namespace Game { namespace Menu {

// GUESS: name. Avatar profile record built from an entry's account block.
struct SearchItemProfile {
    unsigned char unknown00[0x91];
    unsigned char is_hidden;
    unsigned char unknown92[0x0e];
};
static_assert(sizeof(SearchItemProfile) == 0xa0, "observed profile storage");

struct FesRankingAvatar;
struct FesSearchSource;

struct SearchItemAccount {
    SearchItemAccount();                   // 0x1406165f0
    SearchItemProfile GetProfile() const;  // 0x140618620
    void SetAvatar(FesRankingAvatar avatar);  // 0x14061a3b0
    unsigned char unknown00[0x94];
    int is_valid;
};
static_assert(sizeof(SearchItemAccount) == 0x98, "account storage inside an item");

// GUESS: names. One row of a search or ranking list; the members are the
// values the list writes into the movie.
struct SearchItem {
    SearchItem()
        : text00(""), text_id20(0), text28(L""), value48(0), value4c(0), unknown50(0), value58(0),
          id60(0), value68(3), value6c(0x1a), value70(0), value74(-1), value78(0), value7c(-1),
          value7d(-1), text80(L""), valuea0(0), valuea4(-1), valuea5(-1), valuea8(0), textb0(L""),
          value168(-1), value16c(-1), value170(0), value174(0) {}
    std::string text00;
    wchar_t text_id20;
    std::wstring text28;
    int value48;
    int value4c;
    void* unknown50;
    int value58;
    unsigned __int64 id60;
    int value68;
    int value6c;
    int value70;
    int value74;
    int value78;
    signed char value7c;
    signed char value7d;
    std::wstring text80;
    int valuea0;
    signed char valuea4;
    signed char valuea5;
    int valuea8;
    std::wstring textb0;
    SearchItemAccount account;
    int value168;
    int value16c;
    int value170;
    int value174;
    std::wstring text178;
    std::wstring text198;
};
static_assert(offsetof(SearchItem, value48) == 0x48, "item value");
static_assert(offsetof(SearchItem, id60) == 0x60, "item id");
static_assert(offsetof(SearchItem, text80) == 0x80, "item text");
static_assert(offsetof(SearchItem, valuea8) == 0xa8, "item value");
static_assert(offsetof(SearchItem, account) == 0xd0, "item account");
static_assert(offsetof(SearchItem, text178) == 0x178, "item text");
static_assert(offsetof(SearchItem, text198) == 0x198, "item text");

// GUESS: names. One downloaded ranking row.
struct RankingEntry {
    RankingEntry() {
        sub_1407668c0();
        unknownb8 = 0;
        unknown13c = 0;
    }
    void sub_1407668c0();
    int index;
    int first04;
    int is_self;
    unsigned char unknown0c[0xac];
    unsigned char unknownb8;
    unsigned char unknownb9[0x83];
    int unknown13c;
    SearchItemAccount account;
};
static_assert(sizeof(RankingEntry) == 0x1d8, "ranking row stride");
static_assert(offsetof(RankingEntry, account) == 0x140, "ranking row account");

// GUESS: names. Source records of the Add overloads, one per service reply.
struct SearchSource1ce0;
struct SearchSource1ee0;
struct SearchSource1fc0;
struct SearchSource2130;
struct SearchSource2200;
struct SearchSource22d0;

// Row store of the search lists. RTTI names the class; the methods are external
// and their names are GUESSes from use.
class SearchItemManager {
public:
    explicit SearchItemManager(int capacity);        // 0x1406811c0
    virtual ~SearchItemManager();
    int Add(const SearchSource1ce0* source);         // 0x140681ce0
    int Add(const SearchSource1ee0* source, unsigned __int64 leader_id);  // 0x140681ee0
    int Add(const SearchSource1fc0* source);         // 0x140681fc0
    int Add(const SearchSource2130* source);         // 0x140682130
    int Add(const SearchSource2200* source);         // 0x140682200
    int Add(const SearchSource22d0* source);         // 0x1406822d0
    int sub_1406840c0();
    void Refresh(int enable);                        // 0x140684100
    SearchItem* GetItem(int index);                  // 0x140684210
    SearchItem* GetStoredItem(int index);            // 0x140684240
    int sub_1406818f0(const FesSearchSource* source, int is_empty);
    int sub_1406819d0(const RankingEntry* entry, int is_empty);
    void sub_140682810(SearchItem* out, const RankingEntry* entry, int is_empty);
    void sub_1406823a0(SearchItem* out, const FesSearchSource* source, int is_empty);
    void SetStoredItem(int index, const SearchItem* item);  // 0x140684750
    int GetItemNum();                                // 0x140684230
    int GetStoredNum();                               // 0x140684250
    void SetFilter(int value);                       // 0x14007d760, folded setter
    void SetOrder(int value);                        // 0x140684770
    void SetKind(int kind);                          // 0x140043410, folded setter
    int GetResult08();                               // 0x140043140, folded getter
    int GetError0c();                                // 0x1400431a0, folded getter
private:
    void* m_unknown08[8];
};
static_assert(sizeof(SearchItemManager) == 0x48, "observed allocation");
}}}
