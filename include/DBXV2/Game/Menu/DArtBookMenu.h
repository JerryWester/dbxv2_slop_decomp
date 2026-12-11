#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Procedure/Single.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: nominal layout-view names. Actual out-of-line cleanup boundaries
// remain external; complete search/sequence element types are unrecovered.
class DArtBookSearchData {
public:
    DArtBookSearchData();  // sub_1404c5080
    virtual ~DArtBookSearchData();
private:
    unsigned char m_unknown08[0xf8];
};
struct DArtBookSequence {
    // Zeroed inline by DArtBookMenu's constructor (0x1404eac20).
    DArtBookSequence() : storage00(nullptr), storage08(nullptr), storage10(nullptr), value18(0) {}
    ~DArtBookSequence();
    void* storage00;
    void* storage08;
    void* storage10;
    int value18;
};
struct DArtBookStateA {
    DArtBookStateA();  // sub_1404cc650
    ~DArtBookStateA();
    unsigned char unknown00[12];
};
struct DArtBookStateB {
    DArtBookStateB();  // sub_1404d2130
    ~DArtBookStateB();
    unsigned char unknown00[8];
};
static_assert(sizeof(DArtBookSearchData) == 0x100, "required search-data extent");
static_assert(sizeof(DArtBookSequence) == 0x20, "observed sequence stride");

// Children created by DArtBookMenu's constructor. RTTI gives their bases;
// allocation sizes are 0x1f0 and 0x200. Only construction is represented.
class ArtBookBg : public OggyBase {
public:
    ArtBookBg();  // sub_1404c1f60
    ~ArtBookBg() override;
private:
    unsigned char m_unknown1d8[0x18];
};
static_assert(sizeof(ArtBookBg) == 0x1f0, "observed ArtBookBg allocation");

class DArtBookMainUI : public OggyBaseSe {
public:
    explicit DArtBookMainUI(int mode);  // sub_1404c39a0
    ~DArtBookMainUI() override;
private:
    unsigned char m_unknown1f0[0x10];
};
static_assert(sizeof(DArtBookMainUI) == 0x200, "observed DArtBookMainUI allocation");

// RTTI establishes both bases and the secondary procedure prefix at +0x1f0.
// Construction/full API, nominal member types and original alignment unknown.
class DArtBookMenu : public OggyBaseSe,
                     public Common::Procedure::Single<DArtBookMenu> {
public:
    DArtBookMenu();
    ~DArtBookMenu() override;
    int vf07() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
private:
    // GUESS: name. Initial procedure state (0x1404ebb20), implementation external.
    void StateStart();

    // Owned UI children; vf07/vf09/vf11 drive them through Common::OggyBase
    // slots 7/9/11 and the destructor deletes them virtually.
    Common::OggyBase* m_child238;
    Common::OggyBase* m_child240;
    Common::OggyBase* m_child248;
    Common::OggyBase* m_child250;
    Common::OggyBase* m_child258;
    Common::OggyBase* m_child260;
    int m_value268;
    DArtBookSearchData m_search270;
    DArtBookSequence m_sequence370;
    DArtBookSequence m_sequence390;
    DArtBookStateA m_state3b0;
    DArtBookStateB m_state3bc;
};
}}}  // namespace XG::Game::Menu
