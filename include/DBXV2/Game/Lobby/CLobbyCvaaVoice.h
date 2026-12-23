#pragma once
#include <memory>
#include <queue>
#include <unordered_map>

#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}

namespace Lobby {

// A line that waits to be spoken. GUESS: names.
struct CvaaRequest {
    CvaaRequest(int cue, size_t speaker, float time) : m_cue0(cue), m_speaker8(speaker), m_time10(time) {}

    int m_cue0;
    size_t m_speaker8;  // hash of the name of the speaker
    float m_time10;     // when it was asked for
};
static_assert(sizeof(CvaaRequest) == 0x18, "stride of the queue");

// The voice of the text messages and what it speaks at the moment. GUESS: names.
struct CvaaSpeech {
    ~CvaaSpeech();

    Sound::Handle* m_handle0;
    float m_length8;    // of the line, in seconds
    float m_startc;
    float m_max_wait10;  // older requests are dropped
    float m_repeat14;    // the same line of the same speaker is dropped within this time
    float m_time18;
};
static_assert(sizeof(CvaaSpeech) == 0x20, "end of the times");

// Speaks the fixed messages (chat phrases) of the lobby and of the room of the figure battles.
// RTTI: XG::Game::Lobby::CLobbyCvaaVoice, vtable 0x141088470. GUESS: the names of the methods and
// members. The two functions that set it up (1403eb210, 1403eb300) are not reviewed.
class CLobbyCvaaVoice : public CSingleton<CLobbyCvaaVoice> {
public:
    CLobbyCvaaVoice();                    // 0x1403eab40
    virtual ~CLobbyCvaaVoice() override;  // deleting 0x1403eacf0

    void RequestMessage(int message, const char* speaker);     // 0x1403eae00
    void RequestMessage(int message, const wchar_t* speaker);  // 0x1403eafc0
    void LoadBank();                                           // 0x1403eb4a0
    void PlayFirst();                                          // 0x1403eb4f0
    void PlayNotice(int notice);                               // 0x1403eb590, 0 to 2
    void PlayMessage(int message);                             // 0x1403eb5b0
    void Play(int cue);                                        // 0x1403eb5e0
    void ClearRequests();                                      // 0x1403eb680
    void StartDucking();                                       // 0x1403eb7b0
    void StopPlaying();                                        // 0x1403eb7c0
    void Update(const float& elapsed);                         // 0x1403eb800

private:
    void UpdateRequests(const float& elapsed);  // 0x1403eb900
    bool IsRepeated(CvaaRequest request);       // expanded
    bool IsTooOld(CvaaRequest request);         // expanded
    void Remember(CvaaRequest request);         // expanded
    void EndDucking();                          // expanded
    int GetMessageCue(int message) const;       // expanded
    void Speak(int cue);                        // expanded

    int m_enabled8;         // the own voice
    int m_speech_enabledc;  // the voice of the messages
    int m_ducking10;
    int m_use_table14;      // the messages have numbers of their own
    int m_bank18;
    float m_volume1c;
    float m_volume20;
    float m_duck24;         // for the own voice while both speak
    float m_duck28;         // for the messages
    std::unique_ptr<CvaaSpeech> m_speech30;
    Sound::Handle* m_handle38;
    int m_last_cue40;
    float m_wait44;         // since the last line
    std::queue<CvaaRequest> m_requests48;
    std::unordered_map<size_t, CvaaRequest> m_last70;  // the last line of each speaker
};
static_assert(sizeof(CLobbyCvaaVoice) == 0xb0, "end of the map");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
