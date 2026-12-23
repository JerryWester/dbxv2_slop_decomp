#pragma once
#include "Game/Common/CharaCustomDefault.h"

namespace XG {
namespace Game {
namespace Common {

// The parameter files of the characters. All begin with '#' and a tag of three
// letters; the byte is '!' once the file has been set up. Offsets count from
// the start of the file. GUESS: all names.
struct CharaParamHeader {
    char m_magic[4];
    unsigned short m_endian;  // +0x04
};

// data/system/char_model_spec.cms: the characters and their files.
struct CharaModelSpec {
    enum FileKind {
        FILE_BCS,
        FILE_EAN,
        FILE_EAN_2,
        FILE_FCE_EAN,
        FILE_EAN_4,
        FILE_AMK,
        FILE_CAM_EAN,
        FILE_BAC,  // actions
        FILE_BCM,  // commands
        FILE_BAI,  // computer opponent
        FILE_EAN_10,
        FILE_EAN_11,
        FILE_BDM,  // hits
        FILE_NUM
    };

    int m_chara;
    char m_code[4];                  // +0x04 also the folder of the files
    unsigned char m_unk08[0x12];
    unsigned char m_body_shape;      // +0x1a part set the character starts with, 0 for none
    unsigned char m_unk1b[5];
    unsigned int m_files[FILE_NUM];  // +0x20 offsets of the names without extension, 0 for none
};

struct CharaModelSpecFile : CharaParamHeader {
    const CharaModelSpec* GetSpecs() const {
        return m_num <= 0 ? nullptr
               : m_specs < sizeof(CharaModelSpecFile)
                   ? nullptr
                   : reinterpret_cast<const CharaModelSpec*>(reinterpret_cast<const char*>(this) + m_specs);
    }

    int m_num;             // +0x08
    unsigned int m_specs;  // +0x0c
};

// data/system/char_advance_transform.cat: the forms a character turns into.
struct CharaAdvanceTransform {
    short m_chara;
    short m_costume;          // +0x02
    short m_preset;           // +0x04
    short m_skill;            // +0x06 counted from the first awaken skill
    unsigned char m_unk08[8];
    unsigned char m_flags;    // +0x10
    unsigned char m_unk11[3];
    signed char m_form;       // +0x14 counted from 0, -1 for none
    signed char m_level;      // +0x15
    unsigned char m_unk16[2];
};

struct CharaAdvanceTransformFile : CharaParamHeader {
    short m_num;     // +0x06
    unsigned int m_entries;  // +0x08
};

// data/system/custom_skill.cus: the skills and the sets the characters have.
enum SkillCategory {
    SKILL_SUPER,
    SKILL_ULTIMATE,
    SKILL_EVASIVE,
    SKILL_UNKNOWN,
    SKILL_KI_BLAST,
    SKILL_AWAKEN,
    SKILL_CATEGORY_NUM
};

struct CustomSkillSet {
    enum { SLOT_NUM = 9 };  // four super, two ultimate, evasive, ki blast, awaken

    int m_chara;
    int m_costume;             // +0x04
    short m_skills[SLOT_NUM];  // +0x08 counted from the first of the category
    short m_preset;            // +0x1a
    int m_unk1c;
};

struct CustomSkill {
    char m_code[8];
    short m_id;  // +0x08 every category has its own range
    unsigned char m_unk0a[0x52];
};

struct CustomSkillFile : CharaParamHeader {
    const CustomSkillSet* GetSets() const {
        if (m_sets < sizeof(CustomSkillFile)) return nullptr;
        return reinterpret_cast<const CustomSkillSet*>(reinterpret_cast<const char*>(this) + m_sets);
    }

    int m_set_num;                               // +0x08
    unsigned int m_sets;                         // +0x0c
    int m_skill_nums[SKILL_CATEGORY_NUM];        // +0x10
    unsigned int m_skills[SKILL_CATEGORY_NUM];   // +0x28
};

// A file with one row for a costume of a character: how CharaIkBody puts its
// feet on the ground.
struct CharaCostumeRow {
    short m_chara;
    short m_costume;      // +0x02
    float m_unk04;
    float m_max_offset;   // +0x08 of the body
    float m_cast_up;      // +0x0c way of the ray above and below the foot
    float m_cast_down;    // +0x10
    float m_step_limit;   // +0x14
    float m_end_offset;   // +0x18 height of the ankle over the ground
    float m_toe_offset;   // +0x1c and of the toes
    float m_unk20;
    float m_unk24;
    float m_unk28;        // a foot is only put down below this value of its node
    float m_unk2c;
    float m_unk30;
    float m_height;       // +0x34 moves the whole character
    unsigned int m_flags;  // +0x38 1: has toes, 2: leaves the feet as they are
};

struct CharaCostumeFile : CharaParamHeader {
    int m_num;            // +0x08
    unsigned int m_rows;  // +0x0c
};

void SetCharaLipFile(void* data);                // 0x1402c5460
void SetCharaAdvanceTransform(const void* data);  // 0x1402c54b0
const CharaAdvanceTransform* GetCharaAdvanceTransform(const CharaAdvanceTransformFile* file, int index);  // 0x1402c54f0
void SetCharaModelSpec(const void* data);         // 0x1402c5520
const CharaModelSpec* FindCharaModelSpec(const CharaModelSpecFile* file, int chara);  // 0x1402c5560
// The path of a file of a character, from the working folder and from data.
// Null when it has none.
const char* GetCharaFilePath(const CharaModelSpecFile* file, int chara, int kind, char* out);      // 0x1402c55b0
const char* GetCharaDataFilePath(const CharaModelSpecFile* file, int chara, int kind, char* out);  // 0x1402c5610
void SetCombinationSkillCombo(const void* data);  // 0x1402c57b0
void SetCombinationSkill(const void* data);       // 0x1402c57f0
void SetCustomSkill(const void* data);            // 0x1402c5830
// The skills of a character. Without a set of the costume and the preset it is
// the last set of the character for the costume or for costume 0.
const CustomSkillSet* FindCustomSkillSet(const CustomSkillFile* file, int chara, int costume, int preset);  // 0x1402c5870
const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int id);                      // 0x1402c5930
const CustomSkill* FindCustomSkillOfSlot(const CustomSkillFile* file, int slot, int id);      // 0x1402c5a10
const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int category, int id);        // 0x1402c5a30
const CustomSkill* FindCustomSkill(const CustomSkillFile* file, int category, const char* code);  // 0x1402c5ad0
int GetFirstSkillId(int category);                                                            // 0x1402c5b70
const CustomSkill* GetCustomSkills(const CustomSkillFile* file, int category);                // 0x1402c5b90
const CharaCostumeRow* FindCharaCostumeRow(const CharaCostumeFile* file, int chara, int costume);  // 0x1402c5bb0
void ReadLevelValues(const void* data, float* values);           // 0x1402c5c10
void SetLevelFile(PsaHeader* table, int is_other);               // 0x1402c5cd0
PsaEntry* GetLevelEntry(int level, PsaHeader* table);            // 0x1402c5d70
const void* GetLevelData(const PsaEntry* entry);                 // 0x1402c5d90

}  // namespace Common
}  // namespace Game
}  // namespace XG
