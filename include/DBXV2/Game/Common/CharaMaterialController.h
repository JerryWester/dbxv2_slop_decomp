#pragma once
#include <bitset>
#include "Eva/EmMaterialContainer.h"

namespace XG {
namespace Game {
namespace Common {

struct ToonFlags;

struct CharaMatSlot {
    ~CharaMatSlot();  // sub_1400ed9f0 (0x28B)
    void Reset();     // sub_140291b40
    unsigned __int64 m_data[5];
};

struct CharaMatHolder158 {
    ~CharaMatHolder158();  // sub_1402c8e20
    Eva::EmMaterialContainer* GetMaterialContainer();  // sub_140098f00
    unsigned char m_data[0x10];
};

struct CharaMatContainer188 {
    ~CharaMatContainer188();  // sub_1402913f0 (0x10B)
    unsigned char m_data[0x10];
};

struct CharaMatContainer198 {
    ~CharaMatContainer198();  // sub_14003e8b0 (0x20B)
    unsigned char m_data[0x20];
};

class CharaMaterialController {
public:
    explicit CharaMaterialController(Eva::EmMaterialContainer* materials);  // 0x140291210
    virtual ~CharaMaterialController();

    // GUESS: names, from the callers; the bodies are not written yet.
    void ApplyProfile();                       // 0x140291a90
    int SelectProfile(int profile);            // 0x140291b20, 0: no such profile
    int AddProfile(const ToonFlags& flags);    // 0x140291bf0, -1: none free
    void ClearProfiles();                      // 0x140291f70
    void RemoveProfile(int profile);           // 0x140291fe0
    void Restore();                            // 0x140292780

private:
    void ResetSlot(int index);

    std::bitset<8> m_bits08;                       // +0x08 (4 bytes + 4 pad)
    CharaMatSlot m_slots[8];                       // +0x10..+0x14f
    Eva::EmMaterialContainer* m_container150;      // +0x150
    CharaMatHolder158 m_holder158;                 // +0x158..+0x167
    void* m_unk168;                                // +0x168
    unsigned __int64 m_unk170;                     // +0x170
    Eva::IEmMaterialCallbackFunctor* m_callback;   // +0x178
    unsigned __int64 m_unk180;                     // +0x180
    CharaMatContainer188 m_container188;           // +0x188..+0x197
    CharaMatContainer198 m_container198;           // +0x198..+0x1b7
    unsigned __int64 m_unk1b8;                     // +0x1b8
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
