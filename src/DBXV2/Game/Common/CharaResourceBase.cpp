#include <cstring>
#include <string>
#include "Eva/Skeleton.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/ModelPartSet.h"
#include "Game/Common/ModelResourceBase.h"
#include "Game/Sound/System.h"
#include "Game/SystemResourceManager.h"
#include "XG/Heap.h"

// The files a character is built from: the .bcs with its part sets, the models
// of the part sets, the skeletons, motions and sound banks. GUESS: all names;
// the class is CharaResourceBase in the RTTI.

// A row of char_model_spec.cms.
struct CharaModelSpec {
    int m_chara00;
    char m_code04[4];
    unsigned char m_unk08[0x12];
    unsigned char m_body1a;  // body shape, 0: none
};

// A row of the table of the sounds of the costumes.
struct CharaSoundRow {
    int m_unk00[2];
    unsigned int m_sound08;  // offset of the name of the sound bank
    unsigned int m_unk0c;
    unsigned int m_amk10;    // offset of the name of the .amk
};

int sub_1402900c0(int chara);  // nonzero for created characters
const CharaModelSpec* sub_1402c5560(const void* table, int chara);
const char* sub_1402c55b0(const void* table, int chara, int kind, char* out);  // path of a file of a character
void sub_1402c5460(const void* file);  // makes the offsets of an .amk pointers
const CharaSoundRow* sub_14085ca20(const void* table, int chara, int costume);

namespace XG {
namespace Game {
namespace Common {

namespace {

enum {
    FILE_BCS = 0,
    FILE_SKELETON = 1,
    FILE_MOTION = 2,
    FILE_AMK = 0x65,
    FILE_LIP = 0x66,
    FILE_NUM = 0x67,

    MOTION_NUM = 0x63,
    PART_NUM = 10,
    EXTRA_PART_SET = 0x122,

