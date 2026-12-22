#include "Game/MatchingLobby/CResource.h"
#include "Game/Battle/CharacterFileHandle.h"
#include <cstring>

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
template <> PathBuffer<0x80>::PathBuffer(const char* format, ...);   // 0x1403c6470
template <> PathBuffer<0x100>::PathBuffer(const char* format, ...);  // 0x140410570

const char* sub_1402b9940();  // language suffix
void sub_140195c70(const void* data);

// GUESS: name. The stage files that the lobby shares.
struct StageFiles {
    Lobby::CMapFile* Find(int stage);              // 0x1403c48d0
    void Add(int stage, Lobby::CMapFile* file);    // 0x1403c4910
};
extern StageFiles* g_141582828;

extern const char* g_1414b8cf0[19];  // paths of the system files
extern const char* g_1414b8d88[1];   // stage names
extern const char* g_1414b8d90[1];   // stage names of the .spm files

namespace MatchingLobby {

CResource::CResource()
    : m_files80(0x34), m_monitor148(0) {
    m_system50 = nullptr;
    m_files58 = nullptr;
    m_text60 = nullptr;
    m_stage68 = nullptr;
    m_files70 = nullptr;
    m_files78 = nullptr;
    m_unknownfc = 0;
    m_charas_active100 = 0;
    std::memset(m_maps20, 0, sizeof(m_maps20));
    std::memset(m_event_maps40, 0, sizeof(m_event_maps40));
    m_charas108.clear();
    m_message170 = nullptr;
    m_unknown104 = 0;
    Finalize();
}

CResource::~CResource() {
    Helper::Clear();
    Finalize();
}

void CResource::StopCharas() {
    m_charas_active100 = 0;
}

void CResource::StartCharas() {
    m_charas_active100 = 1;
}

int CResource::CountLoadingCharas() const {
    int count4 = 0;
    int count2 = 0;
    for (auto it = m_charas108.begin(); it != m_charas108.end(); ++it) {
        if (it->second.m_state04 == 4) {
            ++count4;
        } else if (it->second.m_state04 == 2) {
            ++count2;
        }
    }
    return count4 + count2;
}

// Returns the entry of the character and creates it on first use.
Lobby::CharaResourceEntry* CResource::GetCharaEntry(int id) {
    MonitorLock lock(m_monitor148);
    auto it = m_charas108.find(id);
    if (it == m_charas108.end()) {
        it = m_charas108.insert(std::pair<const int, Lobby::CharaResourceEntry>(id, Lobby::CharaResourceEntry())).first;
    }
    return &it->second;
}

const void* CResource::GetLobbyText() const {
    if (m_text60 != nullptr && Battle::AreCharacterFilesReady(m_text60)) {
        return Battle::GetLoadedCharacterFile(m_text60, m_lobby_text_indexf0);
    }
    return nullptr;
}

const void* CResource::GetLogViewText() const {
    if (m_text60 != nullptr && Battle::AreCharacterFilesReady(m_text60)) {
        return Battle::GetLoadedCharacterFile(m_text60, m_log_view_text_indexf4);
    }
    return nullptr;
}

const void* CResource::GetFile78(const int& index) const {
    if (m_files78 != nullptr && Battle::AreCharacterFilesReady(m_files78)) {
        return Battle::GetLoadedCharacterFile(m_files78, index);
    }
    return nullptr;
}

const void* CResource::GetFile58(const int& index) const {
    if (m_files58 != nullptr && Battle::AreCharacterFilesReady(m_files58)) {
        return Battle::GetLoadedCharacterFile(m_files58, index);
    }
    return nullptr;
}

// The result for an unknown stage is a string built from a null pointer, as in
// the game.
std::string CResource::GetStageName(unsigned int stage) {
    if (stage >= 1) {
        return static_cast<const char*>(nullptr);
    }
    return g_1414b8d88[stage];
}

// -1 is the lobby itself.
Lobby::CMapFile* CResource::GetStageMap(int stage) const {
    if (static_cast<unsigned int>(stage + 1) > 3) {
        return nullptr;
    }
    return m_maps20[stage + 1].m_file;
}

const void* CResource::GetSystemFile(unsigned int file) const {
    if (m_system50 != nullptr) {
        return Battle::GetLoadedCharacterFile(m_system50, m_system_indexa4[file]);
    }
    return nullptr;
}

unsigned int CResource::GetSystemFileSize(unsigned int file) const {
    if (m_system50 != nullptr) {
        Battle::CharacterFileHandle* handle = Battle::GetCharacterFileHandle(m_system50, m_system_indexa4[file]);
        if (handle != nullptr) {
            return handle->GetSize();
        }
    }
    return 0;
}

Lobby::CMapFile* CResource::GetMap(int index) const {
    if (static_cast<unsigned int>(index + 1) > 3) {
        return nullptr;
    }
    return m_maps20[index].m_file;
}

const void* CResource::GetTemplateMap() const {
    if (m_template_indexf8 >= 0) {
        return Battle::GetLoadedCharacterFile(m_stage68, m_template_indexf8);
    }
    return nullptr;
}

const void* CResource::GetStageFile(int index) const {
    if (index != -1) {
        return Battle::GetLoadedCharacterFile(m_stage68, index);
    }
    return nullptr;
}

const void* CResource::GetFile80(unsigned int index) const {
    if (Battle::AreCharacterFilesReady(&m_files80)) {
        return Battle::GetLoadedCharacterFile(&m_files80, index);
    }
    return nullptr;
}

Common::Message::File* CResource::GetMessageFile() const {
    if (m_message170 != nullptr && m_message170->IsLoaded()) {
        return m_message170;
    }
    return nullptr;
}

int CResource::CountLoadedCharas() const {
    int count3 = 0;
    int count5 = 0;
    for (auto it = m_charas108.begin(); it != m_charas108.end(); ++it) {
        if (it->second.m_state04 == 3) {
            ++count3;
        } else if (it->second.m_state04 == 5) {
            ++count5;
        }
    }
    return count3 + count5;
}

void CResource::SetupMessage() {
    m_message170 = XG_NEW Common::Message::File();
    m_message170->Load(GetLobbyText(), 0);
    m_tables178.Setup();
}

void CResource::SetupFiles78() {
    for (unsigned int i = 0; i < static_cast<unsigned int>(Battle::GetCharacterFileCount(m_files78)); ++i) {
        const void* data = Battle::GetLoadedCharacterFile(m_files78, i);
        if (data != nullptr) {
            sub_140195c70(data);
        }
    }
}

int CResource::AreMapsLoaded() const {
    for (int i = 0; i < sizeof(m_maps20) / sizeof(m_maps20[0]); ++i) {
        Lobby::CMapFile* file = m_maps20[i].m_file;
        if (file != nullptr && !file->IsLoaded()) {
            return 0;
        }
    }
    if (!Battle::AreCharacterFilesReady(m_stage68)) {
        return 0;
    }
    for (int i = 0; i < sizeof(m_event_maps40) / sizeof(m_event_maps40[0]); ++i) {
        Lobby::CMapFile* file = m_event_maps40[i].m_file;
        if (file != nullptr && !file->IsLoaded()) {
            return 0;
        }
    }
    return 1;
}

int CResource::AreFiles78Ready() const {
    if (m_files78 != nullptr) {
        return Battle::AreCharacterFilesReady(m_files78);
    }
    return 0;
}

int CResource::AreFiles58Ready() const {
    if (m_files58 != nullptr) {
        return Battle::AreCharacterFilesReady(m_files58);
    }
    return 0;
}

int CResource::AreFiles70Ready() const {
    return Battle::AreCharacterFilesReady(m_files70);
}

int CResource::AreFiles80Ready() const {
    return Battle::AreCharacterFilesReady(&m_files80);
}

int CResource::IsSystemReady() {
    if (m_text60 != nullptr && Battle::AreCharacterFilesReady(m_text60) &&
        m_system50 != nullptr && Battle::AreCharacterFilesReady(m_system50) &&
        m_tables178.IsReady()) {
        return 1;
    }
    return 0;
}

// Requests the texts of the current language and the system files.
void CResource::RequestSystem() {
    if (m_text60 != nullptr) {
        delete m_text60;
        m_text60 = nullptr;
    }
    m_text60 = XG_NEW Battle::CharacterFileTable(2);
    m_lobby_text_indexf0 = Battle::AppendCharacterFile(
        m_text60, PathBuffer<0x100>("data/msg/lobby_text_%s.msg", sub_1402b9940()), 1, 0x80);
    m_log_view_text_indexf4 = Battle::AppendCharacterFile(
        m_text60, PathBuffer<0x100>("data/msg/LogView_text_%s.msg", sub_1402b9940()), 1, 0x80);
    Battle::RequestCharacterFiles(m_text60);
    if (m_system50 != nullptr) {
        delete m_system50;
        m_system50 = nullptr;
    }
    m_system50 = XG_NEW Battle::CharacterFileTable(19);
    for (unsigned int i = 0; i < 19; ++i) {
        m_system_indexa4[i] = Battle::AppendCharacterFile(m_system50, g_1414b8cf0[i], 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_system50);
    m_tables178.Request();
}

void CResource::ResetFile80(int index) {
    Battle::ResetCharacterFile(&m_files80, index);
}

void CResource::LoadEventMaps() {
    for (int i = 0; i < sizeof(m_event_maps40) / sizeof(m_event_maps40[0]); ++i) {
        if (m_event_maps40[i].m_file == nullptr) {
            m_event_maps40[i].m_file =
                XG_NEW Lobby::CMapFile(PathBuffer<0x80>("data/stage/%s_EVE.map", g_1414b8d88[i]));
        }
    }
}

// Shares the stage's map with the stage files of the lobby, then loads the
// lobby's own map, the template and the stage's .spm file.
void CResource::LoadMaps() {
    StageFiles* files = g_141582828;
    int stages[1] = {1};
    for (int i = 0; i < sizeof(stages) / sizeof(stages[0]); ++i) {
        int stage = stages[i];
        if (files->Find(stage) == nullptr) {
            files->Add(stage, XG_NEW Lobby::CMapFile(PathBuffer<0x80>("data/stage/%s.map", g_1414b8d88[stage - 1])));
        }
    }
    if (m_maps20[0].m_file == nullptr) {
        m_maps20[0].m_file = XG_NEW Lobby::CMapFile("data/stage/LBY.map");
    }
    for (int i = 0; i < sizeof(m_event_maps40) / sizeof(m_event_maps40[0]); ++i) {
        int stage = i + 1;
        MapEntry& entry = m_maps20[stage];
        if (entry.m_file == nullptr) {
            Lobby::CMapFile* file = files->Find(stage);
            if (file != nullptr) {
                entry.m_shared = 1;
                entry.m_file = file;
            } else if (g_1414b8d88[i] != nullptr) {
                entry.m_file = XG_NEW Lobby::CMapFile(PathBuffer<0x80>("data/stage/%s.map", g_1414b8d88[i]));
            }
        }
    }
    if (m_stage68 == nullptr) {
        m_stage68 = XG_NEW Battle::CharacterFileTable(2);
        m_template_indexf8 = Battle::AppendCharacterFile(m_stage68, "data/stage/template.map", 1, 0x80);
        for (int i = 0; i < sizeof(m_event_maps40) / sizeof(m_event_maps40[0]); ++i) {
            if (g_1414b8d90[i] != nullptr) {
                Battle::SetCharacterFile(m_stage68, i + 1,
                                         PathBuffer<0x80>("data/stage/LBY/%s.spm", g_1414b8d90[i]), 1, 0x80);
            }
        }
        Battle::RequestCharacterFiles(m_stage68);
    }
}

void CResource::Finalize() {
    if (m_message170 != nullptr) {
        delete m_message170;
        m_message170 = nullptr;
    }
    if (m_system50 != nullptr) {
        delete m_system50;
        m_system50 = nullptr;
    }
    if (m_files58 != nullptr) {
        delete m_files58;
        m_files58 = nullptr;
    }
    if (m_text60 != nullptr) {
        delete m_text60;
        m_text60 = nullptr;
    }
    if (m_stage68 != nullptr) {
        delete m_stage68;
        m_stage68 = nullptr;
    }
    if (m_files70 != nullptr) {
        delete m_files70;
        m_files70 = nullptr;
    }
    if (m_files78 != nullptr) {
        delete m_files78;
        m_files78 = nullptr;
    }
    Battle::ClearCharacterFiles(&m_files80);
    m_unknowna0 = -1;
    m_lobby_text_indexf0 = -1;
    m_log_view_text_indexf4 = -1;
    m_template_indexf8 = -1;
    for (auto it = m_charas108.begin(), end = m_charas108.end(); it != end; ++it) {
        if (it->second.m_state04 != 0) {
            it->second.Release();
        }
        Func461E00();
    }
    m_charas108.clear();
    for (int i = 0; i < sizeof(m_maps20) / sizeof(m_maps20[0]); ++i) {
        if (!m_maps20[i].m_shared && m_maps20[i].m_file != nullptr) {
            delete m_maps20[i].m_file;
            m_maps20[i].m_file = nullptr;
        }
    }
    for (int i = 0; i < sizeof(m_event_maps40) / sizeof(m_event_maps40[0]); ++i) {
        if (!m_event_maps40[i].m_shared && m_event_maps40[i].m_file != nullptr) {
            delete m_event_maps40[i].m_file;
            m_event_maps40[i].m_file = nullptr;
        }
    }
    m_tables178.Clear();
}

void CResource::UpdateCharas() {
    if (m_charas_active100) {
        Func461E00();
    }
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
