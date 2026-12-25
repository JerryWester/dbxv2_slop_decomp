#pragma once
#include <string>
#include <unordered_map>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Job/Helper.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Lobby/CharaResourceEntry.h"
#include "Game/Lobby/CMapFile.h"
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/ResourceTables.h"

namespace XG {
namespace Game {
namespace Lobby {

struct LobbyCharaRequest;

// RTTI: Lobby::CResource : CSingleton<CResource>, Job::Helper. Files of the
// lobby: maps, texts, user interface, characters. GUESS: every member and
// method name; most are those of MatchingLobby::CResource, which is the same
// class with a single stage.
class CResource : public CSingleton<CResource>, public Job::Helper {
public:
    enum { STAGE_COUNT = 16, EXTRA_MAP_COUNT = 2, SYSTEM_FILE_COUNT = 19 };

    CResource();           // 0x1404138a0
    virtual ~CResource();  // deleting 0x140413bf0

    void StopCharas();                                 // 0x140413cc0
    void StartCharas();                                // 0x140413cd0
    int CountLoadingCharas() const;                    // 0x140413ce0
    CharaResourceEntry* GetCharaEntry(int id);         // 0x140413d20
    const void* GetLogViewText() const;                // 0x140413e80
    const void* GetActionFile(const int& index) const;     // 0x140413ec0
    const void* GetAnimationFile(const int& index) const;  // 0x140413f10
    CMapFile* GetExtraMap(int index) const;            // 0x140413f60
    static std::string GetStageName(unsigned int stage);  // 0x140413f80
    CMapFile* GetEventMap(int stage) const;            // 0x140413ff0
    const void* GetSystemFile(unsigned int file) const;         // 0x140414010
    unsigned int GetSystemFileSize(unsigned int file) const;    // 0x140414030
    CMapFile* GetMap(int stage) const;                 // 0x140414070
    int GetStageArea(int stage) const;                 // 0x140414090
    const void* GetTemplateMap() const;                // 0x1404140b0
    const void* GetStageFile(int stage) const;         // 0x1404140d0
    Common::Message::File* GetMessageFile() const;     // 0x1404140f0
    int CountLoadedCharas() const;                     // 0x140414130
    void SetupMessage();                               // 0x140414170
    void SetupActionFiles();                           // 0x140414210
    int AreMapsLoaded() const;                         // 0x140414270
    int AreActionFilesReady() const;                   // 0x140414350
    int AreAnimationFilesReady() const;                // 0x140414370
    int IsSystemReady();                               // 0x140414390
    void RequestChara(CharaResourceEntry* entry, int id, const LobbyCharaRequest* request, bool flag);  // 0x1404143f0
    void RequestSystem();                              // 0x140414490
    void SetExtraFiles(int extra);                     // 0x140414680
    void RequestActionFiles();                         // 0x140414690
    void RequestAnimationFiles();                      // 0x140415040
    void LoadEventMaps();                              // 0x140415ae0
    void LoadMaps(int area);                           // 0x140415bb0
    void Finalize();                                   // 0x140415fe0
    void UpdateCharas();                               // 0x1404164c0
    void ReleaseMaps(int lobby, int stages, int extras, int events);  // 0x1404161e0

private:
    struct MapEntry {
        MapEntry() : m_file(nullptr), m_shared(0) {}

        CMapFile* m_file;
        int m_shared;  // the file belongs to the stage files
    };

    const void* GetLobbyText() const;
    void LoadCharas();  // 0x1404164d0 GUESS: name

    MapEntry m_maps20[1 + STAGE_COUNT];           // +0x020, the lobby and its stages
    MapEntry m_event_maps130[STAGE_COUNT];        // +0x130
    MapEntry m_extra_maps230[EXTRA_MAP_COUNT];    // +0x230
    Battle::CharacterFileTable* m_system250;      // +0x250, user interface and tables
    Battle::CharacterFileTable* m_animations258;  // +0x258, .ean files
    Battle::CharacterFileTable* m_text260;        // +0x260
    Battle::CharacterFileTable* m_stage268;       // +0x268
    Battle::CharacterFileTable* m_actions270;     // +0x270, .bac files
    int m_system_index278[SYSTEM_FILE_COUNT];     // +0x278, indices in m_system250
    int m_lobby_text_index2c4;                    // indices in m_text260
    int m_log_view_text_index2c8;
    int m_template_index2cc;                      // index in m_stage268
    float m_load_time2d0;                         // since characters were taken from the queue
    int m_charas_active2d4;
    float m_drop_time2d8;                         // until more characters may be dropped
    std::unordered_map<int, CharaResourceEntry> m_charas2e0;
    mutable Monitor m_monitor320;                 // +0x320
    Common::Message::File* m_message348;          // +0x348
    ResourceTables m_tables350;                   // +0x350
    int m_extra_files450;                         // +0x450, 1: with the files of XAC and XAN
};
static_assert(sizeof(CResource) == 0x458, "CResource size, by its members");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
