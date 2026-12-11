#include "XG/Heap.h"
#include "Game/Menu/EditComment.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Battle/CharacterFileTable.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// Shared external message-data reset, also used by MenuTitleDLCList.
extern void sub_1402c9b80(Common::Message::File* message);
void sub_140501ca0(EditComment* self, int first, int second);
int sub_14066d5a0(OggyBase* self);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, std::uintptr_t first, std::uintptr_t second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d830(OggyBase* self, int first, int second);
void sub_1402c9eb0(Common::Message::File* message, const void* data, unsigned int size);
void sub_1405018f0(EditComment* self);
void sub_140500a50(EditComment* self);
int sub_140500450(EditComment* self, int group);
const wchar_t* sub_1405003d0(EditComment* self, int kind, int id);
void sub_140504450(EditCommentOwned* list, EditCommentGroup* group);
void sub_140504440(EditCommentOwned* list);
int sub_140504420(EditCommentOwned* list);
int sub_14066d590(EditCommentOwned* list);
int sub_14066d580(EditCommentOwned* list);
void sub_140656490(EditCommentOwned* guide, int index, int first, int second);
extern void* dat_1415681d0;
extern void* g_141568310;  // dat_141568310
void* sub_140828ca0(void* saves, int index);
CommentSaveData* sub_140020b50(void* slot);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const char* sub_1402b9940();
void* sub_140668cb0(void* service);
void* sub_140668cc0(void* service);
const wchar_t* sub_140678830(void* texts, int id);
const wchar_t* sub_1406787d0(void* texts, int id);
const wchar_t* sub_140678800(void* texts, int id);
void sub_1406971d0(void* sound, int category, int cue);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);

// Text lookup kind for a group row (sub_1405003d0).
static inline int textKind(int row) {
    switch (row) {
        case 0:
            return 2;
        case 1:
            return row;
    }
    return -1;
}

// dat_1414bb088: header captions.
static const wchar_t* s_caption_keys[2] = {L"CMC_STR_00_000", L"CMC_STR_00_001"};

// dat_1414bb048..dat_1414bb060: "data/ui/iggy/AVATAR_COMMENT.iggy",
// "data/ui/iggy/AVATAR_COMMENT.iggytex", "data/msg/chat_text_teacher" and
// "data/msg/chat_custom".
extern const char* const g_edit_comment_files[4];

EditComment::EditComment(int row, int column)
    : OggyBaseSe(4, 0x22),
      m_state1f0(0),
      m_column1f4(column),
      m_row1f8(row),
      m_unknown27c(-1),
      m_unknown280(-1),
      m_list288(nullptr),
      m_guide290(nullptr),
      m_files438(nullptr),
      m_timer450(0.0f),
      m_value454(-1) {
    CommentSaveData save = *sub_140020b50(sub_140828ca0(g_141568310, -1));
    for (unsigned int group = 0; group < 2; ++group) {
        for (unsigned int slot = 0; slot < 8; ++slot) {
            m_saved1fc[group][slot] = m_selection23c[group][slot] = save.GetCommentId(group, slot);
        }
    }
    sub_1402c8040(this, 0, g_edit_comment_files[0], 1, 0);
    sub_1402c8040(this, 1, g_edit_comment_files[1], 1, 0);
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, g_edit_comment_files[3], 1);
    OggyBase::vf05();
    m_files438 = new (nullptr, -1, nullptr) Battle::CharacterFileTable(2);
    std::string path(g_edit_comment_files[2]);
    path += "_";
    path += sub_1402b9940();
    path += ".msg";
    Battle::SetCharacterFile(m_files438, 1, path.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(m_files438);
    m_list288 = reinterpret_cast<EditCommentOwned*>(new (nullptr, -1, nullptr) EditList());
    m_guide290 = reinterpret_cast<EditCommentOwned*>(new (nullptr, -1, nullptr) ButtonGuide());
}

EditComment::~EditComment() {
    if (m_list288 != nullptr) {
        delete m_list288;
        m_list288 = nullptr;
    }
    if (m_guide290 != nullptr) {
        delete m_guide290;
        m_guide290 = nullptr;
    }
    sub_1402c9b80(&m_message440);
    if (m_files438 != nullptr) {
        Battle::ReleaseCharacterFiles(m_files438);
        if (m_files438 != nullptr) {
            delete m_files438;
            m_files438 = nullptr;
        }
    }
    std::vector<EditCommentTextValue> empty;
    m_groups3d8[1].values.clear();
    m_groups3d8[1].values.swap(empty);
    m_groups3d8[0].values.clear();
    m_groups3d8[0].values.swap(empty);
}

