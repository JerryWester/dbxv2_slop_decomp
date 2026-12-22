#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// The table of the avatars of the players (vtable 0x140f9aeb8) and the .bcs
// files of the eight avatar races. Several units still name this class
// Lobby::LobbyCharaTable. GUESS: all names besides the class. The contents of
// the entries are opaque.
class AvatarDataManager : public Singleton<AvatarDataManager> {
public:
    enum { RACE_NUM = 8, ENTRY_NUM = 0x400 };

    AvatarDataManager();
    virtual ~AvatarDataManager();

    Lobby::LobbyCharaEntry* AddEntry();  // the first free entry, null when full
    void RemoveEntry(int id);
    void RemoveEntry(Lobby::LobbyCharaEntry* entry);
    void Release();
    const void* GetRaceFile(int race);  // race: 100 to 107
    int GetEntry(Lobby::LobbyCharaEntry& out, int id);
    Lobby::LobbyCharaEntry* FindEntry(int id);
    void Setup();  // requests the files and makes entry 0
    void SetEntry(const Lobby::LobbyCharaEntry& entry, int id);

private:
    Battle::CharacterFileTable m_files;  // +0x08
    Lobby::LobbyCharaEntry* m_entries;   // +0x28
    unsigned int m_capacity;             // +0x30
    unsigned int m_num;                  // +0x34
    Monitor m_monitor;                   // +0x38
};
static_assert(sizeof(AvatarDataManager) == 0x60, "monitor at +0x38");

}  // namespace Common
}  // namespace Game
}  // namespace XG
