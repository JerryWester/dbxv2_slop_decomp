#pragma once
#include "XG/OggyUserInput.h"

namespace XG {
namespace Game {
namespace Common {
namespace Pad {

// Hands the buttons of a pad to the movies (vtable 0x140fca8b8). Class name
// from the RTTI, all other names are guesses.
class COggyUserInput : public OggyUserInput {
public:
    COggyUserInput(int kind) : m_kind(kind), m_unk0c(0) {}
    virtual void OnTick(OggyPlayer* player, int* force_tick);  // [0] 0x1402edfa0, only declared

private:
    int m_kind;   // +0x08 0 to 2
    int m_unk0c;  // +0x0c
};
static_assert(sizeof(COggyUserInput) == 0x10, "observed allocation");

void CreateOggyUserInputs();                 // 0x1402edde0
void DeleteOggyUserInputs();                 // 0x1402edf00
COggyUserInput* GetOggyUserInput(int kind);  // 0x1402edf70
COggyUserInput* GetOggyUserInput();          // 0x1402edf90, the first one
void SetUnk141585128(bool value);            // 0x1402ee140, read by OnTick

}  // namespace Pad
}  // namespace Common
}  // namespace Game
}  // namespace XG
