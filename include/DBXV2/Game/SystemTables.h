#pragma once
#include "Game/Common/EgcDefaultConverter.h"
#include <vector>

// Lookups in the small tables that are loaded at start (the files are listed in
// Game/SystemResourceManager). GUESS: all names here; the file names, the
// marks at the start of the files, the strides and the uses are observed.
namespace XG { namespace Game {

namespace Battle {
struct CameraSkillTable;
struct CameraSkillData;
}

// The start of every table: "!" or another sign, then three letters.
// "!" marks a table that has been prepared.
struct SystemTableHeader {
    char sign00;
    char magic01[3];
    unsigned short endian04;       // 0xfffe
    unsigned short header_size06;  // the version in demo_movie_list
};

// camera_action_effect.acm: two groups of 17 actions with three steps each;
// every step has a list of effects. The offsets of the lower levels count from
// the node that holds them and are filled in after loading.
struct CameraActionEffect {
    unsigned char unk00[0x4c];
};
struct CameraActionNode {
    unsigned char unk00[8];
    int num08;                // steps only: number of effects
    unsigned int offset0c;    // to the first child
};
struct CameraActionTable : SystemTableHeader {
    unsigned int offset08;

    void Prepare();                         // 0x14085c1f0
    const CameraActionNode* GetRoot() const;  // 0x14085c240
    void SetOffsets();                      // 0x14085c250
};

// aura_setting.aur: which aura a character has.
struct AuraCharaRow {
    int chara00;
    int costume04;
    short type08;
    unsigned char unk0a[6];
};
struct AuraTable : SystemTableHeader {
    int num08;
    unsigned int offset0c;
    unsigned char unk10[8];
    int numCharas18;
    unsigned int offset1c;

    void Prepare();                         // 0x14085c510
    const AuraCharaRow* GetCharas() const;  // 0x14085c5c0
};
const AuraCharaRow* FindAura(const AuraTable* table, int chara, int costume);  // 0x14085c550

// chara_body_shape.cbs
struct CharaBodyRow {
    short chara00;
    short costume02;
    unsigned char unk04[0x2c];
};
struct CharaBodyTable : SystemTableHeader {
    int num08;
    unsigned int offset0c;

    const CharaBodyRow* GetRows() const {
        if (num08 <= 0 || offset0c < sizeof(CharaBodyTable)) return nullptr;
        return reinterpret_cast<const CharaBodyRow*>(reinterpret_cast<const char*>(this) + offset0c);
    }
};
const CharaBodyRow* FindCharaBody(const CharaBodyTable* table, int chara, int costume);  // 0x14085c850

// custom_chara_list.ccl: the variants of a character.
struct CustomCharaVariant {
    unsigned char unk00[0x18];
};
struct CustomCharaRow {
    int id00;
    int numVariants04;
    int firstVariant08;
};
struct CustomCharaTable : SystemTableHeader {
    unsigned int num08;
    unsigned int offset0c;
    unsigned int offsetVariants10;  // counts from the first row

    const CustomCharaRow* GetRows() const {
        if (num08 == 0 || offset0c < sizeof(CustomCharaTable)) return nullptr;
        return reinterpret_cast<const CustomCharaRow*>(reinterpret_cast<const char*>(this) + offset0c);
    }

    void Prepare();  // 0x14085c8b0
};
const CustomCharaVariant* FindCustomCharaVariant(const CustomCharaTable* table, int id, int index);  // 0x14085c8f0
const CustomCharaRow* FindCustomChara(const CustomCharaTable* table, int id);  // 0x14085c970

// chara_sound.cso: names of the sound bank and of the sound events.
struct CharaSoundTableRow {
    int chara00;
    int costume04;
    unsigned int offsets08[6];
};
struct CharaSoundTable : SystemTableHeader {
    int num08;
    unsigned int offset0c;

