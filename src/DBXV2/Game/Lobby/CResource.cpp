#include "Game/Lobby/CResource.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CConfig.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace std {
extern template void vector<int>::_Tidy();  // 0x1400577f0
}

// Observed inline cleanup: the active flag is not cleared, only the jobs.
inline XG::Job::Helper::~Helper() {
    Clear();
}

namespace XG {
namespace Game {

// GUESS: name. Formats a path in a buffer of its own.
template <int N>
struct PathBuffer {
    PathBuffer(const char* format, ...);
    operator const char*() const { return m_text; }

    char m_text[N];
};
template <> PathBuffer<0x80>::PathBuffer(const char* format, ...);  // 0x1403c6470
template <> PathBuffer<0x100>::PathBuffer(const char* format, ...);  // 0x140410570

int IsAvatar(int chara);
const char* sub_1402b9940();  // language suffix
namespace Common { float GetFrameDelta(); }
extern Battle::MobCharacterFiles* g_141568238;
extern Common::AvatarDataManager* g_141568240;

void sub_140195c70(const void* data);

// GUESS: name. The stage files that the lobbies share.
struct StageFiles {
    Lobby::CMapFile* Find(int stage);            // 0x1403c48d0
    void Add(int stage, Lobby::CMapFile* file);  // 0x1403c4910
    Lobby::CMapFile* Remove(int stage);          // 0x1403c4a50 GUESS: name
};
extern StageFiles* g_141582828;

extern const char* g_1414b8750[19];  // paths of the system files
extern const char* g_1414b87f0[16];  // stage names of the maps
extern const char* g_1414b8870[16];  // stage names of the event maps
extern const char* g_1414b88f0[2];   // names of the extra maps
extern const char* g_1414b8900[16];  // names of the .spm files
extern const char* g_1414b8980[16];  // folders of the .spm files
extern const char* g_1414b8a00[16];  // stage names

namespace Lobby {

extern const int dat_14108ccf0[16];           // the area of each stage
extern const unsigned int dat_14108cd30[13];  // the stages of each area, a bit each
extern const int dat_14108cd70[16];           // the numbers of the stages
extern const unsigned int dat_14108cdb0[13];  // the extra maps of each area, a bit each

// The class adds nothing that is known.
class LobbyCharaResourceBase : public Common::CharaResourceBase {};

int sub_1404a58e0(int id);  // 0x1404a58e0

// GUESS: name. What a character of the lobby wants to be loaded.
struct LobbyCharaRequest {
    unsigned char m_pad00[0xc];
    short m_unk0c;  // +0x0c
    unsigned char m_pad0e[0x82];
    int m_unk90;    // +0x90
};

CResource::CResource() : m_monitor320(0) {
    m_system250 = nullptr;
    m_animations258 = nullptr;
    m_text260 = nullptr;
    m_stage268 = nullptr;
    m_actions270 = nullptr;
    m_load_time2d0 = 0;
    m_charas_active2d4 = 0;
    std::memset(m_maps20, 0, sizeof(m_maps20));
    std::memset(m_event_maps130, 0, sizeof(m_event_maps130));
    std::memset(m_extra_maps230, 0, sizeof(m_extra_maps230));
    m_charas2e0.clear();
    m_message348 = nullptr;
    m_extra_files450 = 0;
    m_drop_time2d8 = 0;
    Finalize();
}

CResource::~CResource() {
    Helper::Clear();
    Finalize();
}

void CResource::StopCharas() {
    m_charas_active2d4 = 0;
}

void CResource::StartCharas() {
    m_charas_active2d4 = 1;
}

int CResource::CountLoadingCharas() const {
    int count4 = 0;
    int count2 = 0;
    for (auto it = m_charas2e0.begin(); it != m_charas2e0.end(); ++it) {
        if (it->second.m_state04 == 4) {
            ++count4;
        } else if (it->second.m_state04 == 2) {
            ++count2;
        }
    }
    return count4 + count2;
}

CharaResourceEntry* CResource::GetCharaEntry(int id) {
    MonitorLock lock(m_monitor320);
    auto it = m_charas2e0.find(id);
    if (it == m_charas2e0.end()) {
        it = m_charas2e0.insert(std::pair<const int, CharaResourceEntry>(id, CharaResourceEntry())).first;
    }
    return &it->second;
}

const void* CResource::GetLobbyText() const {
    if (m_text260 != nullptr && Battle::AreCharacterFilesReady(m_text260)) {
        return Battle::GetLoadedCharacterFile(m_text260, m_lobby_text_index2c4);
    }
    return nullptr;
}

const void* CResource::GetLogViewText() const {
    if (m_text260 != nullptr && Battle::AreCharacterFilesReady(m_text260)) {
        return Battle::GetLoadedCharacterFile(m_text260, m_log_view_text_index2c8);
    }
    return nullptr;
}

const void* CResource::GetActionFile(const int& index) const {
    if (m_actions270 != nullptr && Battle::AreCharacterFilesReady(m_actions270)) {
        return Battle::GetLoadedCharacterFile(m_actions270, index);
    }
    return nullptr;
}

const void* CResource::GetAnimationFile(const int& index) const {
    if (m_animations258 != nullptr && Battle::AreCharacterFilesReady(m_animations258)) {
        return Battle::GetLoadedCharacterFile(m_animations258, index);
    }
    return nullptr;
}

CMapFile* CResource::GetExtraMap(int index) const {
    if (static_cast<unsigned int>(index + 1) > 3) {
        return nullptr;
    }
    return m_extra_maps230[index].m_file;
}

// The result for an unknown stage is a string built from a null pointer, as in
// the game.
std::string CResource::GetStageName(unsigned int stage) {
    if (stage >= STAGE_COUNT) {
        return static_cast<const char*>(nullptr);
    }
    return g_1414b8a00[stage];
}

CMapFile* CResource::GetEventMap(int stage) const {
    if (static_cast<unsigned int>(stage + 1) > 0x12) {
        return nullptr;
    }
    return m_event_maps130[stage - 1].m_file;
}

const void* CResource::GetSystemFile(unsigned int file) const {
    if (m_system250 != nullptr) {
        return Battle::GetLoadedCharacterFile(m_system250, m_system_index278[file]);
    }
    return nullptr;
}

unsigned int CResource::GetSystemFileSize(unsigned int file) const {
    if (m_system250 != nullptr) {
        Battle::CharacterFileHandle* handle = Battle::GetCharacterFileHandle(m_system250, m_system_index278[file]);
        if (handle != nullptr) {
            return handle->GetSize();
        }
    }
    return 0;
}

CMapFile* CResource::GetMap(int stage) const {
    if (static_cast<unsigned int>(stage + 1) > 0x12) {
        return nullptr;
    }
    return m_maps20[stage].m_file;
}

int CResource::GetStageArea(int stage) const {
    if (stage >= 1 && stage <= STAGE_COUNT) {
        return dat_14108ccf0[stage - 1];
    }
    return 0;
}

const void* CResource::GetTemplateMap() const {
    if (m_template_index2cc >= 0) {
        return Battle::GetLoadedCharacterFile(m_stage268, m_template_index2cc);
    }
    return nullptr;
}

const void* CResource::GetStageFile(int stage) const {
    if (static_cast<unsigned int>(stage + 1) > 0x12) {
        return nullptr;
    }
    const void* data = nullptr;
    if (stage != -1) {
        data = Battle::GetLoadedCharacterFile(m_stage268, stage);
    }
    return data;
}

Common::Message::File* CResource::GetMessageFile() const {
    if (m_message348 != nullptr && m_message348->IsLoaded()) {
        return m_message348;
    }
    return nullptr;
}

int CResource::CountLoadedCharas() const {
    int count3 = 0;
    int count5 = 0;
    for (auto it = m_charas2e0.begin(); it != m_charas2e0.end(); ++it) {
        if (it->second.m_state04 == 3) {
            ++count3;
        } else if (it->second.m_state04 == 5) {
            ++count5;
        }
    }
    return count3 + count5;
}

void CResource::SetupMessage() {
    m_message348 = XG_NEW Common::Message::File();
    m_message348->Load(GetLobbyText(), 0);
    m_tables350.Setup();
}

void CResource::SetupActionFiles() {
    for (unsigned int i = 0; i < static_cast<unsigned int>(Battle::GetCharacterFileCount(m_actions270)); ++i) {
        const void* data = Battle::GetLoadedCharacterFile(m_actions270, i);
        if (data != nullptr) {
            sub_140195c70(data);
        }
    }
}

int CResource::AreMapsLoaded() const {
    for (int i = 0; i < sizeof(m_maps20) / sizeof(m_maps20[0]); ++i) {
        CMapFile* file = m_maps20[i].m_file;
        if (file != nullptr && !file->vf10()) {
            return 0;
        }
    }
    for (int i = 0; i < sizeof(m_extra_maps230) / sizeof(m_extra_maps230[0]); ++i) {
        CMapFile* file = m_extra_maps230[i].m_file;
        if (file != nullptr && !file->vf10()) {
            return 0;
        }
    }
    if (!Battle::AreCharacterFilesReady(m_stage268)) {
        return 0;
    }
    for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
        CMapFile* file = m_event_maps130[i].m_file;
        if (file != nullptr && !file->vf10()) {
            return 0;
        }
    }
    return 1;
}

int CResource::AreActionFilesReady() const {
    if (m_actions270 != nullptr) {
        return Battle::AreCharacterFilesReady(m_actions270);
    }
    return 0;
}

int CResource::AreAnimationFilesReady() const {
    if (m_animations258 != nullptr) {
        return Battle::AreCharacterFilesReady(m_animations258);
    }
    return 0;
}

int CResource::IsSystemReady() {
    if (m_text260 != nullptr && Battle::AreCharacterFilesReady(m_text260) &&
        m_system250 != nullptr && Battle::AreCharacterFilesReady(m_system250) &&
        m_tables350.IsReady()) {
        return 1;
    }
    return 0;
}

void CResource::RequestChara(CharaResourceEntry* entry, int id, const LobbyCharaRequest* request, bool flag) {
    if (entry == nullptr) {
        return;
    }
    if (entry->m_state04 == 0) {
        entry->CreateResource(1);
        entry->m_resource08->m_unkc8 = request->m_unk90;
        entry->sub_140416d50();
        entry->m_unknown20 = flag;
        entry->m_unknown1c = id;
        entry->m_costume22 = request->m_unk0c;
        entry->m_state04 = 1;
    } else if (entry->m_state04 == 1) {
        entry->m_unknown20 = flag;
    }
}

void CResource::RequestSystem() {
    if (m_text260 != nullptr) {
        delete m_text260;
        m_text260 = nullptr;
    }
    m_text260 = XG_NEW Battle::CharacterFileTable(2);
    m_lobby_text_index2c4 = Battle::AppendCharacterFile(
        m_text260, PathBuffer<0x100>("data/msg/lobby_text_%s.msg", sub_1402b9940()), 1, 0x80);
    m_log_view_text_index2c8 = Battle::AppendCharacterFile(
        m_text260, PathBuffer<0x100>("data/msg/LogView_text_%s.msg", sub_1402b9940()), 1, 0x80);
    Battle::RequestCharacterFiles(m_text260);
    if (m_system250 != nullptr) {
        delete m_system250;
        m_system250 = nullptr;
    }
    m_system250 = XG_NEW Battle::CharacterFileTable(SYSTEM_FILE_COUNT);
    for (unsigned int i = 0; i < SYSTEM_FILE_COUNT; ++i) {
        m_system_index278[i] = Battle::AppendCharacterFile(m_system250, g_1414b8750[i], 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_system250);
    m_tables350.Request();
}

void CResource::SetExtraFiles(int extra) {
    m_extra_files450 = extra;
}

// The numbers of the actions and animations are those of the skeletons.
void CResource::RequestActionFiles() {
    if (m_actions270 != nullptr) {
        delete m_actions270;
        m_actions270 = nullptr;
    }
    m_actions270 = XG_NEW Battle::CharacterFileTable(0x47);
    Battle::SetCharacterFile(m_actions270, 0x0, "data/chara/CMN/CMN.UNQ.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1, "data/chara/CMN/CMN.HUM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2, "data/chara/CMN/CMN.HUF.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x3, "data/chara/CMN/CMN.SYM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x4, "data/chara/CMN/CMN.SYF.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x5, "data/chara/CMN/CMN.FRI.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x6, "data/chara/CMN/CMN.NMC.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x7, "data/chara/CMN/CMN.MAM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x8, "data/chara/CMN/CMN.MAF.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x9, "data/chara/CMN/CMN.HUF_CMN.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xa, "data/chara/CMN/CMN.FRI_CMN.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xb, "data/chara/CMN/CMN.MAM_CMN.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xc, "data/chara/CMN/CMN.CL3.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xd, "data/chara/CMN/CMN.JCO.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xe, "data/chara/CMN/CMN.BUL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0xf, "data/chara/CMN/CMN.GTG.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x10, "data/chara/CMN/CMN.GHS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x11, "data/chara/CMN/CMN.GHL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x12, "data/chara/CMN/CMN.YMC.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x13, "data/chara/CMN/CMN.SBM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x14, "data/chara/CMN/CMN.FRZ.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x15, "data/chara/CMN/CMN.COL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x16, "data/chara/CMN/CMN.TRS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x17, "data/chara/CMN/CMN.G16.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x18, "data/chara/CMN/CMN.VDL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x19, "data/chara/CMN/CMN.BRL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1a, "data/chara/CMN/CMN.BLS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1b, "data/chara/CMN/CMN.WIS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1c, "data/chara/CMN/CMN.SLG.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1d, "data/chara/CMN/CMN.DDR.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1e, "data/chara/CMN/CMN.GRD.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x1f, "data/chara/CMN/CMN.RSB.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x20, "data/chara/CMN/CMN.ZBN.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x21, "data/chara/CMN/CMN.HST_W.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x22, "data/chara/CMN/CMN.HST_P.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x23, "data/chara/CMN/CMN.HST_F.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x24, "data/chara/CMN/CMN.HST_V.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x25, "data/chara/CMN/CMN.HST_T.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x26, "data/chara/CMN/CMN.ROK.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x27, "data/chara/CMN/CMN.TKT.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x28, "data/chara/CMN/CMN.DND.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x29, "data/chara/CMN/CMN.SCR.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2a, "data/chara/CMN/CMN.BLM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2b, "data/chara/CMN/CMN.APL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2c, "data/chara/CMN/CMN.GNY.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2d, "data/chara/CMN/CMN.BAT.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2e, "data/chara/CMN/CMN.JES.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x2f, "data/chara/CMN/CMN.RCM.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x30, "data/chara/CMN/CMN.FR4.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x31, "data/chara/CMN/CMN.CO2.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x32, "data/chara/CMN/CMN.HIT.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x33, "data/chara/CMN/CMN.VDS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x34, "data/chara/CMN/CMN.BJK.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x35, "data/chara/CMN/CMN.ZMS.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x36, "data/chara/CMN/CMN.GOK.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x37, "data/chara/CMN/CMN.URN.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x40, "data/chara/CMN/CMN.DBR.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x41, "data/chara/CMN/CMN.TM0.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x42, "data/chara/CMN/CMN.KFL.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x43, "data/chara/CMN/CMN.GBR.lby.bac", 1, 0x80);
    Battle::SetCharacterFile(m_actions270, 0x44, "data/chara/CMN/CMN.THJ.lby.bac", 1, 0x80);
    if (m_extra_files450 == 1) {
        Battle::SetCharacterFile(m_actions270, 0x45, "data/chara/CMN/CMN.XAC.lby.bac", 1, 0x80);
        Battle::SetCharacterFile(m_actions270, 0x46, "data/chara/CMN/CMN.XAN.lby.bac", 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_actions270);
}

void CResource::RequestAnimationFiles() {
    if (m_animations258 != nullptr) {
        delete m_animations258;
        m_animations258 = nullptr;
    }
    m_animations258 = XG_NEW Battle::CharacterFileTable(0x4b);
    Battle::SetCharacterFile(m_animations258, 0x0, "data/chara/CMN/CMN.HUM.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1, "data/chara/CMN/CMN.HUF.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2, "data/chara/CMN/CMN.FRI.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x3, "data/chara/CMN/CMN.NMC.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x4, "data/chara/CMN/CMN.MAM.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x5, "data/chara/CMN/CMN.MAF.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x6, "data/chara/CMN/CMN.CL3.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x7, "data/chara/CMN/CMN.JCO.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x8, "data/chara/CMN/CMN.BUL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x9, "data/chara/CMN/CMN.GTG.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xa, "data/chara/CMN/CMN.GHS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xb, "data/chara/CMN/CMN.GHL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xc, "data/chara/CMN/CMN.YMC.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xd, "data/chara/CMN/CMN.SBM.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xe, "data/chara/CMN/CMN.FRZ.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0xf, "data/chara/CMN/CMN.COL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x10, "data/chara/CMN/CMN.TRS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x11, "data/chara/CMN/CMN.G16.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x12, "data/chara/CMN/CMN.VDL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x13, "data/chara/CMN/CMN.BRL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x14, "data/chara/CMN/CMN.BLS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x15, "data/chara/CMN/CMN.WIS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x16, "data/chara/CMN/CMN.SLG.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x17, "data/chara/CMN/CMN.DDR.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x18, "data/chara/CMN/CMN.GRD.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x19, "data/chara/CMN/CMN.RSB.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1a, "data/chara/CMN/CMN.ZBN.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1b, "data/chara/HST/HST.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1c, "data/chara/CMN/CMN.TKT.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1d, "data/chara/CMN/CMN.ROK.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1e, "data/chara/CMN/CMN.DND.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x1f, "data/chara/CMN/CMN.SCR.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x20, "data/chara/CMN/CMN.BLM.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x21, "data/chara/CMN/CMN.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x22, "data/chara/BRL/BRL.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x23, "data/chara/DDR/DDR.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x24, "data/chara/COL/COL.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x25, "data/chara/FRZ/FRZ.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x26, "data/chara/TKT/TKT.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x27, "data/chara/HUM/HUM.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x28, "data/chara/HUF/HUF.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x29, "data/chara/SYM/SYM.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2a, "data/chara/SYF/SYF.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2b, "data/chara/NMC/NMC.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2c, "data/chara/FRI/FRI.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2d, "data/chara/MAM/MAM.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2e, "data/chara/MAF/MAF.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x2f, "data/chara/CMN/CMN.APL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x30, "data/chara/CMN/CMN.GNY.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x31, "data/chara/CMN/CMN.BAT.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x32, "data/chara/CMN/CMN.JES.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x33, "data/chara/CMN/CMN.RCM.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x34, "data/chara/CMN/CMN.FR4.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x35, "data/chara/CMN/CMN.CO2.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x36, "data/chara/CMN/CMN.HIT.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x37, "data/chara/CMN/CMN.VDS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x38, "data/chara/CMN/CMN.BJK.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x39, "data/chara/CMN/CMN.ZMS.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x3a, "data/chara/CMN/CMN.GOK.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x3b, "data/chara/CMN/CMN.URN.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x42, "data/chara/CMN/CMN.DBR.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x43, "data/chara/CMN/CMN.TM0.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x44, "data/chara/CMN/CMN.KFL.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x45, "data/chara/CMN/CMN.GBR.lby.ean", 1, 0x80);
    Battle::SetCharacterFile(m_animations258, 0x46, "data/chara/CMN/CMN.THJ.lby.ean", 1, 0x80);
    if (m_extra_files450 == 1) {
        Battle::SetCharacterFile(m_animations258, 0x47, "data/chara/CM2/CM2.XAC.frs.ean", 1, 0x80);
        Battle::SetCharacterFile(m_animations258, 0x48, "data/chara/XAC/XAC.fce.ean", 1, 0x80);
        Battle::SetCharacterFile(m_animations258, 0x49, "data/chara/CM2/CM2.XAN.frs.ean", 1, 0x80);
        Battle::SetCharacterFile(m_animations258, 0x4a, "data/chara/XAN/XAN.fce.ean", 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_animations258);
}

void CResource::LoadEventMaps() {
    for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
        if (g_1414b8870[i] != nullptr && m_event_maps130[i].m_file == nullptr) {
            m_event_maps130[i].m_file = XG_NEW CMapFile(PathBuffer<0x80>("data/stage/%s_EVE.map", g_1414b8870[i]));
        }
    }
}

// Shares the maps that stay loaded with the stage files of the lobbies, then
// loads the lobby's own map, the maps of the area and the .spm files.
void CResource::LoadMaps(int area) {
    StageFiles* files = g_141582828;
    int city[1] = {1};
    int stage13[1] = {13};
    int stage14[1] = {14};
    int stage15[1] = {15};
    int stage16[1] = {16};
    const int* stages[13] = {city, city, city, city, city, city, city, city, city, stage13, stage14, stage15, stage16};
    int counts[13] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    for (int i = 0; i < counts[area]; ++i) {
        int stage = stages[area][i];
        if (files->Find(stage) == nullptr) {
            files->Add(stage, XG_NEW CMapFile(PathBuffer<0x80>("data/stage/%s.map", g_1414b87f0[stage - 1])));
        }
    }
    if (m_maps20[0].m_file == nullptr) {
        m_maps20[0].m_file = XG_NEW CMapFile("data/stage/LBY.map");
    }
    for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
        MapEntry& entry = m_maps20[i + 1];
        if (entry.m_file == nullptr) {
            CMapFile* file = files->Find(dat_14108cd70[i]);
            if (file != nullptr) {
                entry.m_shared = 1;
                entry.m_file = file;
            } else if (dat_14108cd30[area] & (1 << i)) {
                entry.m_file = XG_NEW CMapFile(PathBuffer<0x80>("data/stage/%s.map", g_1414b87f0[i]));
            }
        }
    }
    for (int i = 0; i < sizeof(m_extra_maps230) / sizeof(m_extra_maps230[0]); ++i) {
        if (g_1414b88f0[i] != nullptr && (dat_14108cdb0[area] & (1 << i))) {
            m_extra_maps230[i].m_file = XG_NEW CMapFile(PathBuffer<0x80>("data/stage/%s.map", g_1414b88f0[i]));
        }
    }
    if (m_stage268 == nullptr) {
        m_stage268 = XG_NEW Battle::CharacterFileTable(1 + STAGE_COUNT);
        m_template_index2cc = Battle::AppendCharacterFile(m_stage268, "data/stage/template.map", 1, 0x80);
        for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
            if (g_1414b8900[i] != nullptr) {
                Battle::SetCharacterFile(m_stage268, i + 1,
                                         PathBuffer<0x80>("data/stage/%s/%s.spm", g_1414b8980[i], g_1414b8900[i]), 1, 0x80);
            }
        }
        Battle::RequestCharacterFiles(m_stage268);
    }
}

// Each argument asks for one group. The shared maps are taken out of the stage
// files first, so that no entry keeps a deleted file.
void CResource::Finalize() {
    if (m_message348 != nullptr) {
        delete m_message348;
        m_message348 = nullptr;
    }
    if (m_system250 != nullptr) {
        delete m_system250;
        m_system250 = nullptr;
    }
    if (m_animations258 != nullptr) {
        delete m_animations258;
        m_animations258 = nullptr;
    }
    if (m_text260 != nullptr) {
        delete m_text260;
        m_text260 = nullptr;
    }
    if (m_stage268 != nullptr) {
        delete m_stage268;
        m_stage268 = nullptr;
    }
    if (m_actions270 != nullptr) {
        delete m_actions270;
        m_actions270 = nullptr;
    }
    m_lobby_text_index2c4 = -1;
    m_log_view_text_index2c8 = -1;
    m_template_index2cc = -1;
    m_extra_files450 = 0;
    for (auto it = m_charas2e0.begin(), end = m_charas2e0.end(); it != end; ++it) {
        if (it->second.m_state04 != 0) {
            it->second.Release();
        }
        LoadCharas();
    }
    m_charas2e0.clear();
    for (int i = 0; i < sizeof(m_maps20) / sizeof(m_maps20[0]); ++i) {
        if (!m_maps20[i].m_shared && m_maps20[i].m_file != nullptr) {
            delete m_maps20[i].m_file;
            m_maps20[i].m_file = nullptr;
        }
    }
    for (int i = 0; i < sizeof(m_extra_maps230) / sizeof(m_extra_maps230[0]); ++i) {
        if (!m_extra_maps230[i].m_shared && m_extra_maps230[i].m_file != nullptr) {
            delete m_extra_maps230[i].m_file;
            m_extra_maps230[i].m_file = nullptr;
        }
    }
    for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
        if (!m_event_maps130[i].m_shared && m_event_maps130[i].m_file != nullptr) {
            delete m_event_maps130[i].m_file;
            m_event_maps130[i].m_file = nullptr;
        }
    }
    m_tables350.Clear();
}

void CResource::UpdateCharas() {
    if (m_charas_active2d4) {
        LoadCharas();
    }
}

// Follows the characters that load, picks those that have to make room for
// others, and starts to load the ones that are wanted.
void CResource::LoadCharas() {
    CConfig* config = CConfig::GetInstance();
    m_load_time2d0 += Common::GetFrameDelta();
    if (g_141568238->GetFile(0) == nullptr) {
        return;
    }
    const auto end = m_charas2e0.end();
    std::vector<CharaResourceEntry*> loaded;
    std::vector<CharaResourceEntry*> wanted;
    unsigned int loading = 0;
    unsigned int active = 0;
    loaded.clear();
    wanted.clear();
    for (auto it = m_charas2e0.begin(); it != end; ++it) {
        CharaResourceEntry* entry = &it->second;
        entry->m_is_dropped14 = 0;
        const int state = entry->m_state04;
        switch (entry->m_state04) {
        case 1:
            if (entry->m_priority10 <= 0) {
                continue;
            }
            break;
        case 2:
        case 4:
            break;
        case 3: {
            LobbyCharaResourceBase* resource = entry->m_resource08;
            resource->Poll();
            if (resource->m_state16c == Common::CharaResourceBase::STATE_LOADED) {
                entry->m_state04 = 4;
                entry->Release();
            } else {
                entry->m_time18 += Common::GetFrameDelta();
                if (entry->m_time18 > 6.0f) {
                    entry->sub_140416da0();
                    entry->sub_140416c00();
                }
            }
            continue;
        }
        case 5:
            entry->sub_140416da0();
            entry->sub_140416c00();
            continue;
        default:
            continue;
        }
        if (state == 2) {
            LobbyCharaResourceBase* resource = entry->m_resource08;
            resource->Poll();
            if (resource->m_state16c == Common::CharaResourceBase::STATE_LOADED) {
                entry->m_state04 = 4;
            }
        }
        if (entry->m_state04 == 4) {
            ++entry->m_priority10;
        }
        if (state == 4) {
            if (entry->m_priority10 <= -10000) {
                entry->m_is_dropped14 = 1;
            } else {
                ++active;
                loaded.push_back(entry);
            }
        } else if (state == 2) {
            ++loading;
            ++active;
        } else if (state == 1) {
            if (entry->m_priority10 <= -10000) {
                entry->m_is_dropped14 = 1;
            } else {
                wanted.push_back(entry);
            }
        }
    }

    int is_sorted = 0;
    if (m_drop_time2d8 > 0.0f) {
        m_drop_time2d8 -= Common::GetFrameDelta();
    } else if (active >= config->m_unk74) {
        unsigned int dropped = 0;
        const unsigned int drop_max = config->m_unk110;
        const int loaded_count = static_cast<int>(loaded.size());
        const int wanted_count = static_cast<int>(wanted.size());
        const int count = loaded_count > wanted_count ? wanted_count : loaded_count;
        std::sort(loaded.begin(), loaded.end(), CharaResourceEntry::IsLower);
        std::sort(wanted.begin(), wanted.end(), CharaResourceEntry::IsHigher);
        is_sorted = 1;
        for (int i = 0; i < count; ++i) {
            const int priority = loaded[i]->m_priority10;
            if (priority >= wanted[i]->m_priority10) {
                break;
            }
            loaded[i]->m_is_dropped14 = 1;
            if (++dropped >= drop_max) {
                break;
            }
        }
        m_drop_time2d8 = config->m_unk114;
    }

    if (m_load_time2d0 >= config->m_unk100 && loading < config->m_unk104 && active < config->m_unk74) {
        if (!is_sorted) {
            std::sort(wanted.begin(), wanted.end(), CharaResourceEntry::IsHigher);
        }
        unsigned int started = 0;
        for (auto it = wanted.begin(); it != wanted.end(); ++it) {
            if ((*it)->m_state04 != 1) {
                continue;
            }
            LobbyCharaResourceBase* resource = (*it)->m_resource08;
            const int id = resource->m_unkc8;
            LobbyCharaEntry avatar;
            g_141568240->GetEntry(avatar, id);
            const int chara = avatar.m_block00.m_unknown00[0];
            Common::CharaResourceParam param(chara);
            if (!IsAvatar(chara)) {
                param.m_costume04 = (*it)->m_costume22;
            }
            int quality = 0;
            param.m_unk08 = 0x100;
            switch ((*it)->m_unknown20) {
            case 0: quality = 8; break;
            case 1: quality = 4; break;
            case 2: quality = 2; break;
            }
            param.m_unk0c = 0x40;
            if (sub_1404a58e0(chara) != 0) {
                param.m_unk08 = quality | 0x100;
            }
            if (IsAvatar(avatar.m_block00.m_unknown00[0])) {
                param.m_unk2c = 1;
            }
            resource->Setup(&param);
            (*it)->m_state04 = 2;
            ++started;
            if (loading + started >= config->m_unk104 || active + started >= config->m_unk74) {
                break;
            }
        }
        m_load_time2d0 = 0.0f;
    }
}

void CResource::ReleaseMaps(int lobby, int stages, int extras, int events) {
    if (lobby) {
        StageFiles* files = g_141582828;
        if (files->Find(0) != nullptr) {
            CMapFile* file = files->Remove(0);
            m_maps20[0].m_shared = 0;
            m_maps20[0].m_file = nullptr;
            delete file;
        }
        if (m_maps20[0].m_file != nullptr) {
            delete m_maps20[0].m_file;
            m_maps20[0].m_file = nullptr;
        }
    }
    if (stages) {
        StageFiles* files = g_141582828;
        for (int stage = 1; stage < 1 + STAGE_COUNT; ++stage) {
            if (files->Find(stage) != nullptr) {
                CMapFile* file = files->Remove(stage);
                for (int i = 0; i < 1 + STAGE_COUNT; ++i) {
                    if (m_maps20[i].m_file == file) {
                        m_maps20[i].m_shared = 0;
                        m_maps20[i].m_file = nullptr;
                    }
                }
                delete file;
            }
        }
    }
    for (int i = 1; i < sizeof(m_maps20) / sizeof(m_maps20[0]); ++i) {
        if (!m_maps20[i].m_shared && m_maps20[i].m_file != nullptr) {
            delete m_maps20[i].m_file;
            m_maps20[i].m_file = nullptr;
        }
    }
    if (extras) {
        for (int i = 0; i < sizeof(m_extra_maps230) / sizeof(m_extra_maps230[0]); ++i) {
            if (!m_extra_maps230[i].m_shared && m_extra_maps230[i].m_file != nullptr) {
                delete m_extra_maps230[i].m_file;
                m_extra_maps230[i].m_file = nullptr;
            }
        }
    }
    if (events) {
        for (int i = 0; i < sizeof(m_event_maps130) / sizeof(m_event_maps130[0]); ++i) {
            if (!m_event_maps130[i].m_shared && m_event_maps130[i].m_file != nullptr) {
                delete m_event_maps130[i].m_file;
                m_event_maps130[i].m_file = nullptr;
            }
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
