#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <string>

namespace XG { namespace Game {
namespace Common { class OggyLibraryBase; }
namespace Menu {
class FesReceptionState;
struct TTLFigureTexts;

// GUESS: names. Unpacked blocks of a player's record; the sizes are those of
// the allocations of TTLRecordStats.
struct TTLRecordData {
    TTLRecordData();                             // 0x14071ea80
    explicit TTLRecordData(const void* packed);  // 0x14071ea20
    int unknown[0x22];
};
static_assert(sizeof(TTLRecordData) == 0x88, "allocation of TTLRecordStats");
struct TTLRecordRank {
    TTLRecordRank();                             // 0x14071ea10
    explicit TTLRecordRank(const void* packed);  // 0x14071df40
    unsigned char unknown0;
    unsigned char is_deck_visible1;
};
static_assert(sizeof(TTLRecordRank) == 2, "allocation of TTLRecordStats");

// Statistics page of the hero colosseum in the record screen, with two sub
// pages: the player's results, and the deck. RTTI names OggyBaseSe as the only
// parent. GUESS: method and member names.
class TTLRecordStats : public OggyBaseSe {
public:
    // Without data it shows the local player.
    TTLRecordStats(const TTLRecordData* data, const TTLRecordRank* rank);  // 0x1408ca030
    ~TTLRecordStats() override;                        // inlined in ??_G 0x1408ca380
    void vf09(float elapsed) override;                 // 0x1408ca530
    void vf17(const OggyEventPrefix* event) override;  // 0x1408ca4a0

    int sub_1408ca4c0();           // nonzero when it takes input
    void sub_1408ca4d0();          // closes it
    void sub_1408ca4e0(int page);  // opens a sub page

private:
    enum Page { kPageStats = 0, kPageDeck = 1, kPageNone = 2 };
    enum { kMemberCount = 11 };

    void sub_1408ca670(const TTLRecordData* data);  // not written
    void sub_1408ca920(const TTLRecordData* data);  // not written
    void sub_1408cb0b0(const TTLRecordData* data, const TTLRecordRank* rank);  // not written
    void GetTitleKey(std::wstring& key);            // 0x1408caf30
    void ShowPage();                                // 0x1408cb000

    Common::OggyLibraryBase* m_library1f0;
    std::uintptr_t m_members1f8[kMemberCount];  // functions of the movie
    FesReceptionState* m_textures250;
    TTLFigureTexts* m_figure_texts258;
    TTLRecordData* m_data260;
    TTLRecordRank* m_rank268;
    int m_page270;
    int m_input_enabled274;
    int m_is_local_player278;
};
static_assert(sizeof(TTLRecordStats) == 0x280, "page allocation of RecordMain");
}}}  // namespace XG::Game::Menu