    const CharaSoundTableRow* GetRows() const;  // folded into 0x140380d40
};
// The row of the costume, else the first row of the character.
const CharaSoundTableRow* FindCharaSound(const CharaSoundTable* table, int chara, int costume);  // 0x14085ca20

// demo_movie_list.dml
struct DemoMovieRow {
    unsigned short id00;
    short unk02;  // -1: not in use
    unsigned char unk04[0x8c];
};
struct DemoMovieTable : SystemTableHeader {
    int num08;
    unsigned int offset0c;

    const DemoMovieRow* GetRows() const {
        if (num08 <= 0 || offset0c < sizeof(DemoMovieTable)) return nullptr;
        return reinterpret_cast<const DemoMovieRow*>(reinterpret_cast<const char*>(this) + offset0c);
    }

    void Check();  // 0x14085e6c0, empties a table of another version
};
const DemoMovieRow* FindDemoMovie(const DemoMovieTable* table, int id);  // 0x14085e710

// The tables of a battle event (used by Battle/EventFriendShipResource and
// by the camera of a stage).
struct BattleEventRow0c { int id00; int unk04; };
struct BattleEventRow14 { char name00[4]; int id04; unsigned char unk08[0x10]; };
struct BattleEventRow1c { char name00[0x28]; };
struct BattleEventRow24 { int id00; unsigned char unk04[0x14]; };
struct BattleEventRow2c { int id00; unsigned char unk04[0x14]; };
struct BattleEventStageView { int id00; float unk04[7]; };
template <class T> struct BattleEventList {
    int num00;
    int offset04;
};
struct BattleEventTable {
    unsigned char unk00[0xc];
    BattleEventList<BattleEventRow0c> list0c;
    BattleEventList<BattleEventRow14> list14;
    BattleEventList<BattleEventRow1c> list1c;
    BattleEventList<BattleEventRow24> list24;
    BattleEventList<BattleEventRow2c> list2c;
    BattleEventList<BattleEventStageView> list34;

    template <class T> const T* GetRows(const BattleEventList<T>& list) const {
        if (list.num00 <= 0) return nullptr;
        const size_t offset = list.offset04;
        if (offset < sizeof(BattleEventTable)) return nullptr;
        return reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offset);
    }
};
static_assert(sizeof(BattleEventTable) == 0x3c, "smallest offset");
const BattleEventStageView* FindEventStageView(const BattleEventTable* table, int id);          // 0x14085ee20
const BattleEventRow2c* FindEventRow2c(const BattleEventTable* table, int id);                  // 0x14085ee70
const BattleEventRow14* FindEventRow14(const BattleEventTable* table, const char* name, int id);  // 0x14085eec0
const BattleEventRow1c* FindEventRow1c(const BattleEventTable* table, const char* name);        // 0x14085ef50
const BattleEventRow0c* FindEventRow0c(const BattleEventTable* table, int id);                  // 0x14085efe0
const BattleEventRow24* FindEventRow24(const BattleEventTable* table, int id);                  // 0x14085f030

// Used by FriendShipLayout.
struct FriendshipLayoutRow {
    int unk00[3];
};
class FriendshipLayoutTable : public Common::EgcDefaultConverter {
public:
    // Returns 0 when the table is missing. The records stay in the table.
    int GetRows(unsigned int table, std::vector<const FriendshipLayoutRow*>* rows) const;  // 0x14085f080
};

// OptionBGMList.obl: the music of the option menu, in four groups.
struct OptionMusicRow {
    int unk00;  // selects the sound bank
    int unk04[4];

    int GetBank() const;  // 0x14085f1e0, -1 = none
};
struct OptionMusicTable : SystemTableHeader {
    int num08[4];

    const OptionMusicRow* GetRow(int group, int index) const;  // 0x14085f210
    int GetCount(int group) const;                             // 0x14085f280
    void Prepare();                                            // 0x14085f290
};

}}  // namespace XG::Game
