#include "Game/Common/CmnCharaResource.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

// Each turns the offsets of a loaded file into pointers and keeps the table.
// GUESS: names, from the file each one gets.
void SetCharaModelSpec(const void* data);         // 0x1402c5520
void SetCustomSkill(const void* data);            // 0x1402c5830
void SetCombinationSkill(const void* data);       // 0x1402c57f0
void SetCombinationSkillCombo(const void* data);  // 0x1402c57b0
void SetThrowActionBranch(const void* data);      // 0x1402c68b0
void SetCharaAdvanceTransform(const void* data);  // 0x1402c54b0

enum FileIndex {
    FILE_MODEL_SPEC,
    FILE_CUSTOM_SKILL,
    FILE_COMBINATION_SKILL,
    FILE_COMBINATION_SKILL_COMBO,
    FILE_THROW_ACTION_BRANCH,
    FILE_MENU_SKILL,
    FILE_MENU_TALISMAN,
    FILE_OCC_MENU_SKILL,
    FILE_OCC_MENU_TALISMAN,
    FILE_ADVANCE_TRANSFORM,
    FILE_NUM
};

static const char* s_file_names[FILE_NUM] = {
    "data/system/char_model_spec.cms",
    "data/system/custom_skill.cus",
    "data/system/combination_skill.cns",
    "data/system/combination_skill.cnc",
    "data/system/throw_action_branch.tab",
    "data/system/chara_custom/MenuSkillCustomList.ocs",
    "data/system/chara_custom/MenuTalismanCustomList.oct",
    "data/system/chara_custom/occ/OCCMenuSkillCustomList.ocs",
    "data/system/chara_custom/occ/OCCMenuTalismanCustomList.oct",
    "data/system/char_advance_transform.cat",
};

CmnCharaResource::CmnCharaResource() : m_files(FILE_NUM) {
    for (int i = 0; i < FILE_NUM; ++i) Battle::AppendCharacterFile(&m_files, s_file_names[i], 1, 0x80);
}

// Hands the loaded files to the modules that use them.
void CmnCharaResource::Setup() {
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_MODEL_SPEC)) SetCharaModelSpec(data);
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_CUSTOM_SKILL)) SetCustomSkill(data);
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_COMBINATION_SKILL)) SetCombinationSkill(data);
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_COMBINATION_SKILL_COMBO)) {
        SetCombinationSkillCombo(data);
    }
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_THROW_ACTION_BRANCH)) {
        SetThrowActionBranch(data);
    }

    const void* skills = Battle::GetLoadedCharacterFile(&m_files, FILE_MENU_SKILL);
    const void* talismans = Battle::GetLoadedCharacterFile(&m_files, FILE_MENU_TALISMAN);
    const void* occ_skills = Battle::GetLoadedCharacterFile(&m_files, FILE_OCC_MENU_SKILL);
    const void* occ_talismans = Battle::GetLoadedCharacterFile(&m_files, FILE_OCC_MENU_TALISMAN);
    if (skills != nullptr && talismans != nullptr && occ_skills != nullptr && occ_talismans != nullptr) {
        m_custom_lists.SetFiles(skills, talismans, occ_skills, occ_talismans);
    }

    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_ADVANCE_TRANSFORM)) {
        SetCharaAdvanceTransform(data);
    }
}

int CmnCharaResource::IsLoaded() { return Battle::AreCharacterFilesReady(&m_files); }

void CmnCharaResource::Load() { Battle::RequestCharacterFiles(&m_files); }

void CmnCharaResource::Release() {
    Battle::ReleaseCharacterFiles(&m_files);
    m_custom_lists.Release();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
