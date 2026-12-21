#include "Game/Sound/System.h"
#include "Game/Sound/Handle.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/CSoundPlay.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Monitor.h"
#include "XG/Heap.h"
#include "ao/System.h"
#include <cstring>
#include <string>

// The reviewed request caller invokes the shared narrow-string constructor.
extern template std::basic_string<char>::basic_string(const char*);

namespace XG { namespace Game { namespace Sound {
// C633: supplied cue-table contract; row/column names are GUESS.
struct CueInfo { int category; int type; int flag; };
static_assert(sizeof(CueInfo) == 12, "reviewed cue-table stride");
static_assert(offsetof(CueInfo, type) == 4 && offsetof(CueInfo, flag) == 8, "cue columns");
extern const CueInfo dat_140fd1930[0x28b];

// Existing shared sound monitor at 0x141587aa0.
extern Monitor g_sound_monitor;
// Opaque game-side entry points; names and owning APIs remain unreviewed.
extern int sub_140043140(Handle* handle);
extern int sub_1400433d0(Handle* handle);
// Existing filesystem existence query; same caller contract as QSTResourceManager.
extern int sub_1402dca90(const char* path);
extern void sub_1403644c0(System* system);
extern "C" void sub_14099c4e8();
// Opaque provider boundaries: only arguments explicitly passed by ReleaseBank.
extern "C" void sub_14099ef74();
extern "C" void sub_1409930e8(void* bank);
extern "C" void sub_14099ef98();
// Provider boundary only: no provider object layout or implementation is used.
extern "C" void* sub_140992e54(const void* data, unsigned int size, void* context,
                              const char* path, void* work, unsigned int work_size);

void System::UpdateIfReady() {
    if (m_initialized != 0 && Common::GetFrameDelta() > 0.0f) Update();
}
void System::Update() {
    sub_14099c4e8();
    MonitorLock lock(g_sound_monitor);
    sub_1403644c0(this);
    for (auto it = m_handles.begin(); m_handles.end() != it;) {
        Handle* handle = *it;
        handle->UpdateFade();
        if (sub_1400433d0(handle) == 0) { ++it; continue; }
        if (handle->GetPlayerValue() != 0) { ++it; continue; }
        m_retired.push_back(handle);
        it = m_handles.erase(it);
    }
    for (auto it = m_retired.begin(); m_retired.end() != it;) {
        Handle* handle = *it;
        if (!handle->IsStopped()) { ++it; continue; }
        std::ptrdiff_t i = 0;
        PlayerSlot* slot = m_players;
        for (; i < 0x100; ++i, ++slot) {
            if (slot->player == handle->GetPlayer()) {
                if (--slot->references <= 0) {
                    slot->player = nullptr;
                    slot->bank = -1;
                    slot->unknown0c = 0;
                    slot->references = 0;
                }
                break;
            }
        }
        delete handle;
        it = m_retired.erase(it);
    }
    int muted = ao::System::GetInstance()->vf06() != 0;
    if (muted) {
        if (m_muted == 0) {
            m_muted = 1;
            for (auto it = m_handles.begin(); it != m_handles.end(); ++it) (*it)->SetMuted(1);
        }
    } else if (m_muted == 1) {
        m_muted = 0;
        for (auto it = m_handles.begin(); it != m_handles.end(); ++it) (*it)->SetMuted(0);
    }
}
Handle* System::GetHandle(int index) {
    Handle* result = nullptr;
    MonitorLock lock(g_sound_monitor);
    if (static_cast<int>(m_handles.size()) > index) result = m_handles[index];
    return result;
}
Handle* System::FindHandle(int cue) {
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it)
        if (sub_140043140(*it) == cue) return *it;
    return nullptr;
}
std::size_t System::GetHandleCount() const { return m_handles.size(); }
float System::GetCategoryVolume(int category) const {
    if (category < 0) return 1.0f;
    return m_category_volumes[category];
}
int System::IsBankLoaded(int bank) const { return m_banks[bank] != nullptr; }
int System::AreAllHandlesStopped() {
    {
        MonitorLock lock(g_sound_monitor);
        for (auto it = m_handles.begin(); m_handles.end() != it; ++it) {
            if ((*it)->IsStopped() == 0) goto not_stopped;
        }
    }
    return 1;
not_stopped:
    return 0;
}

// The native helper reads the singleton rather than its incoming receiver.
int System::IsCueBankTypeDisabled(int cue) {
    System* system = GetInstancePtr();
    for (int type = 0; type < 5; ++type) {
        if (system->m_bank_types[type] != 0) {
            if (type < 0 || type == (cue >= 0x28b ? 0 : dat_140fd1930[cue].type))
                return 1;
        }
    }
    return 0;
}

// C613: game-side controls; names are GUESS, existing caller ABIs are retained.
int System::IsRuntimeBankLoaded(int bank) const {
    return m_runtime_banks[bank] != nullptr;
}

void System::SetCategoryVolume(int category, float volume) {
    MonitorLock lock(g_sound_monitor);
    if (category < 0) {
        for (int i = 0; i < 5; ++i) m_category_volumes[i] = volume;
    } else {
        m_category_volumes[category] = volume;
    }
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it) {
        Handle* handle = *it;
        if (handle->GetCategory() == category) handle->ApplyVolume(-1.0f);
    }
}

void System::ReleaseBank(int bank) {
    MonitorLock lock(g_sound_monitor);
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it) {
        Handle* handle = *it;
        if (handle && sub_140043140(handle) == bank) handle->DetachOwner();
    }
    if (--m_bank_info[bank].uses <= 0) {
        for (auto it = m_bank_requests.begin(); it != m_bank_requests.end(); ++it) {
            BankRequest& request = *it;
            if (&request == m_banks[bank]) {
                if (--request.references <= 0) {
                    sub_14099ef74();
                    if (request.bank) sub_1409930e8(request.bank);
                    sub_14099ef98();
                    Common::ReleaseFile(request.file);
                    m_bank_requests.erase(it);
                }
                break;
            }
        }
        m_runtime_banks[bank] = nullptr;
        m_banks[bank] = nullptr;
        std::memset(m_bank_info[bank].name, 0, sizeof(m_bank_info[bank].name));
        m_bank_info[bank].kind = 0;
        m_bank_info[bank].uses = 0;
    }
}

