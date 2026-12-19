#pragma once

namespace XG { namespace Game { namespace Battle {

// #1317: RTTI has no bases and one deleting-destructor slot. This caller
// view covers the observed fields through 0x2c; allocation extent and the
// original public API are not established.
class PadVibration {
public:
    PadVibration();                         // 0x1401fc3c0
    virtual ~PadVibration();                // 0x1401fc410, deleting 0x1401fc490

    void SetDuration(float duration, int mode);   // 0x1401fc530
    void ResetPauseState();                 // 0x1401fc5c0
    void BindDevice(unsigned int device);   // 0x1401fc5d0; 9 selects all devices
    void Configure(unsigned int value, unsigned int device); // 0x1401fc650
    void ApplyPattern(int slot);            // 0x1401fc690
    void ApplyPattern0();                   // 0x1401fc720
    void ApplyPattern2();                   // 0x1401fc730
    void ApplyPattern1();                   // 0x1401fc740
    void Stop();                            // 0x1401fc750
    void Update();                          // 0x1401fc7c0
    void UpdateDevice(unsigned int device); // 0x1401fc8d0

private:
    unsigned int m_device;                  // 0x08, initially -1
    int m_paused;                           // 0x0c
    float m_remaining;                      // 0x10, remaining duration, initially -1.0
    int m_patternIds[6];                    // 0x14, initially 3..8
};

}}} // namespace XG::Game::Battle
