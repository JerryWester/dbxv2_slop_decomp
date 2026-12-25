#include "Game/CharaRoster.h"

#include <string.h>

#include "Game/Common/CharaNames.h"
#include "Game/Menu/TextUtil.h"

namespace XG {
namespace Game {

namespace Menu {
class Main;
extern Main* g_menu_main;                // dat_1415681d0
TextTables* sub_140668cb0(Main* menu);   // 0x140668cb0
}

struct MasterEntry {
    const char* m_code00;
    int m_npc08;  // -1: unused
};
struct MasterName {
    int m_id00;
    std::string m_name08;
};
struct PartnerEntry {
    const char* m_code00;
    int m_index08;  // -1: unused
    int m_costume0c;
    int m_unk10;
    int m_unk14;
};

enum { MASTER_NUM = 40, MASTER_STEP_NUM = 4, PARTNER_NUM = 111, PARTNER_UNK10_NONE = 0x44 };

extern MasterEntry g_masters[MASTER_NUM];                             // dat_1414b96e0
extern MasterName g_master_names[22];                                 // dat_1414b9960
extern const int g_master_values[MASTER_NUM][MASTER_STEP_NUM];        // dat_1410a6540
extern PartnerEntry g_partners[PARTNER_NUM];                          // dat_1414b9cd0

namespace {

// The bodies of the functions of the same meaning below. The game calls those from other files and has
// their text in place in this one.
inline int TestIndex(unsigned int index) { return index <= PARTNER_NUM - 1; }

inline int TestPartner(int index) {
    if (TestIndex(index) && g_partners[index].m_index08 != -1) {
        return 1;
    }
    return 0;
}

inline int TestLaterPartner(int index) {
    if (!TestPartner(index)) {
        return 0;
    }
    if ((index >= 47 && index <= 56) || (index >= 57 && index <= 110)) {
        return 1;
    }
    return 0;
}

inline int FindCharaId(int index) {
    if (index >= 0 && index < PARTNER_NUM && g_partners[index].m_index08 != -1) {
        return CharCodeToId(g_partners[index].m_code00);
    }
    return -1;
}

}  // namespace

int MasterIndex::GetFlag(unsigned int* flag) const {
    if (m_index >= 12) {
        return 0;
    }
    *flag = 0x10000 << m_index;
    return 1;
}

int MasterIndex::GetNpcId() const { return g_masters[m_index].m_npc08; }

const char* MasterIndex::GetCharaCode() const { return g_masters[m_index].m_code00; }

int FindMasterOfChara(int chara) { return FindMasterByCode(GetCharacterCode(chara)); }

int FindMasterByCode(const char* code) {
    if (code == nullptr) {
        return -1;
    }
    if (CharCodeToId(code) == -1) {
        return -1;
    }
    for (int i = 0; i < sizeof(g_masters) / sizeof(g_masters[0]); ++i) {
        if (_stricmp(code, g_masters[i].m_code00) == 0) {
            return i;
        }
    }
    return -1;
}

int IsMasterNpc(const int& npc) {
    for (int i = 0; i < sizeof(g_masters) / sizeof(g_masters[0]); ++i) {
        if (g_masters[i].m_npc08 == npc) {
            return 1;
        }
    }
    return 0;
}

int FindMasterIdByName(const std::string& name) {
    for (unsigned int i = 0; i < sizeof(g_master_names) / sizeof(g_master_names[0]); ++i) {
        if (name.compare(g_master_names[i].m_name08) == 0) {
            return g_master_names[i].m_id00;
        }
    }
    return 0;
}

int GetMasterValue(int master, int step) {
    if (static_cast<unsigned int>(master) < MASTER_NUM && static_cast<unsigned int>(step) < MASTER_STEP_NUM) {
        return g_master_values[master][step];
    }
    return 0;
}

int IsPartnerUnk14(int index) {
    if (!TestPartner(index)) {
        return 0;
    }
    if (TestLaterPartner(index) && g_partners[index].m_unk14 != 1) {
        return 0;
    }
    return 1;
}

int GetPartnerOfMaster(int master) {
    if (master < 0 || master >= MASTER_NUM) {
        return -1;
    }
    if (!TestPartner(master)) {
        return -1;
    }
    return master;
}

const char* GetPartnerCode(int index) {
    if (!TestPartner(index)) {
        return nullptr;
    }
    return g_partners[index].m_code00;
}

int GetPartnerCharaId(int index) { return FindCharaId(index); }

int GetPartnerUnk10(int index) {
    if (!TestPartner(index)) {
        return PARTNER_UNK10_NONE;
    }
    return g_partners[index].m_unk10;
}

int FindPartnerOfChara(int chara) { return FindPartnerByCode(GetCharacterCode(chara)); }

int FindPartnerByCode(const char* code) {
    if (code != nullptr && CharCodeToId(code) != -1) {
        for (int i = 0; i < PARTNER_NUM; ++i) {
            if (g_partners[i].m_index08 != -1 && _stricmp(code, g_partners[i].m_code00) == 0) {
                return i;
            }
        }
    }
    return -1;
}

const wchar_t* GetPartnerName(int index) {
    if (TestPartner(index)) {
        Menu::Main* menu = Menu::g_menu_main;
        if (menu != nullptr) {
            int costume = g_partners[index].m_costume0c;
            int chara = FindCharaId(index);
            return Menu::sub_140668cb0(menu)->GetCharaName(chara, costume);
        }
    }
    return L"Unknown Character";
}

// GetPartnerName of GetPartnerOfMaster, both in place.
const wchar_t* GetMasterName(int master) {
    int index = master;
    if (master < 0 || master >= MASTER_NUM) {
        index = -1;
    } else if (!TestPartner(index)) {
        index = -1;
    }
    if (TestPartner(index)) {
        Menu::Main* menu = Menu::g_menu_main;
        if (menu != nullptr) {
            int costume = g_partners[index].m_costume0c;
            int chara = FindCharaId(index);
            return Menu::sub_140668cb0(menu)->GetCharaName(chara, costume);
        }
    }
    return L"Unknown Character";
}

int IsLaterPartner(int index) { return TestLaterPartner(index); }

int IsPartnerChara(int chara) { return FindPartnerByCode(GetCharacterCode(chara)) != -1; }

int IsPartnerCode(const char* code) { return FindPartnerByCode(code) != -1; }

int IsPartnerIndex(unsigned int index) { return TestIndex(index); }

int IsPartner(int index) { return TestPartner(index); }

}  // namespace Game
}  // namespace XG