    QUALITY_SHARED = 1 << 10,  // several Chara use the resource
};

// What an avatar wears, the start of its Lobby::LobbyCharaEntry.
struct AvatarLook {
    int m_unk00;
    int m_body04;
    int m_unk08;
    short m_parts0c[PART_NUM];  // part set of each body part
    short m_accessories20;      // part set of the accessories, -1: none
    short m_unk22[8];
    short m_colors32[0x20];
};

inline const AvatarLook* FindLook(int entry) {
    AvatarDataManager* manager = AvatarDataManager::GetInstancePtr();
    return manager != nullptr ? reinterpret_cast<const AvatarLook*>(manager->FindEntry(entry)) : nullptr;
}

template <class T>
inline void Delete(T*& object) {
    if (object != nullptr) {
        delete object;
        object = nullptr;
    }
}

// Chara.h and the model resources describe the entries of the .bcs each for
// themselves.
inline const ModelPartSetData* SetData(const CharaDataPartSet* data) { return reinterpret_cast<const ModelPartSetData*>(data); }
inline const ModelPartData* PartData(const CharaDataPart* data) { return reinterpret_cast<const ModelPartData*>(data); }
inline const AttachModelData* AttachData(const CharaDataPartVariant* data) {
    return reinterpret_cast<const AttachModelData*>(data);
}

inline const char* GetText(const void* table, unsigned int offset) {
    return offset ? static_cast<const char*>(table) + offset : nullptr;
}

}  // namespace

struct CharaUnk30::PartLoad {
    PartLoad() : m_data00(nullptr), m_quality08(0), m_request0c(0) {}
    const CharaDataPart* m_data00;
    int m_quality08;
    int m_request0c;
};

struct CharaUnk30::AttachLoad {
    const CharaDataPartVariant* m_data00;
    int m_part08;
    int m_quality0c;
    int m_request10;
    DynToon::DynToonRUController* m_toon18;
    const ToonFlags* m_flags20;
};

CharaUnk30::CharaUnk30()
    : m_data(nullptr),
      m_files(FILE_NUM),
      m_extra_parts(nullptr),
      m_unkc8(-1),
      m_quality(0),
      m_request(0),
      m_wanted_lod(-1),
      m_index(0),
      m_costume(-1),
      m_sound_bank(-1),
      m_voice_bank(-1),
      m_state16c(STATE_EMPTY),
      m_instance_count(0) {
    memset(m_skeletons, 0, sizeof(m_skeletons));
    memset(m_unka8, 0, sizeof(m_unka8));
    m_default_skeleton = nullptr;
    m_default_unka0 = nullptr;
    for (int i = 0; i < 0x20; ++i) m_colors120[i] = -1;
}

CharaUnk30::~CharaUnk30() {
    m_instance_count = 0;
    CharaUnk30::Unload();
}

void CharaUnk30::Setup(const CharaResourceParam* param) {
    if (m_state16c != STATE_EMPTY) return;
    if (m_data != nullptr) {
        if ((m_param.m_unk08 & QUALITY_SHARED) && m_instance_count != 0) return;
        Unload();
    }

    const int lod = GetLodOfQuality(param->m_unk08);
    char path[0x80];
    memset(path, 0, sizeof(path));
    const void* table = g_mob_files->GetFile(0);
    if (table == nullptr || sub_1402c55b0(table, param->m_chara00, 0, path) == nullptr) return;
    Battle::SetCharacterFile(&m_files, FILE_BCS, path, 1, param->m_unk0c);
    {
        // The skeleton lies beside the .bcs: <name>_000<level>.esk
        std::string skeleton(path);
        const std::string::size_type dot = skeleton.rfind(".");
        if (dot != std::string::npos) skeleton.erase(dot);
        skeleton += "_000";
        skeleton += GetLodSuffix(lod);
        skeleton += ".esk";
        Battle::SetCharacterFile(&m_files, FILE_SKELETON, skeleton.c_str(), 1, param->m_unk0c);
    }
    Battle::RequestCharacterFiles(&m_files);

    m_param = *param;
    if (sub_1402900c0(param->m_chara00) == 0) m_param.m_list10.push_back(param->m_costume04);
    m_index = lod;
    m_wanted_lod = lod;
    m_quality = param->m_unk08;
    m_request = param->m_unk0c;
    m_state16c = STATE_LOAD;
}

// Changes to the level of detail of a quality.
void CharaUnk30::vf01(int quality, int request) {
    if (m_state16c != STATE_LOADED) return;
    m_quality = quality;
    m_request = request;
    m_wanted_lod = GetLodOfQuality(quality);
    if (m_index == m_wanted_lod) {
        m_state16c = STATE_LOADED;
        return;
    }

    char path[0x80];
    memset(path, 0, sizeof(path));
    const void* table = g_mob_files->GetFile(0);
    if (table == nullptr || sub_1402c55b0(table, m_param.m_chara00, 0, path) == nullptr) return;
    {
        // The skeleton lies beside the .bcs: <name>_000<level>.esk
        std::string skeleton(path);
        const std::string::size_type dot = skeleton.rfind(".");
        if (dot != std::string::npos) skeleton.erase(dot);
        skeleton += "_000";
        skeleton += GetLodSuffix(m_wanted_lod);
        skeleton += ".esk";
        Battle::SetCharacterFile(&m_files, FILE_SKELETON, skeleton.c_str(), 1, request);
    }
    Battle::RequestCharacterFiles(&m_files);
    m_state16c = STATE_CHANGE_LOD;
}

void CharaUnk30::SetFile(int slot, const char* path, int request) {
    if (path != nullptr && slot < MOTION_NUM) {
        Battle::SetCharacterFile(&m_files, slot + FILE_MOTION, path, 1, request);
        Battle::RequestCharacterFiles(&m_files);
        if (m_state16c != STATE_LOAD) m_state16c = STATE_WAIT;
    }
}

void CharaUnk30::vf04(int slot) {
    if (slot < MOTION_NUM) Battle::ResetCharacterFile(&m_files, slot + FILE_MOTION);
}

void CharaUnk30::Unload() {
    if ((m_param.m_unk08 & QUALITY_SHARED) && m_instance_count > 0) {
        m_state16c = STATE_UNLOAD_LATER;
        return;
    }

    for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
        if (item.second != nullptr) delete item.second;
    }
    m_part_sets.clear();
    Delete(m_extra_parts);
    ReleaseSoundBanks();
    for (int i = 0; i < 4; ++i) {
        Delete(m_skeletons[i]);
        Delete(m_unka8[i]);
    }
    Delete(m_default_skeleton);
    Delete(m_default_unka0);
    Battle::ReleaseCharacterFiles(&m_files);
    m_data = nullptr;
    m_param.m_chara00 = -1;
    m_param.m_costume04 = 0;
    m_param.m_unk08 = 0;
    m_param.m_unk0c = 0x80;
    m_param.m_list10.clear();
    m_param.m_unk28 = 0;
    m_param.m_unk2c = 0;
    m_param.m_unk30 = 0;
    m_param.m_unk34 = -1;
    m_param.m_unk38 = 0;
    m_param.m_unk3c = -1;
    m_index = 0;
    m_quality = 0;
    m_request = 0;
    m_wanted_lod = -1;
    m_state16c = STATE_EMPTY;
}

void CharaUnk30::Release() {
    --m_instance_count;
    if (m_state16c == STATE_UNLOAD_LATER) Unload();
}

void CharaUnk30::ReleaseSoundBanks() {
    Sound::System* sound = Sound::System::GetInstancePtr();
    if (m_sound_bank >= 0 && sound->IsBankLoaded(m_sound_bank)) {
        MonitorLock lock(m_monitor);
        sound->ReleaseBank(m_sound_bank);
        m_sound_bank = -1;
    }
    if (m_voice_bank >= 0 && sound->IsBankLoaded(m_voice_bank)) {
        MonitorLock lock(m_monitor);
        sound->ReleaseBank(m_voice_bank);
        m_voice_bank = -1;
    }
}

// Every frame: goes on with the loading.
void CharaUnk30::Poll() {
    switch (m_state16c) {
        case STATE_LOAD:
            if (const Battle::CharacterFileHandle* file = Battle::GetCharacterFileHandle(&m_files, FILE_BCS)) {
                if (!file->IsLoaded()) return;
                m_data = static_cast<const CharaDataFile*>(Battle::GetLoadedCharacterFile(&m_files, FILE_BCS));
                if (sub_1402900c0(m_param.m_chara00)) {
                    CreateAvatarParts();
                } else {
                    CreateParts();
                }
                if (m_param.m_unk2c && m_extra_parts == nullptr) {
                    ModelPartSet* set = XG_NEW ModelPartSet;
                    if (m_data != nullptr) {
                        if (const CharaDataPartSet* data = m_data->GetPartSet(EXTRA_PART_SET)) {
                            set->Load(SetData(data), m_quality, m_request);
                        }
                    }
                    m_extra_parts = set;
                }
            }
            m_state16c = STATE_WAIT;
            break;
        case STATE_CHANGE_LOD:
            if (sub_1402900c0(m_param.m_chara00)) {
                ChangeAvatarPartQuality();
            } else {
                ChangePartQuality();
            }
            if (m_param.m_unk2c && m_extra_parts != nullptr) {
                if (const CharaDataPartSet* data = m_data->GetPartSet(EXTRA_PART_SET)) {
                    m_extra_parts->ChangeQuality(SetData(data), m_quality, m_request);
                }
            }
            m_state16c = STATE_CHANGE_WAIT;
            break;
        case STATE_WAIT:
            for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
                if (item.second != nullptr) item.second->Update();
            }
            if (m_param.m_unk2c) m_extra_parts->Update();
            if (!IsLoaded()) return;
            m_state16c = STATE_SKELETON;
        case STATE_SKELETON:
            if (!CreateSkeletons()) return;
            m_state16c = STATE_LOADED;
            break;
        case STATE_CHANGE_WAIT:
            for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
                if (item.second != nullptr) item.second->Update();
            }
            if (m_param.m_unk2c) m_extra_parts->Update();
            if (!IsLoaded()) return;
            m_state16c = STATE_CHANGE_SKELETON;
        case STATE_CHANGE_SKELETON:
            if (!CreateSkeletons()) return;
            m_state16c = STATE_CHANGE_FINISH;
            break;
        case STATE_CHANGE_FINISH:
            for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
                if (item.second != nullptr) item.second->ReleaseLod(m_index);
            }
            if (m_skeletons[m_index] != nullptr) {
                delete m_skeletons[m_index];
                m_skeletons[m_index] = nullptr;
            }
            Delete(m_default_skeleton);
            if (m_extra_parts != nullptr) m_extra_parts->ReleaseLod(m_index);
            if (m_unka8[m_index] != nullptr) {
                delete m_unka8[m_index];
                m_unka8[m_index] = nullptr;
            }
            Delete(m_default_unka0);
            m_index = m_wanted_lod;
            m_state16c = STATE_LOADED;
            break;
    }
}

