#pragma once
#include "XG/Singleton.h"
#include "Eva/EmTask.h"
#include <list>
#include <vector>
#include <cstddef>

namespace XG { namespace Game { namespace Battle { class CharacterFileHandle; }}}
namespace XG { namespace Game { namespace Menu { void sub_140363bf0(void* handle); }}}

namespace XG { namespace Game { namespace Sound {
class Handle;

// RTTI: System : Singleton<System>. Startup allocates 0x1a4c0 bytes.
// Only reviewed game-owned fields are typed here. Provider objects stay opaque;
// constructor/destructor definitions require a separate lifetime review.
class System : public Singleton<System> {
public:
    System();
    ~System() override;
    void Shutdown();  // GUESS name; 0x140362480
    void UpdateIfReady();
    void Update();
    Handle* GetHandle(int index);
    Handle* FindHandle(int cue);
    std::size_t GetHandleCount() const;
    float GetCategoryVolume(int category) const;
    int IsBankLoaded(int bank) const;
    int AreAllHandlesStopped();
    int BankFileExists(const char* name);  // GUESS name; 0x140363030, receiver unused
    int RequestBank(int bank, const char* name, int kind);  // GUESS name
    int IsCueBankTypeDisabled(int cue);  // GUESS name; receiver is unused
    int IsRuntimeBankLoaded(int bank) const;  // GUESS name; runtime handle presence
    void SetCategoryVolume(int category, float volume);  // GUESS name
    void ReleaseBank(int bank);  // GUESS name
    int GetCueFlag(int cue);  // GUESS name; 0x140363110, metadata bit 0
    int ArePendingBanksEmpty() const;  // GUESS name; 0x140363220
    void SetGroupEnabled(int enabled, int group, float volume);  // GUESS name; 0x140362280

private:
    inline void* AcquirePlayer(int cue, int keep_playing);  // GUESS reconstruction helper
    // Retain the existing update-helper ABI; its original nominal API is unknown.
    friend void sub_1403644c0(System* system);
    friend Handle* CreateHandle(int cue, int keep_playing);  // GUESS name; 0x140362760
    friend void StopAndCollectHandles();  // GUESS name; 0x140363da0
    friend void Menu::sub_140363bf0(void* handle);
    friend void PlayRegisteredCue(int cue, int play_cue, int release_ms, int priority, int temporary_value, int flags);
    friend void RetireHandle(Handle* handle, int release_ms);
    friend void QueryHandleRegistration(int* out_status, void* handle);
    friend void SetCuePlaybackFlag(int cue, int flag);
    friend void SetBankTypePaused(int paused, int bank_type, int fade_ms);
    friend void SetCuePaused(int paused, int cue, int fade_ms);
    friend void StopBankType(int bank_type, int release_ms);
    friend void StopCue(int cue, int release_ms);
    friend void StopCueRange(int first, int last, int release_ms);
    friend void StopPlayback(int cue, int playback_low, int release_ms);
    struct BankRequest {
        Battle::CharacterFileHandle* file;
        void* bank;             // opaque provider handle
        int references;
    };
    struct BankInfo {
        char name[0x80];
        int kind;
        int uses;              // +0x84; signed release comparison
    };
    static_assert(sizeof(BankRequest) == 0x18, "reviewed game list value");
    static_assert(sizeof(BankInfo) == 0x88, "reviewed game cache stride");
    struct PlayerSlot {
        void* player;       // +0x00
        int bank;           // +0x08; reset to -1
        int unknown0c;      // +0x0c; reset to 0
        int references;     // +0x10
        int unknown14;      // +0x14; not initialized by the reviewed constructor
    };
    Eva::EmTask m_task;                  // +0x08
    int m_initialized;                  // +0x10
    int m_muted;                        // +0x14
    // Opaque span to the next reviewed field, not a recovered path-buffer extent.
    // Only the NUL-terminated narrow-string start at +0x18 is used.
    unsigned char m_bank_path_storage[0x100];
    void* m_bank_context;               // +0x118, opaque provider argument
    void* m_unknown120;                 // +0x120, opaque provider object
    void* m_runtime_players[0x100];     // +0x128, opaque provider handles
    void* m_runtime_banks[0x28b];       // +0x928, opaque provider handles
    BankInfo m_bank_info[0x28b];        // +0x1d80
    BankRequest* m_banks[0x28b];        // +0x17758, aliases into m_bank_requests
    std::list<BankRequest> m_bank_requests;  // +0x18bb0
    std::list<int> m_pending_banks;     // +0x18bc0
    std::vector<Handle*> m_handles;      // +0x18bd0
    std::vector<Handle*> m_retired;      // +0x18be8
    PlayerSlot m_players[0x100];         // +0x18c00
    int m_state;                        // +0x1a400
    float m_category_volumes[5];         // +0x1a404
    int m_group_enabled[8];             // +0x1a418
    float m_group_volumes[8];            // +0x1a438
    unsigned char m_unknown1a458[0x50];
    int m_bank_types[5];                 // +0x1a4a8
};
static_assert(sizeof(System) == 0x1a4c0, "native allocation extent");
}}}