int System::BankFileExists(const char* name) {
    std::string path("data/sound/");
    path.append(name);
    path.append(".acb", 4);
    return sub_1402dca90(path.c_str());
}

int System::RequestBank(int bank, const char* name, int kind) {
    std::string path("data/sound/");
    path.append(name);
    path.append(".acb", 4);
    {
        MonitorLock lock(g_sound_monitor);
        if (m_banks[bank] == nullptr) {
            Battle::CharacterFileHandle* file = Common::RequestFile(path.c_str(), 1, 0x80);
            if (file != nullptr) {
                for (auto it = m_bank_requests.begin(); it != m_bank_requests.end(); ++it) {
                    BankRequest& request = *it;
                    if (std::strcmp(request.file->GetPathBuffer(), file->GetPathBuffer()) == 0) {
                        m_banks[bank] = &request;
                        ++request.references;
                        break;
                    }
                }
                if (m_banks[bank] == nullptr) {
                    BankRequest request = {file, nullptr, 1};
                    m_bank_requests.push_back(request);
                    m_banks[bank] = &m_bank_requests.back();
                } else {
                    Common::ReleaseFile(file);
                }
                m_pending_banks.push_back(bank);
                std::strcpy(m_bank_info[bank].name, name);
                m_bank_info[bank].kind = kind;
                ++m_bank_info[bank].uses;
            }
        } else if (std::strcmp(m_bank_info[bank].name, name) == 0 && m_bank_info[bank].kind == kind) {
            ++m_bank_info[bank].uses;
            return 1;
        }
    }
    return m_banks[bank] != nullptr;
}

