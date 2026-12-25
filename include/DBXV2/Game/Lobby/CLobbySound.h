#pragma once
#include <unordered_map>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Lobby/CSingleton.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}

namespace Lobby {

// A sound that waits for its start time. All names are guesses from use.
struct LobbySoundRequest {
    LobbySoundRequest() {
        m_bank = 32;
        m_keepPlaying = 0;
        m_delay = 0.0f;
        m_elapsed = 0.0f;
        m_volume = 1.0f;
        m_fadeScale = 1.0f;
        m_spatial = 0;
        m_position[0] = 0.0f;
        m_position[1] = 0.0f;
        m_position[2] = 0.0f;
        m_unk30[0] = 0;
        m_unk30[1] = 0;
        m_unk38[0] = 0.0f;
        m_unk38[1] = 0.0f;
        m_rangeMin = 0.0f;
        m_rangeMax = 3.0f;
        m_name[0] = 0;
        m_playMode = 0;
        m_follow = 0;
        m_followAxis = 0;
        m_axisValue = 0.0f;
        m_useRange = 0;
    }

    int m_cue;                // +0x00
    int m_bank;               // +0x04
    int m_keepPlaying;        // +0x08, second argument of CreateHandle
    int m_restart0c;          // +0x0c, plays again on the handle that exists
    float m_delay;            // +0x10
    float m_elapsed;          // +0x14
    float m_volume;           // +0x18
    float m_fadeScale;        // +0x1c
    int m_spatial;            // +0x20
    float m_position[3];      // +0x24
    int m_unk30[2];           // +0x30
    float m_unk38[2];         // +0x38
    float m_rangeMin;         // +0x40
    float m_rangeMax;         // +0x44
    char m_name[0x20];        // +0x48
    int m_playMode;           // +0x68
    int m_follow;             // +0x6c, the source follows the listener
    int m_useRange;           // +0x70
    int m_followAxis;         // +0x74, 1 height, 2 z, 3 x stay fixed
    float m_axisValue;        // +0x78
};
static_assert(sizeof(LobbySoundRequest) == 0x7c, "LobbySoundRequest size");

// A sound that plays.
struct LobbySoundPlaying {
    std::string m_name;       // +0x00
    Sound::Handle* m_handle;  // +0x20
    Eva::EmVector m_position; // +0x30
    float m_rangeMax;         // +0x40
    int m_stop;               // +0x44, the next update stops the sound
    int m_stopMs;             // +0x48
    int m_follow;             // +0x4c
    int m_followAxis;         // +0x50
    float m_axisValue;        // +0x54
};
static_assert(sizeof(LobbySoundPlaying) == 0x60, "LobbySoundPlaying size");

// The change from one piece of music to the other.
struct LobbySoundCross {
    LobbySoundCross() { Clear(); }
    void Clear() {
        m_active = 0;
        m_unk04 = 0;
        m_unk08 = 0.0f;
        m_elapsed = 0.0f;
        m_position = Eva::EmMathConst::vZero;
        m_unk20 = 0.0f;
        m_unk24 = 0.0f;
        m_unk28 = 0.0f;
        m_unk2c = 0.0f;
    }

