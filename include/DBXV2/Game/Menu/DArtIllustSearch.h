#pragma once
#include <bitset>
#include <map>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Art book search record returned by sub_1404c54b0; only the
// id/category words and the eight 32-bit search-flag words are used here.
struct DArtSearchRecord {
    int id;                    // +0x00, compared against the requested id
    int category;              // +0x04, 0..3 (search filter type minus one)
    unsigned char unknown08[0x0c];
    unsigned int flags14[8];   // +0x14, bitset<256> words, least significant first
};

// GUESS: layout view of the search-state object DArtSearchSystem::m_data
// points at (art book search data). Only the members used by the art book
// search slots are named; the extent and the leading 0x50 bytes are unknown.
struct DArtSearchData {
    unsigned char unknown00[0x50];
    std::map<int, std::vector<int> > m_groups;  // +0x50, group id -> flag ids
    std::bitset<256> m_flags;                   // +0x60, selected search flags
    int m_value80;                              // +0x80
    int m_select_index84;                       // +0x84
    int m_start_index88;                        // +0x88
};

// Base search interface (Game/Menu/DArtSearchSystem: ctor 0x1404db060,
// dtor 0x1404db080, ??_G 0x1404db090; vtable dat_1410a9da8 has purecall in
// every slot after ??_G). m_data is the search-state object passed to the
// constructor; its type depends on the derived search (illustration or movie).
class DArtSearchSystem {
public:
    explicit DArtSearchSystem(void* data);
    virtual ~DArtSearchSystem();
    virtual void vf01(int value) = 0;
    virtual int vf02() = 0;
    virtual int vf03(int group) = 0;
    virtual int vf04(int group) = 0;
    virtual int vf05(int group, unsigned int index) = 0;
    virtual int vf06(int id) = 0;
    virtual int vf07() = 0;
    virtual int vf08(int group) = 0;
    virtual int vf09(int group, unsigned int index) = 0;
    virtual void vf10(int group, unsigned int index, int enable) = 0;
    virtual void vf11(int group, int enable) = 0;
    virtual void vf12(unsigned int id) = 0;
    virtual void vf13(int group, unsigned int index) = 0;
    virtual void vf14(int group) = 0;
    virtual void vf15(int enable, int force) = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    // GUESS: names. The search panel keeps its cursor here while it is closed.
    virtual void SetCursor(int select, int start) = 0;
    virtual int GetSelectIndex() = 0;
    virtual int GetStartIndex() = 0;
protected:
    void* m_data;  // +0x08
};

// Illustration search filter state (vtable dat_1410a7598). RTTI parent and
// slot meanings are GUESSES from the bodies; slot names follow vtable order.
class DArtIllustSearch : public DArtSearchSystem {
public:
    explicit DArtIllustSearch(DArtSearchData* data);             // 0x1404c6090
    ~DArtIllustSearch() override;                                // 0x1404c60c0
    void vf01(int value) override;                               // 0x1404c6ba0
    int vf02() override;                                         // 0x1404c6800
    int vf03(int group) override;                                // 0x1404c6750
    int vf04(int group) override;                                // 0x1404c6550
    int vf05(int group, unsigned int index) override;            // 0x1404c66b0
    int vf06(int id) override;                                   // 0x1404c6670
    int vf07() override;                                         // 0x1404c6540
    int vf08(int group) override;                                // 0x1404c64f0
    int vf09(int group, unsigned int index) override;            // 0x1404c6490
    void vf10(int group, unsigned int index, int enable) override;  // 0x1404c6af0
    void vf11(int group, int enable) override;                   // 0x1404c6a40
    void vf12(unsigned int id) override;                         // 0x1404c6450
    void vf13(int group, unsigned int index) override;           // 0x1404c63b0
    void vf14(int group) override;                               // 0x1404c6290
    void vf15(int enable, int force) override;                   // 0x1404c6120
    void vf16() override {}                                      // folded: 0x14001f580
    void vf17() override {}                                      // folded: 0x14001f580
    void SetCursor(int select, int start) override;              // 0x1404c6bb0
    int GetSelectIndex() override;                               // 0x1404c6650
    int GetStartIndex() override;                                // 0x1404c6660

    // GUESS: names. Non-virtual.
    int IsRecordVisible(int category, int id, int any);          // 0x1404c6810
private:
    DArtSearchData* Data() const { return static_cast<DArtSearchData*>(m_data); }
};
}}}  // namespace XG::Game::Menu
