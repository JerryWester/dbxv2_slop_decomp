#include "Game/Common/CharaParamFiles.h"
#include <cstring>
#include "Game/Common/Chara.h"
#include "Game/Common/SpecParamSystem.h"
#include "XG/Path.h"

namespace XG {
namespace Game {
namespace Common {

void sub_140032a20(char* output, const char* format, ...);  // a sprintf

enum { ENDIAN_LITTLE = 0xfffe };

static __forceinline int IsNewFile(const CharaParamHeader* header, const char* tag) {
    return header->m_magic[0] != '!' && strncmp(header->m_magic + 1, tag, 3) == 0 && ENDIAN_LITTLE == header->m_endian;
}

static __forceinline void SetFile(const void* data, const char* tag) {
    CharaParamHeader* header = static_cast<CharaParamHeader*>(const_cast<void*>(data));
    if (IsNewFile(header, tag)) header->m_magic[0] = '!';
}

void SetCharaLipFile(void* data) {
    CharaParamHeader* header = static_cast<CharaParamHeader*>(data);
    if (header != nullptr && header->m_magic[0] != '!') header->m_magic[0] = '!';
}

const CharaLipLine* CharaLipFile::sub_1402c5470() const {
    if (line_num <= 0 || lines < 0x20) return nullptr;
    return reinterpret_cast<const CharaLipLine*>(reinterpret_cast<const char*>(this) + lines);
}

const CharaLipKey* CharaLipLine::sub_1402c5490(const CharaLipFile* file) const {
    if (file == nullptr || keys == 0) return nullptr;
    return reinterpret_cast<const CharaLipKey*>(reinterpret_cast<const char*>(file) + keys);
}

void SetCharaAdvanceTransform(const void* data) { SetFile(data, "CAT"); }

const CharaAdvanceTransform* GetCharaAdvanceTransform(const CharaAdvanceTransformFile* file, int index) {
    if (index < 0 || index >= file->m_num) return nullptr;
    return reinterpret_cast<const CharaAdvanceTransform*>(reinterpret_cast<const char*>(file) + file->m_entries) + index;
}

void SetCharaModelSpec(const void* data) { SetFile(data, "CMS"); }

// Inlined in GetCharaDataFilePath, too.
static __forceinline const CharaModelSpec* FindSpec(const CharaModelSpecFile* file, int chara) {
    if (file == nullptr) return nullptr;
    const int num = file->m_num;
    const CharaModelSpec* specs = file->GetSpecs();
    for (int i = 0; i < num; ++i) {
        const CharaModelSpec* spec = &specs[i];
        if (spec->m_chara == chara) return spec;
    }
    return nullptr;
}

const CharaModelSpec* FindCharaModelSpec(const CharaModelSpecFile* file, int chara) {
    if (file != nullptr) {
        const int num = file->m_num;
        const CharaModelSpec* specs = file->GetSpecs();
        for (int i = 0; i < num; ++i) {
            const CharaModelSpec* spec = &specs[i];
            if (spec->m_chara == chara) return spec;
        }
    }
    return nullptr;
}

const char* GetCharaFilePath(const CharaModelSpecFile* file, int chara, int kind, char* out) {
    char path[128];
    if (GetCharaDataFilePath(file, chara, kind, path) == nullptr) return nullptr;
    sub_140032a20(out, "data/%s", path);
    return out;
}

static const char* s_file_extensions[CharaModelSpec::FILE_NUM] = {
    "bcs", "ean", "ean", "fce.ean", "ean", "amk", "cam.ean", "bac", "bcm", "bai", "ean", "ean", "bdm",
};

const char* GetCharaDataFilePath(const CharaModelSpecFile* file, int chara, int kind, char* out) {
    if (out == nullptr) return nullptr;
    const CharaModelSpec* spec = FindSpec(file, chara);
    if (spec == nullptr) return nullptr;
    if (kind >= CharaModelSpec::FILE_NUM) return nullptr;
    const char* name = spec->m_files[kind] ? reinterpret_cast<const char*>(file) + spec->m_files[kind] : nullptr;
    if (name == nullptr) return nullptr;

    // The battle files of the player's side.
    int is_player = 0;
    switch (kind) {
        case CharaModelSpec::FILE_BAC:
        case CharaModelSpec::FILE_BCM:
        case CharaModelSpec::FILE_BDM:
            is_player = 1;
            break;
    }

    // A name that starts with ../ is one of another character.
    char path[128];
    strcpy(path, name);
    CanonicalizeDelimiter(path);
    char up[16];
    strcpy(up, "../");
    CanonicalizeDelimiter(up);
    if (is_player) {
        if (strncmp(path, up, 3) == 0) {
            sub_140032a20(out, "chara/%s_PLAYER.%s", path + 3, s_file_extensions[kind]);
        } else {
            sub_140032a20(out, "chara/%s/%s_PLAYER.%s", spec->m_code, path, s_file_extensions[kind]);
        }
    } else {
        if (strncmp(path, up, 3) == 0) {
            sub_140032a20(out, "chara/%s.%s", path + 3, s_file_extensions[kind]);
        } else {
            sub_140032a20(out, "chara/%s/%s.%s", spec->m_code, path, s_file_extensions[kind]);
        }
    }
    return out;
}

void SetCombinationSkillCombo(const void* data) { SetFile(data, "CNC"); }

void SetCombinationSkill(const void* data) { SetFile(data, "CNS"); }

void SetCustomSkill(const void* data) { SetFile(data, "CUS"); }

const CustomSkillSet* FindCustomSkillSet(const CustomSkillFile* file, int chara, int costume, int preset) {
    if (file != nullptr && chara >= 0) {
        const CustomSkillSet* found = nullptr;
        const CustomSkillSet* sets = file->GetSets();
        if (sets != nullptr) {
            for (int i = 0; i < file->m_set_num; ++i) {
                if (sets[i].m_chara == chara) {
                    if (sets[i].m_costume == 0) found = &sets[i];
                    if (sets[i].m_costume == costume) found = &sets[i];
                    if (sets[i].m_costume == costume && sets[i].m_preset == preset) return &sets[i];
                }
            }
        }
        return found;
    }
    return nullptr;
}

// The first id of each category.
static const int s_first_skill_ids[SKILL_CATEGORY_NUM] = {0, 5000, 10000, 15000, 20000, 25000};

const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int id) {
    int category = SKILL_CATEGORY_NUM - 1;
    for (; category >= 0; --category) {
        if (id >= s_first_skill_ids[category]) break;
    }
    if (category < 0) return nullptr;

    const CustomSkill* found = nullptr;
    if (file != nullptr && id >= 0) {
        const int num = file->m_skill_nums[category];
        for (int i = 0; i < num; ++i) {
            const CustomSkill* skills = GetCustomSkills(file, category);
            if (skills != nullptr && skills[i].m_id == id) {
                found = &skills[i];
                break;
            }
        }
    }
    return found;
}

static const int s_category_of_slot[CustomSkillSet::SLOT_NUM] = {
    SKILL_SUPER, SKILL_SUPER, SKILL_SUPER, SKILL_SUPER, SKILL_ULTIMATE, SKILL_ULTIMATE, SKILL_EVASIVE, SKILL_KI_BLAST, SKILL_AWAKEN,
};

const CustomSkill* FindCustomSkillOfSlot(const CustomSkillFile* file, int slot, int id) {
    return FindCustomSkill(file, s_category_of_slot[slot], id);
}

const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int category, int id) {
    if (file != nullptr && id >= 0) {
        const int num = file->m_skill_nums[category];
        for (int i = 0; i < num; ++i) {
            const CustomSkill* skills = GetCustomSkills(file, category);
            if (skills != nullptr && skills[i].m_id == id) return &skills[i];
        }
    }
    return nullptr;
}

const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int category, const char* code) {
    if (file == nullptr || code == nullptr || code[0] == 0) return nullptr;
    for (int i = 0; i < file->m_skill_nums[category]; ++i) {
        const CustomSkill* skills = GetCustomSkills(file, category);
        if (skills != nullptr && _strnicmp(skills[i].m_code, code, 7) == 0) return &skills[i];
    }
    return nullptr;
}