void EditComment::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        const auto* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
        sub_140501ca0(this, static_cast<int>(event->first_number), static_cast<int>(numbers->second_number));
    }
}

void EditComment::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    if (m_list288 != nullptr) m_list288->vf11(context);
    if (m_guide290 != nullptr) m_guide290->vf11(context);
}
void EditComment::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    OggyBase::vf09(elapsed);
    if (m_list288 != nullptr) m_list288->vf09(elapsed);
    if (m_guide290 != nullptr) m_guide290->vf09(elapsed);
    switch (m_state1f0) {
        case 0: {
            if (!OggyBase::vf07()) break;
            if (!Battle::AreCharacterFilesReady(m_files438)) break;
            OggyBase::vf08(1, -1, -1);
            unsigned int size = Battle::GetLoadedCharacterFileSize(m_files438, 1);
            sub_1402c9eb0(&m_message440, Battle::GetLoadedCharacterFile(m_files438, 1), size);
            sub_1405018f0(this);
            sub_1402c82a0(this, 0, m_column1f4);
            sub_1402c82a0(this, 1, m_row1f8);
            sub_140500a50(this);
            for (int i = 0; i < 2; ++i) sub_1402c8340(this, 0x1a + i, sub_14066d170(this, s_caption_keys[i], 0, 0));
            for (unsigned int group = 0; group < 2; ++group) {
                for (unsigned int slot = 0; slot < 8; ++slot) {
                    int id = m_groups3d8[group].values[m_selection23c[group][slot]].id24;
                    int kind = sub_140500450(this, group);
                    const wchar_t* text;
                    if (kind == 1) {
                        text = sub_140678830(sub_140668cb0(dat_1415681d0), id);
                    } else if (kind == 2) {
                        text = sub_1406787d0(sub_140668cb0(dat_1415681d0), id);
                    } else if (kind == 0) {
                        text = sub_140678800(sub_140668cb0(dat_1415681d0), id);
                    } else {
                        text = L"";
                    }
                    sub_1402c8340(this, group * 8 + 10 + slot, text);
                }
            }
            sub_1402c82a0(this, 0x1c, 0);
            sub_140656490(m_guide290, 5, 0, 0);
            sub_1406971d0(sub_140668cc0(dat_1415681d0), 0xc, 0x45);
            m_state1f0 = 1;
            break;
        }
        case 1:
            sub_140500a50(this);
            if (m_ui40 != nullptr) sub_140698b90(sub_140698980(), m_ui40, &m_value454);
            break;
        case 2: {
            int selection = m_selection23c[m_row1f8][m_column1f4];
            m_groups3d8[m_row1f8].value00 = selection != -1 ? selection : 0;
            sub_140504450(m_list288, &m_groups3d8[m_row1f8]);
            m_state1f0 = 3;
            break;
        }
        case 3:
            if (!sub_14066d590(m_list288)) break;
            if (!sub_14066d580(m_list288)) {
                m_state1f0 = 1;
                sub_1402c8340(this, m_row1f8 * 8 + 10 + m_column1f4,
                              sub_1405003d0(this, textKind(m_row1f8),
                                            m_groups3d8[m_row1f8].values[m_selection23c[m_row1f8][m_column1f4]].id24));
                sub_140504440(m_list288);
            } else {
                m_state1f0 = 4;
            }
            break;
        case 4: {
            int chosen = sub_140504420(m_list288);
            if (chosen != -1) {
                int previous = m_selection23c[m_row1f8][m_column1f4];
                if (previous >= 0) m_groups3d8[m_row1f8].values[previous].selected20 = 1;
                m_selection23c[m_row1f8][m_column1f4] = chosen;
                int current = m_selection23c[m_row1f8][m_column1f4];
                if (current >= 0) m_groups3d8[m_row1f8].values[current].selected20 = 0;
                sub_1402c8340(this, m_row1f8 * 8 + 10 + m_column1f4,
                              sub_1405003d0(this, textKind(m_row1f8),
                                            m_groups3d8[m_row1f8].values[m_selection23c[m_row1f8][m_column1f4]].id24));
            }
            sub_140504440(m_list288);
            m_state1f0 = 1;
            break;
        }
        case 5:
            m_timer450 -= elapsed;
            if (m_timer450 >= 0.0f) break;
            sub_14066d830(this, 1, 1);
            break;
    }
}
}}}  // namespace XG::Game::Menu
