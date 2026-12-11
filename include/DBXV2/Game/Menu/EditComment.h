#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Message/File.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Layout views: only string ownership and the observed record strides are
// recovered. The other eight bytes in each record have unknown meaning.
struct EditCommentEntry {
    unsigned char unknown00[8];
    std::wstring text;
};
struct EditCommentTextValue {
    std::wstring text;
    int selected20;  // 1 while not the current choice (cleared on selection)
    int id24;        // text id passed to the lookup services
};
struct EditCommentGroup {
    int value00;
    std::vector<EditCommentTextValue> values;
};
static_assert(sizeof(EditCommentEntry) == 0x28, "observed entry stride");
static_assert(sizeof(EditCommentTextValue) == 0x28, "observed vector stride");
static_assert(sizeof(EditCommentGroup) == 0x20, "observed group stride");

// Owned children: deleted virtually, updated through slot 9 and drawn through
// slot 11 (the common Oggy interface order).
class EditCommentOwned {
public:
    virtual ~EditCommentOwned();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual int vf07();
    virtual void vf08();
    virtual void vf09(float elapsed);
    virtual void vf10();
    virtual void vf11(Eva::EmDrawContext* context);
};

// Children created by the constructor (RTTI: EditList derives OggyBaseSe,
// ButtonGuide derives OggyBase). They are stored through the opaque
// EditCommentOwned view used by the update/draw code.
class EditList : public OggyBaseSe {
public:
    EditList();  // sub_1405041e0
    ~EditList() override;
private:
    unsigned char m_unknown1f0[0x30];
};
static_assert(sizeof(EditList) == 0x220, "observed list allocation");

// Copy of one save slot's comment block (0x33d0 bytes, copied by value).
// Only the out-of-line member destructors and the comment-id lookup are
// recovered; both destructors are empty or near-empty in the target.
struct CommentSaveSubB78 {
    ~CommentSaveSubB78();  // sub_140840140
    unsigned char m_unknown[0x2810];
};
struct CommentSaveSub3388 {
    ~CommentSaveSub3388();  // 0x14001f580 (shared empty destructor body)
    unsigned char m_unknown[0x48];
};
struct CommentSaveData {
    int GetCommentId(unsigned int group, unsigned int slot) const;  // sub_14084e580
    unsigned char m_unknown000[0xb78];
    CommentSaveSubB78 m_subb78;
    CommentSaveSub3388 m_sub3388;
};
static_assert(sizeof(CommentSaveData) == 0x33d0, "observed save copy size");

// Required lifetime prefix only; construction, complete allocation/alignment,
// concrete children and the update/event interfaces remain unrecovered.
class EditComment : public OggyBaseSe {
public:
    EditComment(int row, int column);
    ~EditComment() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf17(const OggyEventPrefix* event) override;
private:
    int m_state1f0;              // vf09 state 0..5
    int m_column1f4;             // selected slot within a group
    int m_row1f8;                // selected group (0/1)
    int m_saved1fc[2][8];        // comment ids read from the save slot
    int m_selection23c[2][8];    // value index per group slot, -1: none
    int m_unknown27c;
    int m_unknown280;
    int m_unknown284;
    EditCommentOwned* m_list288;
    EditCommentOwned* m_guide290;
    EditCommentEntry m_entries298[8];
    EditCommentGroup m_groups3d8[2];
    std::wstring m_text418;
    Battle::CharacterFileTable* m_files438;
    Common::Message::File m_message440;
    float m_timer450;
    int m_value454;
};
}}}  // namespace XG::Game::Menu