inline void CharaUnk30::ChangeAvatarPartQuality() {
    if (!sub_1402900c0(m_param.m_chara00) || m_part_sets.empty()) return;
    if (FindLook(m_unkc8) == nullptr) return;
    for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
        if (item.second != nullptr) {
            PartLoad parts[PART_NUM];
            for (int i = 0; i < PART_NUM; ++i) GetAvatarPart(&parts[i], i, m_quality, m_request);
            for (int i = 0; i < PART_NUM; ++i) {
                if (parts[i].m_data00 != nullptr) {
                    item.second->ChangePartQuality(i, PartData(parts[i].m_data00), parts[i].m_quality08, parts[i].m_request0c);
                }
            }
        }
    }
}

inline void CharaUnk30::ChangePartQuality() {
    if (sub_1402900c0(m_param.m_chara00)) return;
    for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
        if (item.second != nullptr) {
            if (const CharaDataPartSet* data = m_data->GetPartSet(item.first)) {
                item.second->ChangeQuality(SetData(data), m_quality, m_request);
            }
        }
    }
}

int CharaUnk30::IsLoaded() {
    if (!Battle::AreCharacterFilesReady(&m_files)) {
        for (unsigned int i = 0; i < Battle::GetCharacterFileCount(&m_files); ++i) {
            Battle::CharacterFileHandle* file = Battle::GetCharacterFileHandle(&m_files, i);
            if (file != nullptr && file->vf02()) Battle::ResetCharacterFile(&m_files, i);
        }
        return 0;
    }
    for (std::pair<const int, ModelPartSet*> item : m_part_sets) {
        if (item.second != nullptr && !item.second->IsReady()) return 0;
    }
    if (m_param.m_unk2c && m_extra_parts != nullptr && !m_extra_parts->IsReady()) return 0;
    Sound::System* sound = Sound::System::GetInstancePtr();
    if (!sound->ArePendingBanksEmpty()) return 0;
    if (m_sound_bank >= 0 && !sound->IsBankLoaded(m_sound_bank)) m_sound_bank = -1;
    if (m_voice_bank >= 0 && !sound->IsBankLoaded(m_voice_bank)) m_voice_bank = -1;
    return 1;
}

