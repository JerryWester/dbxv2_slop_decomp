#pragma once
#include <string>
#include <unordered_map>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Job/Helper.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/MatchingLobby/CMap.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: view of Lobby::CMapFile (vtable 0x141089f48, 0x10 bytes, derives from
// XG::MapFile); only the slots that the resource class uses are named.
class CMapFile {
public:
    explicit CMapFile(const char* path);  // 0x1403fe700
    virtual ~CMapFile();                  // [0]
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual int IsLoaded();               // [10] 0x1403fe890

private:
    void* m_unknown08;
};
static_assert(sizeof(CMapFile) == 0x10, "allocation in CResource");

// GUESS: name. Resources of one character, by character id. Shared with
// Lobby::CResource (folded bodies).
struct CharaResourceEntry {
    CharaResourceEntry();  // 0x140416ba0
    void Release();        // 0x140416cc0

    int m_unknown00;
    int m_state04;
    unsigned __int64 m_unknown08;
    unsigned __int64 m_unknown10;
    unsigned __int64 m_unknown18;
    unsigned __int64 m_unknown20;
};
static_assert(sizeof(CharaResourceEntry) == 0x28, "observed copy extent");

// GUESS: name. Table data parsed from the resource files.
struct ResourceTables {
    ResourceTables();   // 0x140417c50
    ~ResourceTables();  // 0x140417dc0
    void Setup();       // 0x140417ef0
    void Clear();       // 0x1404187b0
    int IsReady();      // 0x140418c20
    void Request();     // 0x140418c70
};

}  // namespace Lobby

namespace MatchingLobby {

// RTTI: MatchingLobby::CResource : Lobby::CSingleton<CResource>, Job::Helper
// (vtable 0x1410992b0). Files of the matching lobby: maps, texts, user
// interface, characters. GUESS: every member and method name.
class CResource : public Lobby::CSingleton<CResource>, public Job::Helper {
public:
    CResource();
    virtual ~CResource();

    void StopCharas();
    void StartCharas();
    int CountLoadingCharas() const;
    Lobby::CharaResourceEntry* GetCharaEntry(int id);
    const void* GetLogViewText() const;
    const void* GetFile78(const int& index) const;
    const void* GetFile58(const int& index) const;
    static std::string GetStageName(unsigned int stage);
    Lobby::CMapFile* GetStageMap(int stage) const;
    const void* GetSystemFile(unsigned int file) const;
    unsigned int GetSystemFileSize(unsigned int file) const;
    Lobby::CMapFile* GetMap(int index) const;
    const void* GetTemplateMap() const;
    const void* GetStageFile(int index) const;
    const void* GetFile80(unsigned int index) const;
    Common::Message::File* GetMessageFile() const;
    int CountLoadedCharas() const;
    void SetupMessage();
    void SetupFiles78();
    int AreMapsLoaded() const;
    int AreFiles78Ready() const;
    int AreFiles58Ready() const;
    int AreFiles70Ready() const;
    int AreFiles80Ready() const;
    int IsSystemReady();
    void RequestSystem();
    void ResetFile80(int index);
    void LoadEventMaps();
    void LoadMaps();
    void Finalize();
    void UpdateCharas();

private:
    struct MapEntry {
        MapEntry() : m_file(nullptr), m_shared(0) {}

        Lobby::CMapFile* m_file;
        int m_shared;  // the file belongs to the stage manager
    };

    const void* GetLobbyText() const;
    void Func461E00();  // 0x140461e00: releases or loads the characters, not written

    MapEntry m_maps20[2];                       // +0x20, the lobby and its stage
    MapEntry m_event_maps40[1];                 // +0x40
    Battle::CharacterFileTable* m_system50;     // +0x50, user interface and tables
    Battle::CharacterFileTable* m_files58;      // +0x58
    Battle::CharacterFileTable* m_text60;       // +0x60
    Battle::CharacterFileTable* m_stage68;      // +0x68
    Battle::CharacterFileTable* m_files70;      // +0x70
    Battle::CharacterFileTable* m_files78;      // +0x78
    Battle::CharacterFileTable m_files80;       // +0x80
    int m_unknowna0;
    int m_system_indexa4[19];                   // indices in m_system50
    int m_lobby_text_indexf0;                   // indices in m_text60
    int m_log_view_text_indexf4;
    int m_template_indexf8;                     // index in m_stage68
    int m_unknownfc;
    int m_charas_active100;                     // enables UpdateCharas
    int m_unknown104;
    std::unordered_map<int, Lobby::CharaResourceEntry> m_charas108;
    mutable Monitor m_monitor148;               // +0x148
    Common::Message::File* m_message170;        // +0x170
    Lobby::ResourceTables m_tables178;          // +0x178, size unknown
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