void sub_1403644c0(System* system) {
    for (auto it = system->m_pending_banks.begin(); it != system->m_pending_banks.end();) {
        int bank = *it;
        System::BankRequest* request = system->m_banks[bank];
        if (request == nullptr) {
            it = system->m_pending_banks.erase(it);
            continue;
        }
        Battle::CharacterFileHandle* file = request->file;
        if (file == nullptr) {
            it = system->m_pending_banks.erase(it);
            continue;
        }
        if (request->bank != nullptr) {
            system->m_runtime_banks[bank] = request->bank;
            it = system->m_pending_banks.erase(it);
            continue;
        }
        if (file->IsLoaded()) {
            std::string path;
            if (system->m_bank_info[bank].kind != 0) {
                path.append(reinterpret_cast<const char*>(system->m_bank_path_storage));
                path.append(system->m_bank_info[bank].name);
                path.append(".awb", 4);
            }
            system->m_runtime_banks[bank] = request->bank =
                sub_140992e54(file->GetData(), file->GetSize(), system->m_bank_context,
                             path.c_str(), nullptr, 0);
            it = system->m_pending_banks.erase(it);
        } else if (file->vf02() != 0) {
            --system->m_banks[bank]->references;
            if (system->m_banks[bank]->references <= 0) {
                Common::ReleaseFile(system->m_banks[bank]->file);
                for (auto request_it = system->m_bank_requests.begin();
                     request_it != system->m_bank_requests.end(); ++request_it) {
                    if (request_it->file == system->m_banks[bank]->file) {
                        system->m_bank_requests.erase(request_it);
                        break;
                    }
                }
            }
            system->m_banks[bank] = nullptr;
            std::memset(system->m_bank_info[bank].name, 0, sizeof(system->m_bank_info[bank].name));
            system->m_bank_info[bank].kind = 0;
            system->m_bank_info[bank].uses = 0;
            it = system->m_pending_banks.erase(it);
        } else {
            ++it;
        }
    }
}
}}}

namespace XG { namespace Game { namespace Menu {
// Existing caller ABI. GUESS behavior: retire the first active sound handle.
void sub_140363bf0(void* value) {
    if (value == nullptr) return;
    Sound::Handle* handle = static_cast<Sound::Handle*>(value);
    Sound::System* system = Sound::System::GetInstancePtr();
    MonitorLock lock(Sound::g_sound_monitor);
    for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
        if (handle == *it) {
            handle->StopWithReleaseTime(500);
            system->m_retired.push_back(handle);
            system->m_handles.erase(it);
            break;
        }
    }
}
}}}


namespace XG { namespace Game { namespace Sound {
// GUESS names; preserve the existing free-function caller ABIs.
// 0x140363290: report pointer membership in the active handle vector.
void QueryHandleRegistration(int* out_status, void* handle) {
    System* system = System::GetInstancePtr();
    MonitorLock lock(g_sound_monitor);
    *out_status = 0;
    auto it = system->m_handles.begin();
    auto end = system->m_handles.end();
    for (; it != end; ++it) {
        if (handle == *it) {
            *out_status = 1;
            break;
        }
    }
}

// 0x1403636d0: update the playback flag on all matching cue handles.
void SetCuePlaybackFlag(int cue, int flag) {
    System* system = System::GetInstancePtr();
    MonitorLock lock(g_sound_monitor);
    for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
        Handle* handle = *it;
        if (cue == handle->GetCueId()) handle->SetPlaybackFlag(flag);
    }
}
}}}


namespace XG { namespace Game { namespace Sound {
// GUESS names and parameter names, preserving the observed free-function ABIs.
// 0x140363770: negative bank type selects all; cue is queried in either case.
void SetBankTypePaused(int paused, int bank_type, int fade_ms) {
    System* system = System::GetInstancePtr();
    MonitorLock lock(g_sound_monitor);
    for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
        Handle* handle = *it;
        int cue = handle->GetCueId();
        if (bank_type < 0 || bank_type == (cue >= 0x28b ? 0 : dat_140fd1930[cue].type))
            handle->SetPaused(paused, fade_ms);
    }
}

// 0x140363840: the first argument is pause mode, not the caller's guessed channel.
void SetCuePaused(int paused, int cue, int fade_ms) {
    System* system = System::GetInstancePtr();
    MonitorLock lock(g_sound_monitor);
    for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
        Handle* handle = *it;
        if (cue == handle->GetCueId()) handle->SetPaused(paused, fade_ms);
    }
}

// Stop helpers release the monitor before the existing opaque provider update.
// 0x140364060
void StopBankType(int bank_type, int release_ms) {
    {
        System* system = System::GetInstancePtr();
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            int cue = handle->GetCueId();
            if (bank_type < 0 || bank_type == (cue >= 0x28b ? 0 : dat_140fd1930[cue].type))
                handle->StopWithReleaseTime(release_ms);
        }
    }
    sub_14099c4e8();
}