    int m_active;              // +0x00
    int m_unk04;               // +0x04
    float m_unk08;             // +0x08
    float m_elapsed;           // +0x0c
    Eva::EmVector m_position;  // +0x10
    float m_unk20;             // +0x20
    float m_unk24;             // +0x24
    float m_unk28;             // +0x28
    float m_unk2c;             // +0x2c
};
static_assert(sizeof(LobbySoundCross) == 0x30, "LobbySoundCross size");

// XG::Game::Lobby::CLobbySound: the sounds, the music and the voice banks of
// the lobby. The class name is from RTTI; method names are guesses.
class CLobbySound : public CSingleton<CLobbySound> {
public:
    CLobbySound();                                                       // 0x140441140
    // 0x140441340, has the statements of Clear in place
    virtual ~CLobbySound() {
        {
            MonitorLock lock(m_monitor);
            for (unsigned int i = 0; i < m_requests.size(); ++i) {
                if (m_requests[i] != nullptr) {
                    delete m_requests[i];
                    m_requests[i] = nullptr;
                }
            }
            std::vector<LobbySoundRequest*>().swap(m_requests);
        }
        Release();
    }
    void Play(LobbySoundRequest* request, int restart);                  // 0x1404414b0
    void AddRequest(LobbySoundRequest* request);                         // 0x140441610
    void Clear();                                                        // 0x140441860
    void StopMusic(int releaseMs);                                       // 0x140441960
    void FadeMusic(int fadeIn, int duration);                            // 0x140441990
    int GetInstructorBank(int charaId);                                  // 0x140442b20
    int GetInstructorVoiceBank(int charaId, int index, int kind);        // 0x140442b60
    long long GetCueLength(int bank, int cue);                           // 0x140442bb0
    int IsMusicStopped();                                                // 0x140442c40
    int IsPlaying(const std::string& name);                              // 0x140442c70
    int IsRequested(const char* name);                                   // 0x140442ce0
    int AreBanksLoaded();                                                // 0x140442d80
    void ReleaseMusic();                                                 // 0x140443ad0
    void ReleaseVoiceBanks();                                            // 0x140443ba0
    void Release();                                                      // 0x140443d10
    void Remove(const char* name);                                       // 0x1404440a0
    void RequestStop(const char* name, int releaseMs);                   // 0x1404441d0
    void SetMuted(int muted);                                            // 0x1404442e0
    void SetBlocked(int blocked);                                        // 0x1404443a0
    void SetUnk11c(int value);                                           // 0x1404443b0
    void FadeIn(const char* name, int duration, int requests);           // 0x1404443c0
    void FadeOut(const char* name, int duration, int requests);          // 0x140444510
    void SetVolume(const char* name, const float& volume, int requests); // 0x140444660
    void StartCross(const float& unk08, const float& unk28, const float& unk2c);  // 0x1404447b0
    void RequestStopAll(int releaseMs);                                  // 0x1404447f0
    void Stop(const char* name, int releaseMs);                          // 0x140444860
    void Update(const float& dt, const Eva::EmVector& position, const Eva::EmVector& forward);  // 0x140444970
    int GetBankE4() const;  // 0x140044390, folded with other getters of +0xe4
    int sub_1403d0e70() const;  // 0x1403d0e70, folded; the bank of the pets

private:
    typedef std::unordered_map<std::string, LobbySoundPlaying> PlayingMap;

    // IsPlaying and IsRequested as they stand in place in AddRequest.
    int FindPlaying(const std::string& name) {
        MonitorLock lock(m_monitor);
        PlayingMap::iterator it = m_playing.find(name);
        if (it != m_playing.end()) {
            return 1;
        }
        return 0;
    }
    int FindRequested(const char* name) {
        MonitorLock lock(m_monitor);
        for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(), end = m_requests.end(); it != end;
             ++it) {
            if (strcmp((*it)->m_name, name) == 0) return 1;
        }
        return 0;
    }

    XG::Monitor m_monitor;                         // +0x08
    std::vector<LobbySoundRequest*> m_requests;    // +0x30
    PlayingMap m_playing;                          // +0x48
    Sound::Handle* m_music[2];                     // +0x88
    int m_musicSlot;                               // +0x98
    int m_musicId;                                 // +0x9c
    LobbySoundCross m_cross;                       // +0xa0
    int m_unkd0;                                   // +0xd0
    int m_bankd4;                                  // +0xd4
    int m_bankd8;                                  // +0xd8
    int m_bankdc;                                  // +0xdc
    int m_banke0;                                  // +0xe0
    int m_banke4;                                  // +0xe4
    int m_banke8;                                  // +0xe8
    int m_bankec;                                  // +0xec
    int m_bankf0;                                  // +0xf0
    int m_bankf4;                                  // +0xf4
    int m_bankf8;                                  // +0xf8
    int m_bankfc;                                  // +0xfc
    int m_bank100;                                 // +0x100
    int m_bank104;                                 // +0x104
    int m_bank108;                                 // +0x108
    int m_muted;                                   // +0x10c
    int m_blocked;                                 // +0x110
    int m_duckState;                               // +0x114, 1 down, 2 up
    float m_duckLevel;                             // +0x118
    int m_unk11c;                                  // +0x11c
    int m_instructors;                             // +0x120
};
static_assert(sizeof(CLobbySound) == 0x130, "CLobbySound size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