int CharaUnk30::CreateSkeletons() {
    Eva::Skeleton** skeleton;
    Eva::Skeleton** extra;
    if (m_wanted_lod >= 0) {
        skeleton = &m_skeletons[m_wanted_lod];
        extra = &m_unka8[m_wanted_lod];
    } else {
        skeleton = &m_default_skeleton;
        extra = &m_default_unka0;
    }
    if (*skeleton == nullptr) {
        if (const void* file = Battle::GetLoadedCharacterFile(&m_files, FILE_SKELETON)) {
            Eva::Skeleton* created = Eva::CreateSkeleton(static_cast<const Eva::ESK_HEADER*>(file), 0);
            *skeleton = created;
            std::unordered_map<int, ModelPartSet*>::iterator it = m_part_sets.find(m_param.m_costume04);
            if (it != m_part_sets.end() && it->second != nullptr) it->second->RegisterModels(created);
        }
    }
    if (*extra == nullptr && m_param.m_unk2c) {
        if (const void* file = Battle::GetLoadedCharacterFile(&m_files, FILE_SKELETON)) {
            *extra = Eva::CreateSkeleton(static_cast<const Eva::ESK_HEADER*>(file), 0);
            if (m_extra_parts != nullptr) m_extra_parts->RegisterModels(*extra);
        }
    }
    Battle::ResetCharacterFile(&m_files, FILE_SKELETON);
    return 1;
}

