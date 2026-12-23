#include "Game/Common/PadOggyUserInput.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Pad {

static COggyUserInput* s_oggy_user_input_0;  // 0x141585110
static COggyUserInput* s_oggy_user_input_1;  // 0x141585118
static COggyUserInput* s_oggy_user_input_2;  // 0x141585120
bool g_141585128;

// Inlined in CreateOggyUserInputs, too.
static __forceinline void DeleteInputs() {
    if (s_oggy_user_input_2 != nullptr) {
        delete s_oggy_user_input_2;
        s_oggy_user_input_2 = nullptr;
    }
    if (s_oggy_user_input_1 != nullptr) {
        delete s_oggy_user_input_1;
        s_oggy_user_input_1 = nullptr;
    }
    if (s_oggy_user_input_0 != nullptr) {
        delete s_oggy_user_input_0;
        s_oggy_user_input_0 = nullptr;
    }
}

void CreateOggyUserInputs() {
    DeleteInputs();
    s_oggy_user_input_0 = new (nullptr, -1, nullptr) COggyUserInput(0);
    s_oggy_user_input_1 = new (nullptr, -1, nullptr) COggyUserInput(1);
    s_oggy_user_input_2 = new (nullptr, -1, nullptr) COggyUserInput(2);
}

void DeleteOggyUserInputs() { DeleteInputs(); }

COggyUserInput* GetOggyUserInput(int kind) {
    if (kind == 0) return s_oggy_user_input_0;
    if (kind == 1) return s_oggy_user_input_1;
    return s_oggy_user_input_2;
}

COggyUserInput* GetOggyUserInput() { return s_oggy_user_input_0; }

void SetUnk141585128(bool value) { g_141585128 = value; }

}  // namespace Pad
}  // namespace Common
}  // namespace Game
}  // namespace XG
