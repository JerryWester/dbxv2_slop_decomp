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

struct SearchItemAccount {
    SearchItemProfile GetProfile() const;  // 0x140618620
    unsigned char unknown00[0x94];
};

// GUESS: names. One row of a search or ranking list; the members are the
// values the list writes into the movie. External storage view, not a complete
// type: its lifetime belongs to SearchItemManager.
struct SearchItem {
    std::string text00;
    int unknown20;
    int unknown24;
    std::wstring text28;
    int value48;
    int value4c;
    int unknown50[2];
    int value58;
    int unknown5c;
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
    int has_account;
    int value168;
    int value16c;
    int value170;
    std::wstring text178;
    std::wstring text198;
};
static_assert(offsetof(SearchItem, value48) == 0x48, "item value");
static_assert(offsetof(SearchItem, id60) == 0x60, "item id");
static_assert(offsetof(SearchItem, text80) == 0x80, "item text");
static_assert(offsetof(SearchItem, valuea8) == 0xa8, "item value");
static_assert(offsetof(SearchItem, account) == 0xd0, "item account");
static_assert(offsetof(SearchItem, has_account) == 0x164, "item account flag");
static_assert(offsetof(SearchItem, text178) == 0x178, "item text");
static_assert(offsetof(SearchItem, text198) == 0x198, "item text");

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
    int Add(const SearchSource1ee0* source);         // 0x140681ee0
    int Add(const SearchSource1fc0* source);         // 0x140681fc0
    int Add(const SearchSource2130* source);         // 0x140682130
    int Add(const SearchSource2200* source);         // 0x140682200
    int Add(const SearchSource22d0* source);         // 0x1406822d0
    int sub_1406840c0(const void* argument);
    void Refresh(int enable);                        // 0x140684100
    SearchItem* GetItem(int index);                  // 0x140684210
    int GetItemNum();                                // 0x140684230
    int HasChanged();                                // 0x140684250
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