// Loads what an avatar wears: each body part can come from another part set.
int CharaUnk30::CreateAvatarParts() {
    if (!sub_1402900c0(m_param.m_chara00)) return 0;
    if (!m_part_sets.empty()) return 0;
    AvatarDataManager* manager = AvatarDataManager::GetInstancePtr();
    if (manager == nullptr) return 0;
    const AvatarLook* look = reinterpret_cast<const AvatarLook*>(manager->FindEntry(m_unkc8));
    if (look == nullptr) return 0;

    ModelPartSet* set = XG_NEW ModelPartSet;
    PartLoad parts[PART_NUM];
    for (int i = 0; i < PART_NUM; ++i) GetAvatarPart(&parts[i], i, m_param.m_unk08, m_param.m_unk0c);
    for (int i = 0; i < PART_NUM; ++i) {
        if (parts[i].m_data00 != nullptr) {
            set->LoadPart(i, PartData(parts[i].m_data00), parts[i].m_quality08, parts[i].m_request0c);
        }
    }
    {
        std::vector<AttachLoad> attachments;
        FindAttachments(&attachments, set, m_param.m_unk08, m_param.m_unk0c);
        for (const AttachLoad& load : attachments) {
            if (load.m_data00 != nullptr) {
                set->AddAttachment(AttachData(load.m_data00), load.m_part08, load.m_quality0c, load.m_toon18, load.m_flags20, load.m_request10);
            }
        }
    }
    if (look->m_accessories20 >= 0) {
        if (const CharaDataPartSet* data = m_data->GetPartSet(look->m_accessories20)) {
            for (int i = 0; i < data->variant_count; ++i) {
                if (const CharaDataPartVariant* variant = data->GetVariant(i)) {
                    set->AddAttachment(AttachData(variant), -1, m_param.m_unk08, nullptr, nullptr, m_param.m_unk0c);
                }
            }
        }
    }
    m_part_sets.insert(std::pair<const int, ModelPartSet*>(m_param.m_costume04, set));

    for (int costume : m_param.m_list10) {
        if (m_part_sets.find(costume) == m_part_sets.end()) {
            if (const CharaDataPartSet* data = m_data->GetPartSet(costume)) {
                if (ModelPartSet* other = XG_NEW ModelPartSet) {
                    other->Load(SetData(data), m_param.m_unk08, m_param.m_unk0c);
                    m_part_sets.insert(std::pair<const int, ModelPartSet*>(costume, other));
                }
            }
        }
    }
    for (int i = 0; i < 0x20; ++i) m_colors120[i] = look->m_colors32[i];
    m_costume = look->m_body04;
    return 1;
}

// Loads the part sets of a character that is no avatar.
int CharaUnk30::CreateParts() {
    if (sub_1402900c0(m_param.m_chara00)) return 0;
    if (!m_part_sets.empty()) return 0;

    for (int costume : m_param.m_list10) {
        if (m_part_sets.find(costume) == m_part_sets.end()) {
            if (const CharaDataPartSet* data = m_data->GetPartSet(costume)) {
                if (ModelPartSet* set = XG_NEW ModelPartSet) {
                    set->Load(SetData(data), m_param.m_unk08, m_param.m_unk0c);
                    m_part_sets.insert(std::pair<const int, ModelPartSet*>(costume, set));
                }
            }
        }
    }
    if (const AvatarLook* look = FindLook(m_unkc8)) {
        for (int i = 0; i < 0x20; ++i) m_colors120[i] = look->m_colors32[i];
    }
    if (const void* table = g_mob_files->GetFile(0)) {
        const CharaModelSpec* spec = sub_1402c5560(table, m_param.m_chara00);
        if (spec != nullptr && spec->m_body1a != 0) m_costume = spec->m_body1a;
    }
    return 1;
}