// 0x140364130
void StopCue(int cue, int release_ms) {
    {
        System* system = System::GetInstancePtr();
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            if (cue == handle->GetCueId()) handle->StopWithReleaseTime(release_ms);
        }
    }
    sub_14099c4e8();
}

// 0x1403641e0: both endpoints are inclusive signed cue ids.
void StopCueRange(int first, int last, int release_ms) {
    {
        System* system = System::GetInstancePtr();
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            int cue = handle->GetCueId();
            if (first <= cue && last >= cue) handle->StopWithReleaseTime(release_ms);
        }
    }
    sub_14099c4e8();
}

// 0x140364290
void StopPlayback(int cue, int playback_low, int release_ms) {
    {
        System* system = System::GetInstancePtr();
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            if (cue == handle->GetCueId() && playback_low == handle->GetPlaybackLow())
                handle->StopWithReleaseTime(release_ms);
        }
    }
    sub_14099c4e8();
}
}}}

namespace XG { namespace Game { namespace Sound {
// C623: names are GUESS; cue-table metadata and pending-bank bookkeeping only.
int System::GetCueFlag(int cue) {
    int value = cue >= 0x28b ? 0 : dat_140fd1930[cue].flag;
    return static_cast<unsigned char>(value) & 1;
}
int System::ArePendingBanksEmpty() const { return m_pending_banks.empty(); }

// Game-owned allocation callbacks. Context is unused; header/counter are 32-bit.
// The shared allocator's name/file arguments are null and line is -1.
extern unsigned int g_work_bytes;  // GUESS name; 0x141587a98
void* AllocateWork(void* context, unsigned int bytes) {
    unsigned int total = bytes + sizeof(unsigned int);
    unsigned int* allocation = static_cast<unsigned int*>(
        ::operator new[](total, nullptr, -1, nullptr));
    g_work_bytes += total;
    *allocation = total;
    return allocation + 1;
}
void FreeWork(void* context, void* value) {
    if (value == nullptr) return;
    unsigned int* allocation = static_cast<unsigned int*>(value) - 1;
    unsigned int total = *allocation;
    delete[] allocation;
    g_work_bytes -= total;
}

// GUESS: retire one registered handle with a caller-selected release duration.
void RetireHandle(Handle* handle, int release_ms) {
    if (handle == nullptr) return;
    System* system = System::GetInstancePtr();
    MonitorLock lock(g_sound_monitor);
    for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
        if (handle == *it) {
            handle->StopWithReleaseTime(release_ms);
            system->m_retired.push_back(handle);
            system->m_handles.erase(it);
            break;
        }
    }
}
}}}

