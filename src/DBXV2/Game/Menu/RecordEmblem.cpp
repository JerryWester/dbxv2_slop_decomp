#include "Game/Menu/RecordEmblem.h"

#include <cstdint>
#include <cstdlib>

namespace XG {
namespace Game {
namespace Menu {

// dat_1414bce08 points at "data/system/StreetNameParam.snp".
extern const char* g_street_name_param_path;
extern int g_1414bce80;
extern void* g_14158d110;
int sub_14066d5a0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
void sub_14066d890(OggyBase* self, int first, int second, int third);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, std::uintptr_t first, std::uintptr_t second);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_140686630(const void* file);
int sub_1404c0490();
void sub_1406a3b90();
void sub_1406a3f20();
int sub_140730d10(void* save);

namespace {
// GUESS: same acquire/release pair LobbyMenu wraps around save access.
struct EmblemSaveReference {
    EmblemSaveReference() { sub_1406a3b90(); }
    ~EmblemSaveReference() { sub_1406a3f20(); }
};
}  // namespace

RecordEmblem::~RecordEmblem() {
    EmblemSaveSync* sync = g_emblem_sys_8310->Func828C70();
    EmblemTable1* tbl1 = sync->GetTable1();
    EmblemTable2* tbl2 = sync->GetTable2();

    int idx = 0;
    for (int i = 0; i < m_vecs1f8[0].size(); ++i) {
        int flag;
        if (m_vecs1f8[0][i].m_unk10 != 0 && m_vecs1f8[1][i].m_unk10 != 0) {
            flag = 1;
        } else {
            flag = 0;
        }
        if (m_vecs1f8[0][i].m_unk08 == 0) {
            tbl1->Func84DC20(idx, flag);
            ++idx;
        }
    }

    for (int i = 0; i < m_vec240.size(); ++i) {
        tbl2->Func84DC60(i, m_vec240[i].m_unk10);
    }

    m_vecs1f8[0].clear();
    m_vecs1f8[1].clear();
    m_vec240.clear();

    Func66DBD0();

    if (m_sub3e0 != nullptr) {
        delete m_sub3e0;
        m_sub3e0 = nullptr;
    }

    Battle::ReleaseCharacterFiles(&m_char_files);
}

// NON_MATCHING (tooling): instructions and relocations are identical except
// the magic-static guard's _Init_thread_epoch section offset. Retail resolved
// it to 4 and the cut target carries no SECREL relocation for it (#571).
void RecordEmblem::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    Common::OggyUiPrefix* ui = m_ui40;
    if (ui == nullptr) {
        if (!OggyBase::vf07() || !Battle::AreCharacterFilesReady(&m_char_files)) return;
        OggyBase::vf08(0, -1, -1);
        sub_14066d890(this, 4, 0, 0);
        m_street_names3d8 = Battle::GetLoadedCharacterFileByPath(&m_char_files, g_street_name_param_path);
        sub_140686630(m_street_names3d8);
        Func5B4DD0(m_vecs1f8);

        static int s_emblem_count = sub_1404c0490() * 3 + 0xb;
        EmblemTable2* table = g_emblem_sys_8310->Func828C70()->GetTable2();
        for (int i = 0; i < s_emblem_count; ++i) {
            int available;
            int fresh;
            if (i != 0) {
                int seen = table->Func84DB30(i);
                int checked = table->Func84DB70(i);
                available = Func5B68D0(i - 1);
                fresh = available && (!seen || checked) ? 1 : 0;
            } else {
                available = 1;
                fresh = 0;
            }
            EmblemEntry entry;
            entry.m_unk04 = i;
            entry.m_unk10 = fresh;
            entry.m_unk0c = available;
            entry.m_unk08 = 0;
            if (i == 0 || Func5B5E50(i - 1)) m_vec240.push_back(entry);
            if (fresh) table->Func84DBE0(i, 1);
        }
        Func5B5180();

        const wchar_t* keys[5] = {
            L"TRD_STR_03_000", L"TRD_STR_03_001", L"TRD_STR_03_004", L"TRD_STR_03_005", L"TRD_STR_03_006",
        };
        for (int i = 0; i < 5; ++i) sub_1402c8340(this, 0x2b + i, sub_14066d170(this, keys[i], 1, 0));

        EmblemSaveData* save = g_emblem_sys_8310->GetSaveData();
        int has_name;
        {
            EmblemSaveReference reference;
            has_name = sub_140730d10(g_14158d110);
        }
        if (has_name) {
            EmblemSaveReference reference;
            if (*reinterpret_cast<void**>(static_cast<char*>(g_14158d110) + 0x6520) ==
                *reinterpret_cast<void**>(static_cast<char*>(g_14158d110) + 0x6528)) {
                sub_1402c82a0(this, 0x3a, save->Func4BD4F0() != 0);
            } else {
                abort();
            }
        } else {
            sub_1402c82a0(this, 0x3a, 0);
        }
        m_built3b4 = 1;
    } else {
        sub_140698b90(sub_140698980(), ui, &g_1414bce80);
        OggyBase::vf09(elapsed);
    }
}

void RecordEmblem::vf14(const OggyEventPrefix* event) {
    OggyBase::vf14(event);
    m_event3b0 = 1;
}

void RecordEmblem::vf15(const OggyEventPrefix* event) {
    OggyBase::vf15(event);
    sub_1402c82a0(this, 0x2a, -1);
}

void RecordEmblem::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
        switch (static_cast<int>(event->first_number)) {
        case 0:
            m_index1f0 = value;
            sub_1402c82a0(this, 0x29, Func5B5540(value));
            break;
        case 1:
            Func5B85F0(value);
            break;
        case 2:
            Func5B8180(value);
            break;
        case 3:
            Func5B5430(value);
            break;
        case 4:
            m_tab1f4 = value;
            m_index1f0 = 0;
            sub_1402c82a0(this, 0x29, Func5B5540(0));
            break;
        }
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