// The accessories an avatar keeps whatever its parts are.
void CharaUnk30::FindAttachments(std::vector<AttachLoad>* out, ModelPartSet* set, int quality, int request) {
    if (set == nullptr) return;
    const AvatarLook* look = FindLook(m_unkc8);
    if (look == nullptr || look->m_accessories20 < 0) return;
    const CharaDataPartSet* data = m_data->GetPartSet(look->m_accessories20);
    if (data == nullptr) return;
    for (int i = 0; i < data->part_count; ++i) {
        const CharaDataPart* part = data->GetPart(i);
        if (part == nullptr) continue;
        for (int j = 0; j < part->variant_count; ++j) {
            const CharaDataPartVariant* variant = part->GetVariant(j);
            if (variant == nullptr || !(variant->flags & CharaDataPartVariant::FLAG_ALWAYS)) continue;
            ModelPartResource* model = set->GetPart(i);
            if (model == nullptr) continue;
            AttachLoad load;
            load.m_data00 = variant;
            load.m_part08 = i;
            load.m_quality0c = quality;
            load.m_toon18 = model->GetController();
            load.m_flags20 = nullptr;
            load.m_request10 = request;
            out->push_back(load);
        }
    }
}

// Which part an avatar wears on a part of the body.
void CharaUnk30::GetAvatarPart(PartLoad* out, unsigned int part, int quality, int request) {
    AvatarDataManager* manager = AvatarDataManager::GetInstancePtr();
    if (manager == nullptr) return;
    const AvatarLook* look = reinterpret_cast<const AvatarLook*>(manager->FindEntry(m_unkc8));
    if (look == nullptr) return;
    short costume = look->m_parts0c[part];
    int flags = quality;
    if ((flags & 8) && part >= 1 && part <= 4) flags |= 0x40;
    if (m_param.m_unk28) costume = static_cast<short>(m_param.m_costume04);
    const CharaDataPartSet* data = m_data->GetPartSet(costume);
    if (data == nullptr) return;
    out->m_data00 = data->GetPart(part);
    if (look->m_accessories20 >= 0) {
        if (const CharaDataPartSet* accessories = m_data->GetPartSet(look->m_accessories20)) {
            const CharaDataPart* own = accessories->GetPart(part);
            if (own != nullptr && (own->flags & 4)) out->m_data00 = own;
        }
    }
    out->m_request0c = request;
    out->m_quality08 = flags;
}

int CharaUnk30::Func7910(int index, CharaSub370** models) {
    std::unordered_map<int, ModelPartSet*>::iterator it = m_part_sets.find(index);
    if (it != m_part_sets.end() && it->second != nullptr) {
        it->second->Show(reinterpret_cast<ModelPartResource**>(models));
        return 1;
    }
    return 0;
}

int CharaUnk30::Func79E0(int index, CharaSub370** models, int a, int b) {
    std::unordered_map<int, ModelPartSet*>::iterator it = m_part_sets.find(index);
    if (it != m_part_sets.end() && it->second != nullptr) {
        it->second->ShowReplaced(reinterpret_cast<ModelPartResource**>(models), a, b);
        return 1;
    }
    return 0;
}

ModelPartSet* CharaUnk30::Func8150(int index) {
    std::unordered_map<int, ModelPartSet*>::iterator it = m_part_sets.find(index);
    return it != m_part_sets.end() ? it->second : nullptr;
}

void* CharaUnk30::Func8090(int motion) {
    if (static_cast<unsigned int>(motion) <= MOTION_NUM - 1) {
        return const_cast<void*>(Battle::GetLoadedCharacterFile(&m_files, motion + FILE_MOTION));
    }
    return nullptr;
}