namespace XG { namespace Game { namespace Menu {
// Existing factory declaration/ownership retained; body is outside this claim.
void* sub_140362760(int bank, int flags);
}}}
namespace XG { namespace Game { namespace Sound {
// GUESS: replay every registered handle with the selected cue identifier.
void PlayRegisteredCue(int cue, int play_cue, int release_ms, int priority,
                       int temporary_value, int flags) {
    System* system = System::GetInstancePtr();
    {
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            if (cue == handle->GetCueId())
                handle->PlayWithParameters(play_cue, priority, release_ms,
                                           temporary_value, 0, 0, flags);
        }
    }
    sub_14099c4e8();
}

// C623/C626: names are GUESS. Existing Menu/Quest aliases ignore the return.
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity,
                     void* listener, void* forward, float maximum,
                     int attack_ms, int bypass, int flags) {
    if (bypass != 0) return 1;
    Handle* handle = static_cast<Handle*>(Menu::sub_140362760(bank, 0));
    if (handle == nullptr) return 0;
    handle->SetUnknown10(1);
    handle->SetSourceTransform(static_cast<Eva::EmVector*>(source),
                               static_cast<Eva::EmVector*>(velocity));
    handle->SetListenerTransform(static_cast<Eva::EmVector*>(listener),
                                 static_cast<Eva::EmVector*>(forward));
    if (source && listener && maximum >= 0.0f)
        handle->UpdateDistanceControl(static_cast<Eva::EmVector*>(source),
                                       static_cast<Eva::EmVector*>(listener), maximum);
    handle->SetTag(tag);
    return handle->PlayCue(cue, attack_ms, 0, 0, flags);
}
int PlayExistingCue(int /* unused first argument */, int cue, void* value, int tag,
                    void* source, void* velocity, void* listener, void* forward,
                    float maximum, int attack_ms, int bypass, int flags) {
    if (bypass != 0) return 1;
    Handle* handle = static_cast<Handle*>(value);
    if (handle == nullptr) return 0;
    handle->SetUnknown10(1);
    handle->SetSourceTransform(static_cast<Eva::EmVector*>(source),
                               static_cast<Eva::EmVector*>(velocity));
    handle->SetListenerTransform(static_cast<Eva::EmVector*>(listener),
                                 static_cast<Eva::EmVector*>(forward));
    if (source && listener && maximum >= 0.0f)
        handle->UpdateDistanceControl(static_cast<Eva::EmVector*>(source),
                                       static_cast<Eva::EmVector*>(listener), maximum);
    handle->SetTag(tag);
    return handle->PlayCue(cue, attack_ms, 0, 0, flags);
}
int CreateAndResolveCue(int bank, void* cue, int tag, void* source, void* velocity,
                        void* listener, void* forward, float maximum,
                        int priority, int bypass, int flags) {
    if (bypass != 0) return 1;
    Handle* handle = static_cast<Handle*>(Menu::sub_140362760(bank, 0));
    if (handle == nullptr) return 0;
    handle->SetUnknown10(1);
    handle->SetSourceTransform(static_cast<Eva::EmVector*>(source),
                               static_cast<Eva::EmVector*>(velocity));
    handle->SetListenerTransform(static_cast<Eva::EmVector*>(listener),
                                 static_cast<Eva::EmVector*>(forward));
    if (source && listener && maximum >= 0.0f)
        handle->UpdateDistanceControl(static_cast<Eva::EmVector*>(source),
                                       static_cast<Eva::EmVector*>(listener), maximum);
    handle->SetTag(tag);
    return handle->ResolveAndPlay(cue, priority, 0, 0, flags);
}
}}}

namespace XG { namespace Game { namespace Sound {
// GUESS name; 0x140362280. Group arrays are updated before entering the monitor.
void System::SetGroupEnabled(int enabled, int group, float volume) {
    if (enabled == 0 && m_group_enabled[group] == 0) return;
    if (volume == -1.0f) {
        if (enabled) volume = 1.0f;
        else volume = 0.0f;
    }
    m_group_enabled[group] = enabled;
    m_group_volumes[group] = volume;
    MonitorLock lock(g_sound_monitor);
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it) {
        Handle* handle = *it;
        if (enabled) handle->SetPlayerValue(group, volume);
        else handle->SetPlayerValue(group, 0.0f);
    }
}
}}}

namespace XG { namespace Game { namespace Sound {
// C637: System-owned fallback. Supplied initialization allocates Handle(0,0,0,0,0);
// the independently reviewed Shutdown deletes it and clears this pointer.
extern Handle* g_fallback_handle;
extern "C" void sub_140995f94(void* player);  // opaque provider reset boundary

// GUESS reconstruction helper; C635 supports this inline acquisition boundary.
inline void* System::AcquirePlayer(int cue, int keep_playing) {
    if (keep_playing != 0) {
        for (int i = 0; i < 0x100; ++i) {
            if (m_players[i].unknown0c != 0 && m_players[i].bank == cue) {
                ++m_players[i].references;
                return m_players[i].player;
            }
        }
    }
    for (int i = 0; i < 0x100; ++i) {
        if (m_players[i].bank == -1) {
            m_players[i].player = m_runtime_players[i];
            m_players[i].bank = cue;
            m_players[i].unknown0c = keep_playing;
            ++m_players[i].references;
            sub_140995f94(m_runtime_players[i]);
            return m_runtime_players[i];
        }
    }
    return nullptr;
}

// GUESS name; 0x140362760. Player-slot references are acquired before allocation.
Handle* CreateHandle(int cue, int keep_playing) {
    if (static_cast<unsigned int>(cue) <= 0x28a) {
        System* system = System::GetInstancePtr();
        if (system->m_runtime_banks[cue] != nullptr) {
            MonitorLock lock(g_sound_monitor);
            void* player = system->AcquirePlayer(cue, keep_playing);
            Handle* handle = XG_NEW Handle(cue, cue >= 0x28b ? 0 : dat_140fd1930[cue].category,
                                         keep_playing, player, system->m_runtime_banks[cue]);
            if (handle == nullptr) return g_fallback_handle;
            if (system->m_handles.size() < 0x120) {
                system->m_handles.push_back(handle);
            } else {
                delete handle;
                handle = nullptr;
            }
            return handle;
        }
    }
    return nullptr;
}
}}}