int GetFirstSkillId(int category) {
    if (category < 0 || category > SKILL_CATEGORY_NUM - 1) category = 0;
    return s_first_skill_ids[category];
}

const CustomSkill* GetCustomSkills(const CustomSkillFile* file, int category) {
    if (category < 0 || category > SKILL_CATEGORY_NUM - 1) return nullptr;
    if (file->m_skills[category] < sizeof(CustomSkillFile)) return nullptr;
    return reinterpret_cast<const CustomSkill*>(reinterpret_cast<const char*>(file) + file->m_skills[category]);
}

const CharaCostumeRow* FindCharaCostumeRow(const CharaCostumeFile* file, int chara, int costume) {
    if (file == nullptr) return nullptr;
    const int num = file->m_num;
    if (num <= 0 || file->m_rows < sizeof(CharaCostumeFile)) return nullptr;
    const CharaCostumeRow* rows =
        reinterpret_cast<const CharaCostumeRow*>(reinterpret_cast<const char*>(file) + file->m_rows);
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < num; ++i) {
        const CharaCostumeRow* row = &rows[i];
        if (row->m_chara == chara && row->m_costume == costume) return row;
    }
    return nullptr;
}

void ReadLevelValues(const void* data, float* out) {
    const float* in = static_cast<const float*>(data);
    out[LEVEL_HEALTH] = in[LEVEL_HEALTH];
    out[LEVEL_KI] = in[LEVEL_KI];
    out[LEVEL_KI_GAIN] = in[LEVEL_KI_GAIN];
    out[LEVEL_STAMINA] = in[LEVEL_STAMINA];
    out[LEVEL_STAMINA_RECOVERY] = in[LEVEL_STAMINA_RECOVERY];
    out[LEVEL_STAMINA_ATTACK] = in[LEVEL_STAMINA_ATTACK];
    out[LEVEL_STAMINA_DEFENCE] = in[LEVEL_STAMINA_DEFENCE];
    out[LEVEL_BASIC_ATTACK] = in[LEVEL_BASIC_ATTACK];
    out[LEVEL_BASIC_KI_BLAST] = in[LEVEL_BASIC_KI_BLAST];
    out[LEVEL_STRIKE_ATTACK] = in[LEVEL_STRIKE_ATTACK];
    out[LEVEL_KI_BLAST_ATTACK] = in[LEVEL_KI_BLAST_ATTACK];
    out[LEVEL_BASIC_DEFENCE] = in[LEVEL_BASIC_DEFENCE];
    out[LEVEL_BASIC_KI_BLAST_DEFENCE] = in[LEVEL_BASIC_KI_BLAST_DEFENCE];
    out[LEVEL_STRIKE_DEFENCE] = in[LEVEL_STRIKE_DEFENCE];
    out[LEVEL_KI_BLAST_DEFENCE] = in[LEVEL_KI_BLAST_DEFENCE];
    out[LEVEL_SPEED_70] = in[LEVEL_SPEED_70];
    out[LEVEL_SPEED_74] = in[LEVEL_SPEED_74];
    out[LEVEL_SPEED_78] = in[LEVEL_SPEED_78];
    out[LEVEL_SPEED_7C] = in[LEVEL_SPEED_7C];
    out[LEVEL_FORM_RATE] = in[LEVEL_FORM_RATE];
    out[LEVEL_VALUE_84] = in[LEVEL_VALUE_84];
    out[LEVEL_VALUE_88] = in[LEVEL_VALUE_88];
    out[LEVEL_VALUE_8C] = in[LEVEL_VALUE_8C];
    out[LEVEL_REVIVE_HEALTH] = in[LEVEL_REVIVE_HEALTH];
    out[LEVEL_REVIVE_SPEED] = in[LEVEL_REVIVE_SPEED];
    out[LEVEL_REVIVE_RANGE] = in[LEVEL_REVIVE_RANGE];
    out[LEVEL_SHARE_KI] = in[LEVEL_SHARE_KI];
    out[LEVEL_SHARE_STAMINA] = in[LEVEL_SHARE_STAMINA];
    out[LEVEL_SHARE_HEALTH] = in[LEVEL_SHARE_HEALTH];
    out[LEVEL_SHARE_AC] = in[LEVEL_SHARE_AC];
    out[LEVEL_SHARE_B0] = in[LEVEL_SHARE_B0];
    out[LEVEL_SHARE_B4] = in[LEVEL_SHARE_B4];
}

// Numbers the levels from 1 on and finds their values, which follow the table.
void SetLevelFile(PsaHeader* table, int) {
    enum { LEVEL_SIZE = LEVEL_VALUE_NUM * sizeof(float) };
    if (table->magic[0] == '!' || strncmp(table->magic + 1, "LCP", 3) != 0 || ENDIAN_LITTLE != table->endian) return;
    char* const base = reinterpret_cast<char*>(table);
    unsigned short data = static_cast<unsigned short>(table->header_size + (table->count + 1) * sizeof(PsaEntry));
    for (unsigned int i = 0; i < table->count; ++i) {
        PsaEntry* entry = reinterpret_cast<PsaEntry*>(base + table->header_size) + i;
        entry->offset = static_cast<unsigned int>(base + data - reinterpret_cast<char*>(entry));
        entry->id = i + 1;
        data += LEVEL_SIZE;
    }
    table->magic[0] = '!';
}

PsaEntry* GetLevelEntry(int level, PsaHeader* table) {
    return reinterpret_cast<PsaEntry*>(reinterpret_cast<char*>(table) + table->header_size) + ((level ? level : 1) - 1);
}

const void* GetLevelData(const PsaEntry* entry) { return reinterpret_cast<const char*>(entry) + entry->offset; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