const void* CharaUnk30::FindModelSpec() {
    const void* table = g_mob_files->GetFile(0);
    return table != nullptr ? sub_1402c5560(table, m_param.m_chara00) : nullptr;
}

const void* CharaUnk30::GetAmkFile() {
    const void* file = Battle::GetLoadedCharacterFile(&m_files, FILE_AMK);
    if (file != nullptr && *static_cast<const char*>(file) != '!') {
        sub_1402c5460(Battle::GetLoadedCharacterFile(&m_files, FILE_AMK));
    }
    return file;
}

void* CharaUnk30::Func8140() {
    return const_cast<void*>(Battle::GetLoadedCharacterFile(&m_files, FILE_LIP));
}

int CharaUnk30::GetSoundBank(int plain) {
    if (m_sound_bank >= 0) return m_sound_bank;
    if (m_unkc8 < 0) return -1;
    if (plain == 0 && m_param.m_unk38 != 0) {
        switch (m_param.m_unk3c) {
            case 0:
                return m_unkc8 * 2 + 0x22d;
            case 1:
                return m_unkc8 * 2 + 0x249;
            case 2:
                return m_unkc8 * 2 + 0x265;
        }
        return m_unkc8 * 2 + 0x22d;
    }
    return m_unkc8 * 2 + 3;
}

int CharaUnk30::GetVoiceBank(int plain) {
    if (m_voice_bank >= 0) return m_voice_bank;
    if (m_unkc8 < 0) return -1;
    if (plain == 0 && m_param.m_unk38 != 0) {
        switch (m_param.m_unk3c) {
            case 0:
                return m_unkc8 * 2 + 0x22e;
            case 1:
                return m_unkc8 * 2 + 0x24a;
            case 2:
                return m_unkc8 * 2 + 0x266;
        }
        return m_unkc8 * 2 + 0x22e;
    }
    return m_unkc8 * 2 + 4;
}

void CharaUnk30::LoadLipAnimation(int chara) {
    const std::string code = GetCharacterCode(chara);
    std::string path = "data/chara/";
    path += code;
    path += "/";
    path += code;
    path += ".fce.lip.ean";
    if (FileExists(path.c_str())) {
        Battle::SetCharacterFile(&m_files, FILE_LIP, path.c_str(), 1, 0x80);
        Battle::RequestCharacterFiles(&m_files);
        if (m_state16c != STATE_LOAD) m_state16c = STATE_WAIT;
    }
}

void CharaUnk30::LoadAmkFile() {
    std::string name = "";
    if (const void* table = SystemResourceManager::GetInstancePtr()->GetFile5()) {
        if (const CharaSoundRow* row = sub_14085ca20(table, m_param.m_chara00, m_param.m_costume04)) {
            if (const char* text = GetText(table, row->m_amk10)) name = text;
        }
    }
    if (name.empty()) return;
    std::string path = "data/chara/";
    path += name;
    path += ".amk";
    Battle::SetCharacterFile(&m_files, FILE_AMK, path.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(&m_files);
    if (m_state16c != STATE_LOAD) m_state16c = STATE_WAIT;
}

void CharaUnk30::LoadSoundBank(int bank) {
    Sound::System* sound = Sound::System::GetInstancePtr();
    if (bank < 0) bank = GetSoundBank(0);
    if (bank < 0 || sound->IsBankLoaded(bank)) return;

    std::string name = "";
    if (const void* table = SystemResourceManager::GetInstancePtr()->GetFile5()) {
        if (const CharaSoundRow* row = sub_14085ca20(table, m_param.m_chara00, m_param.m_costume04)) {
            if (const char* text = GetText(table, row->m_sound08)) name = text;
        }
    }
    if (name.empty()) return;
    std::string path = "SE/Battle/Chara/";
    path += name;
    sound->RequestBank(bank, path.c_str(), 0);
    m_sound_bank = bank;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