namespace XG { namespace Game { namespace Sound {
// GUESS name; 0x140363da0. Stop, wait for playback, then collect flagged handles.
void StopAndCollectHandles() {
    System* system = System::GetInstancePtr();
    {
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
            Handle* handle = *it;
            handle->GetCueId();  // Native call is retained even though its result is unused.
            handle->StopWithReleaseTime(0);
        }
    }
    sub_14099c4e8();
    for (;;) {
        {
            MonitorLock lock(g_sound_monitor);
            for (auto it = system->m_handles.begin(); system->m_handles.end() != it; ++it) {
                if ((*it)->IsStopped() == 0) goto update_handles;
            }
        }
        break;
update_handles:
        system->Update();
    }
    {
        MonitorLock lock(g_sound_monitor);
        for (auto it = system->m_handles.begin(); system->m_handles.end() != it;) {
            Handle* handle = *it;
            if (handle == nullptr) { ++it; continue; }
            if (handle->GetUnknown10() == 0) { ++it; continue; }
            std::ptrdiff_t i = 0;
            System::PlayerSlot* slot = system->m_players;
            for (; i < 0x100; ++i, ++slot) {
                if (slot->player == handle->GetPlayer()) {
                    if (--slot->references <= 0) {
                        slot->player = nullptr;
                        slot->bank = -1;
                        slot->unknown0c = 0;
                        slot->references = 0;
                    }
                    break;
                }
            }
            delete handle;
            it = system->m_handles.erase(it);
        }
    }
}
// Opaque provider boundaries observed only in this game shutdown caller.
extern "C" void sub_14099513c(void* player);
extern "C" void sub_1409a1960(void* object);
extern "C" void sub_1409932cc();
extern "C" void sub_1409a1270();
extern "C" void sub_14099fa1c();
extern "C" void sub_14099cfb4(int state);
extern "C" void sub_1409a2be8();

void System::Shutdown() {
    if (m_initialized == 0) return;
    {
        MonitorLock lock(g_sound_monitor);
        Singleton<Common::CSoundPlay>::GetInstancePtr()->Stop();
        for (auto it = m_handles.begin(); m_handles.end() != it; ++it) {
            Handle* handle = *it;
            if (handle->GetUnknown10() != 0) delete handle;
        }
        m_handles.clear();
        for (auto it = m_retired.begin(); m_retired.end() != it; ++it) delete *it;
        m_retired.clear();
        sub_14099ef74();
        void** runtime_player = m_runtime_players;
        PlayerSlot* slot = m_players;
        for (std::size_t remaining = 0x100; remaining != 0;
             --remaining, ++runtime_player, ++slot) {
            sub_14099513c(*runtime_player);
            *runtime_player = nullptr;
            slot->player = nullptr;
            slot->bank = -1;
            slot->unknown0c = 0;
            slot->references = 0;
        }
        sub_14099ef98();
    }
    if (g_fallback_handle != nullptr) {
        delete g_fallback_handle;
        g_fallback_handle = nullptr;
    }
    if (m_unknown120 != nullptr) {
        sub_1409a1960(m_unknown120);
        m_unknown120 = nullptr;
    }
    std::memset(m_runtime_banks, 0, sizeof(m_runtime_banks));
    std::memset(m_banks, 0, sizeof(m_banks));
    BankInfo* info = m_bank_info;
    for (std::size_t remaining = 0x28b; remaining != 0; --remaining, ++info) {
        std::memset(info->name, 0, sizeof(info->name));
        info->kind = 0;
        info->uses = 0;
    }
    sub_14099ef74();
    sub_1409932cc();
    sub_14099ef98();
    for (auto it = m_bank_requests.begin(); it != m_bank_requests.end(); ++it) {
        if (it->file != nullptr) Common::ReleaseFile(it->file);
    }
    m_bank_requests.clear();
    m_pending_banks.clear();
    sub_1409a1270();
    sub_14099fa1c();
    sub_14099cfb4(m_state);
    sub_1409a2be8();
    m_initialized = 0;
}

}}}
