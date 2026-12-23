#include "Game/Common/CharaNames.h"
#include <cstring>
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/CharaParamFiles.h"

namespace XG {
namespace Game {

namespace {

const char* s_part_names[] = {
    "Face_base", "Face_forehead", "Face_eye", "Face_nose", "Face_ear", "Hair", "Bust", "Pants", "Rist", "Boots",
};
const char* s_node_names[] = {
    "b_C_Base",    "b_C_Chest",    "b_C_Head",     "b_C_Neck1",  "b_C_Pelvis",  "b_C_Spine1",  "b_C_Spine2",
    "b_R_Hand",    "b_L_Hand",     "b_R_Elbow",    "b_L_Elbow",  "b_R_Shoulder", "b_L_Shoulder", "b_R_Foot",
    "b_L_Foot",    "b_R_Knee",     "b_L_Knee",     "g_C_Head",   "g_C_Pelvis",  "g_L_Foot",    "g_L_Hand",
    "g_R_Foot",    "g_R_Hand",     "g_x_CAM",      "g_x_LND",    "h_L_Thumb3",  "h_L_Index3",  "h_L_Middle3",
    "h_L_Ring3",   "h_L_Pinky3",   "h_R_Thumb3",   "h_R_Index3", "h_R_Middle3", "h_R_Ring3",   "h_R_Pinky3",
};

}  // namespace

// File 0 of the character files, char_model_spec.cms.
inline const Common::CharaModelSpecFile* GetModelSpecs() {
    return reinterpret_cast<const Common::CharaModelSpecFile*>(g_mob_files->GetFile(0));
}

int FindCharaNodeSlot(const char* name) {
    if (name == nullptr) return -1;
    int slot = -1;
    for (int i = 0; i < sizeof(s_node_names) / sizeof(s_node_names[0]); ++i) {
        if (_stricmp(name, s_node_names[i]) == 0) {
            slot = i;
            break;
        }
    }
    return slot;
}

const char* GetCharaNodeSlotName(int slot) {
    if (slot < 0 || slot >= sizeof(s_node_names) / sizeof(s_node_names[0])) return nullptr;
    return s_node_names[slot];
}

const char* GetCharaPartName(int part) {
    if (part < 0 || part >= sizeof(s_part_names) / sizeof(s_part_names[0])) return nullptr;
    return s_part_names[part];
}

const char* GetCharacterCode(int chara) {
    const Common::CharaModelSpecFile* list = GetModelSpecs();
    if (list == nullptr) return nullptr;
    const Common::CharaModelSpec* row = Common::FindCharaModelSpec(list, chara);
    if (row == nullptr) return nullptr;
    return row->m_code;
}

int CharIndexToId(int index) {
    const Common::CharaModelSpecFile* list = GetModelSpecs();
    if (list == nullptr) return -1;
    const Common::CharaModelSpec* rows = list->GetSpecs();
    if (rows == nullptr) return -1;
    const Common::CharaModelSpec* row = index >= 0 && index < list->m_num ? &rows[index] : nullptr;
    if (row == nullptr) return -1;
    return row->m_chara;
}

int CharCodeToId(const char* code) {
    if (code == nullptr) return -1;
    int id = -1;
    const Common::CharaModelSpecFile* list = GetModelSpecs();
    if (list != nullptr) {
        const Common::CharaModelSpec* rows = list->GetSpecs();
        if (rows != nullptr) {
            for (int i = 0; i < list->m_num; ++i) {
                const Common::CharaModelSpec& row = rows[i];
                if (_stricmp(code, row.m_code) == 0) {
                    id = row.m_chara;
                    break;
                }
            }
        }
    }
    return id;
}

int IsAvatar(int chara) { return chara >= 100 && chara <= 109; }

int IsFemaleAvatar(int chara) {
    if (chara == 101 || chara == 103 || chara == 107) return 1;
    return 0;
}

int IsMaleAvatar(int chara) {
    if (chara == 100 || chara == 102 || chara == 104 || chara == 105 || chara == 106) return 1;
    return 0;
}

}  // namespace Game
}  // namespace XG
