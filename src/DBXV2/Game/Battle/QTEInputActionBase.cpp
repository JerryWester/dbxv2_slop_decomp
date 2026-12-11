#include "XG/Heap.h"
#include "Drv/Drv.h"
#include "Game/Battle/QTEInputActionBase.h"
#include <unordered_map>

namespace XG { namespace Game { namespace Battle {

// GUESS: names. Pad state from sub_1402eeeb0(0): held buttons +0x68,
// triggered buttons +0x6c.
struct QTEPadState {
    unsigned char m_unknown00[0x68];
    unsigned int m_hold68;
    unsigned int m_trigger6c;
};
QTEPadState* sub_1402eeeb0(int pad);

// GUESS: names. Key-assignment owner (dat_141568158): sub_1402f2290 returns
// the key code table for a player.
struct QTEKeyAssign {
    const unsigned int* GetKeyTable(int player);  // sub_1402f2290
};
extern QTEKeyAssign* g_141568158;
int sub_1402ed9c0(unsigned int key);  // key held
int sub_1402ed9e0(unsigned int key);  // key triggered

// GUESS: names. Mouse-button and key mappings to pad button bits,
// (mouse mask -> bits) and (key table index -> bits). Both are 0x40-byte
// std::unordered_map globals built from initializer lists by 0x14022f780
// (dynamic initializers 0x140002e10/0x140002e80); only their node lists
// (+0x08) are walked here.
extern std::unordered_map<unsigned int, unsigned int> g_1415823f0;
extern std::unordered_map<unsigned int, unsigned int> g_141582430;

static inline unsigned int MouseHold(const Drv::Mouse::Input& input) {
    return reinterpret_cast<const unsigned int*>(&input.unk10)[0];
}
static inline unsigned int MouseTrigger(const Drv::Mouse::Input& input) {
    return reinterpret_cast<const unsigned int*>(&input.unk10)[1];
}

QTEInputActionBase::QTEInputActionBase(const QTEInputActionDescBase& desc)
    : QTEActionBase(desc), m_index14(desc.m_index10), m_buttons18(desc.m_buttons14) {
    m_state10 = 0;
}

QTEInputActionDescBase::QTEInputActionDescBase(const QTEActionParam& param)
    : QTEActionDescBase(param), m_index10(param.m_value04), m_buttons14(param.m_value0c) {
}

QTETakeOverInputParamBase::QTETakeOverInputParamBase() {
}

inline QTEInputActionBase::~QTEInputActionBase() {
}

QTEInputActionDescBase::~QTEInputActionDescBase() {
}

QTETakeOverInputParamBase::~QTETakeOverInputParamBase() {
}

// Pad button bits of the mouse buttons in `input`.
static inline unsigned int MouseButtonBits(unsigned int input) {
    unsigned int bits = 0;
    for (const auto& entry : g_1415823f0) {
        if ((entry.first & input) == entry.first) {
            bits |= entry.second;
        }
    }
    return bits;
}

// Pad button bits of the assigned keys for which `test` reports true.
static inline unsigned int KeyButtonBits(int (*test)(unsigned int)) {
    const unsigned int* keys = g_141568158->GetKeyTable(0);
    unsigned int bits = 0;
    for (const auto& entry : g_141582430) {
        if (test(keys[entry.first])) {
            bits |= entry.second;
        }
    }
    return bits;
}

unsigned int QTEInputActionBase::GetTriggerBits() {
    unsigned int bits = sub_1402eeeb0(0)->m_trigger6c;
    bits |= MouseButtonBits(MouseTrigger(Drv::Mouse::GetInput(0)));
    return KeyButtonBits(sub_1402ed9e0) | bits;
}

unsigned int QTEInputActionBase::GetHoldBits() {
    unsigned int bits = sub_1402eeeb0(0)->m_hold68;
    bits |= MouseButtonBits(MouseHold(Drv::Mouse::GetInput(0)));
    return (KeyButtonBits(sub_1402ed9c0) | bits) & m_buttons18;
}

int QTEInputActionBase::CheckHold(int index) {
    return Evaluate({[this]() -> int { return GetHoldBits() != 0; },
                     [this]() -> int { return GetHoldBits() == m_buttons18; }},
                    index);
}

int QTEInputActionBase::CheckRepeat(int index) {
    return Evaluate({[this]() -> int { return GetTriggerBits() & m_buttons18; },
                     [this]() -> int {
                         if (GetHoldBits() != m_buttons18) {
                             return 0;
                         }
                         return GetTriggerBits() & m_buttons18;
                     }},
                    index);
}

int QTEInputActionBase::Evaluate(std::vector<std::function<int()> > checks, int index) {
    int result = 0;
    if (index == -1) {
        index = m_index14;
    }
    if (checks.size() > static_cast<std::size_t>(index) && index >= 0) {
        result = checks[index]();
    }
    return result;
}

int QTEInputActionBase::CheckInput(int index) {
    return Evaluate({[this]() -> int { return GetHoldBits() != m_buttons18; },
                     [this]() -> int { return GetHoldBits() == 0; }},
                    index);
}

int QTEInputActionBase::IsType(int type) {
    if (type == -1) {
        return 1;
    }
    return QTEActionBase::IsType(type);
}

}}}  // namespace XG::Game::Battle
