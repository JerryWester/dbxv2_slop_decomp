#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/Tutorial.h"

#include "Game/Common/InputMgr.h"
#include "Game/Common/Message/File.h"

namespace XG { namespace Game {
int sub_1402b9400();  // 0x1402b9400, 1 takes other glyphs for some buttons

namespace Menu {
const Common::Message::MsgData* sub_14066d140(OggyBase* self);  // loaded message data

namespace {
enum { CONTROL_KEYBOARD = 2 };

struct TutorialGlyph {
    unsigned int glyph;
    const wchar_t* text;
};

struct TutorialGlyphList {
    int m_unk00;
    int m_unk04;
    TutorialGlyph m_glyphs[13];
};
static_assert(sizeof(TutorialGlyphList) == 0xd8, "stride of the lists");

// Replaces a glyph of the lists.
struct TutorialGlyphChange {
    unsigned int m_list;
    unsigned int m_index;
    TutorialGlyph m_glyph;
};
static_assert(sizeof(TutorialGlyphChange) == 0x18, "stride of the changes");
}  // namespace

// GUESS: a helper without members; the game passes the address of an instance.
struct TutorialControl {
    int GetPicture();  // 0x140611260, which of the pictures fits the control, or -1
};

extern const char* g_tutorial_files[2];        // dat_1414be3f0, movie and textures
extern const char* g_tutorial_table_files[2];  // dat_1414be400
extern const TutorialGlyphList g_tutorial_glyph_lists[2];      // dat_1410d5f70
extern const TutorialGlyphChange g_tutorial_glyph_changes[2];  // dat_1410d6120

Tutorial::Tutorial(const Param& param)
    : OggyBaseSe(2, 53), m_is_loaded1f0(0), m_id1f4(param.m_id), m_id1f8(param.m_id), m_page1fc(0), m_files480(2),
      m_unk4a0(0), m_unk4a4(param.m_unk20), m_has_foreign_guide4a8(param.m_guide != nullptr),
      m_guide4b0(param.m_guide ? param.m_guide : XG_NEW ButtonGuide), m_unk4b8(param.m_unk28), m_unk4c0(nullptr),
      m_unk4c8(nullptr), m_records4d0(param.m_records), m_count4d8(param.m_count), m_text4e0(L""), m_table500(0) {
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_tutorial_files[i], 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/tutorial_text", 1);
    vf05();
    if (param.m_is_figure_battle) m_table500 = 1;
    if (param.m_records) {
        m_is_loaded1f0 = 1;
    } else {
        SetTableFile(&m_files480, m_table500);
        Battle::RequestCharacterFiles(&m_files480);
    }
    if (!param.m_is_passive && !m_has_foreign_guide4a8 && m_guide4b0) m_guide4b0->sub_1402c75d0(0x13);
}

// Inline: only the deleting destructor has its code.
inline Tutorial::~Tutorial() {
    if (!m_records4d0 || m_unk4c0 || m_unk4c8) {
        if (m_unk4c0) {
            HeapFree(m_unk4c0);
            m_unk4c0 = nullptr;
        }
        if (m_unk4c8) {
            HeapFree(m_unk4c8);
            m_unk4c8 = nullptr;
        }
        if (m_records4d0) {
            delete[] m_records4d0;
            m_records4d0 = nullptr;
        }
    }
    if (!m_has_foreign_guide4a8 && m_guide4b0) {
        delete m_guide4b0;
        m_guide4b0 = nullptr;
    }
}

void Tutorial::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (!m_has_foreign_guide4a8 && m_guide4b0) m_guide4b0->vf11(ctx);
}

Tutorial::Record* Tutorial::FindRecord(int id) {
    for (unsigned int i = 0; i < m_count4d8; ++i) {
        if (m_records4d0[i].m_id == id) return &m_records4d0[i];
    }
    return nullptr;
}

void Tutorial::SetTableFile(Battle::CharacterFileTable* files, unsigned int kind) {
    Battle::SetCharacterFile(files, kind, g_tutorial_table_files[kind], 1, 0x80);
}

int Tutorial::SetPage(int page) {
    const Record* record = FindRecord(m_id1f4);
    m_page1fc = page;
    return page < 0 || page >= record->m_page_count;
}

int TutorialControl::GetPicture() {
    Common::InputMgr* input = Common::InputMgr::GetInstancePtr();
    int control = input->GetControlType();
    int pad = input->GetCurrentPadType();
    switch (control) {
    case 0:
        return 3;
    case 1:
        return pad == 4 || pad == 5 ? 2 : 1;
    case CONTROL_KEYBOARD:
        return 0;
    }
    return -1;
}

// Some pictures show buttons; there is one for each kind of control.
void Tutorial::SelectPicture() {
    static TutorialControl control;
    struct Picture {
        std::wstring name;
        std::wstring names[4];  // keyboard, other pad, PS4 pad, not used
    };
    static const Picture pictures[] = {
        {L"IMG_TUTORIAL_TB_TUT_008_01_T", {L"IMG_TUTORIAL_TB_TUT_008_01_KEYBOARD", L"IMG_TUTORIAL_TB_TUT_008_01_DINPUT", L"IMG_TUTORIAL_TB_TUT_008_01_PS4", L""}},
        {L"IMG_TUTORIAL_LBY_TUT_400_01_T", {L"IMG_TUTORIAL_LBY_TUT_400_01_KEYBOARD", L"IMG_TUTORIAL_LBY_TUT_400_01_DINPUT", L"IMG_TUTORIAL_LBY_TUT_400_01_PS4", L""}},
        {L"IMG_TUTORIAL_LBY_TUT_402_02_T", {L"IMG_TUTORIAL_LBY_TUT_402_02_KEYBOARD", L"IMG_TUTORIAL_LBY_TUT_402_02_DINPUT", L"IMG_TUTORIAL_LBY_TUT_402_02_PS4", L""}},
        {L"IMG_TUTORIAL_LBY_TUT_405_01_T", {L"IMG_TUTORIAL_LBY_TUT_405_01_KEYBOARD", L"IMG_TUTORIAL_LBY_TUT_405_01_DINPUT", L"IMG_TUTORIAL_LBY_TUT_405_01_PS4", L""}},
        {L"IMG_TUTORIAL_LBY_TUT_405_02_T", {L"IMG_TUTORIAL_LBY_TUT_405_02_KEYBOARD", L"IMG_TUTORIAL_LBY_TUT_405_02_DINPUT", L"IMG_TUTORIAL_LBY_TUT_405_02_PS4", L""}},
        {L"IMG_TUTORIAL_LBY_TUT_423_03_T", {L"IMG_TUTORIAL_LBY_TUT_423_03_KEYBOARD", L"IMG_TUTORIAL_LBY_TUT_423_03_DINPUT", L"IMG_TUTORIAL_LBY_TUT_423_03_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_510_02_T", {L"IMG_TUTORIAL_UPD_TUT_510_02_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_510_02_DINPUT", L"IMG_TUTORIAL_UPD_TUT_510_02_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_529_03_T", {L"IMG_TUTORIAL_UPD_TUT_529_03_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_529_03_DINPUT", L"IMG_TUTORIAL_UPD_TUT_529_03_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_531_02_T", {L"IMG_TUTORIAL_UPD_TUT_531_02_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_531_02_DINPUT", L"IMG_TUTORIAL_UPD_TUT_531_02_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_531_03_T", {L"IMG_TUTORIAL_UPD_TUT_531_03_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_531_03_DINPUT", L"IMG_TUTORIAL_UPD_TUT_531_03_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_536_02_T", {L"IMG_TUTORIAL_UPD_TUT_536_02_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_536_02_DINPUT", L"IMG_TUTORIAL_UPD_TUT_536_02_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_548_02_T", {L"IMG_TUTORIAL_UPD_TUT_548_02_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_548_02_DINPUT", L"IMG_TUTORIAL_UPD_TUT_548_02_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_548_03_T", {L"IMG_TUTORIAL_UPD_TUT_548_03_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_548_03_DINPUT", L"IMG_TUTORIAL_UPD_TUT_548_03_PS4", L""}},
        {L"IMG_TUTORIAL_UPD_TUT_551_01_T", {L"IMG_TUTORIAL_UPD_TUT_551_01_KEYBOARD", L"IMG_TUTORIAL_UPD_TUT_551_01_DINPUT", L"IMG_TUTORIAL_UPD_TUT_551_01_PS4", L""}},
    };
    for (const Picture& picture : pictures) {
        if (picture.name == m_names2a0[1]) {
            int index = control.GetPicture();
            if (index != -1) {
                const std::wstring& name = picture.names[index];
                if (!name.empty()) m_names2a0[1] = name;
            }
            return;
        }
    }
}

const wchar_t* Tutorial::FindLine(const wchar_t* key) {
    using Common::Message::MsgData;
    const MsgData* data = sub_14066d140(this);
    {
        std::wstring pc_key(key);
        pc_key += L"_PC";
        const unsigned int index = MsgData::FindEntryW(data, pc_key.c_str());
        if (index < MsgData::GetCount(data)) return static_cast<const wchar_t*>(MsgData::GetText(data, index, 0));
    }
    const unsigned int index = MsgData::FindEntryW(data, key);
    if (index < MsgData::GetCount(data)) return static_cast<const wchar_t*>(MsgData::GetText(data, index, 0));
    return key;
}

void Tutorial::UpdateGuide(float elapsed) {
    if (m_guide4b0) m_guide4b0->vf09(elapsed);
}

unsigned int GetTutorialGlyph(unsigned int list, unsigned int index) {
    if (sub_1402b9400() == 1) {
        for (unsigned int i = 0; i < 2; ++i) {
            if (g_tutorial_glyph_changes[i].m_list == list && g_tutorial_glyph_changes[i].m_index == index) {
                return g_tutorial_glyph_changes[i].m_glyph.glyph;
            }
        }
    }
    unsigned int glyph = g_tutorial_glyph_lists[list].m_glyphs[index].glyph;
    if (Common::InputMgr::GetInstancePtr()->GetControlType() == CONTROL_KEYBOARD) {
        switch (glyph) {
        case 6:
            glyph = 0xf8;
            break;
        case 7:
            glyph = 0x19;
            break;
        case 8:
            glyph = 7;
            break;
        case 10:
            glyph = 0xe9;
            break;
        }
    }
    return glyph;
}

const wchar_t* GetTutorialGlyphText(unsigned int list, unsigned int index) {
    if (sub_1402b9400() == 1) {
        for (unsigned int i = 0; i < 2; ++i) {
            if (g_tutorial_glyph_changes[i].m_list == list && g_tutorial_glyph_changes[i].m_index == index) {
                return g_tutorial_glyph_changes[i].m_glyph.text;
            }
        }
    }
    return g_tutorial_glyph_lists[list].m_glyphs[index].text;
}

int FindTutorialGlyphList(int unk00, int unk04) {
    for (unsigned int i = 0; i < 2; ++i) {
        if (unk00 == g_tutorial_glyph_lists[i].m_unk00 && unk04 == g_tutorial_glyph_lists[i].m_unk04) return i;
    }
    return -1;
}

int IsTutorialGlyphShown(unsigned int list, unsigned int index) {
    unsigned int glyph = GetTutorialGlyph(list, index);
    const wchar_t* text = GetTutorialGlyphText(list, index);
    if (glyph >= 0x185 || !text || !*text) return 0;
    return 1;
}
}}}  // namespace XG::Game::Menu
