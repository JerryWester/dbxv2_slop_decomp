#pragma once

namespace XG {
namespace Game {
namespace Sound {

class Handle {
public:
    virtual ~Handle();

private:
    bool IsPlaying() const;
    void StopWithRelease(int release_ms);

    unsigned char m_pad08[0x10];   // +0x08
    void* m_player;                // +0x18 (CriAtomExPlayerHn)
    unsigned char m_pad20[0x18];   // +0x20
    int m_release_time;            // +0x38
    int m_unk3c;                   // +0x3c
    int m_stop_time;               // +0x40
    unsigned char m_pad44[0x1c];   // +0x44
    void* m_3d_source;             // +0x60 (CriAtomEx3dSourceHn)
    void* m_3d_listener;           // +0x68 (CriAtomEx3dListenerHn)
};

}  // namespace Sound
}  // namespace Game
}  // namespace XG
