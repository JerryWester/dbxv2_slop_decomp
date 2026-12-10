#include "XG/Heap.h"
#include "Game/Event/BattleNormal.h"
#include "Game/System/UserLog.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Event {

namespace {
struct ModeState {
    unsigned char unk00[0x14];
    int mode;  // 0x14
};
}  // namespace

extern void* g_141568310;
extern ModeState* g_14157f2b8;
extern void* g_1415681b8;
extern void* g_141568230;

void* sub_140828ce0(void* mgr);
unsigned int shared_vfunc_1402DA3A0(void* obj);
int sub_14080f110(void* mgr);
int sub_140813160(void* mgr);
int sub_1402c50e0(void* mgr);

BattleNormal::~BattleNormal() {
    unsigned int label = 0;
    if (sub_140828ce0(g_141568310)) {
        label = shared_vfunc_1402DA3A0(sub_140828ce0(g_141568310));
    }
    System::UserLog::Send(0xe, 0x21, label, 0);
    Common::SetFrameDeltaScale(1.0f);

    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    if (m_unk20) {
        delete m_unk20;
        m_unk20 = nullptr;
    }
    if (m_unk28) {
        delete m_unk28;
        m_unk28 = nullptr;
    }
    if (m_unk30) {
        delete m_unk30;
        m_unk30 = nullptr;
    }
    if (m_unk38) {
        delete m_unk38;
        m_unk38 = nullptr;
    }
    if (m_unk40) {
        delete m_unk40;
        m_unk40 = nullptr;
    }
    if (m_unk90) {
        delete m_unk90;
        m_unk90 = nullptr;
    }
    if (m_unke0) {
        delete m_unke0;
        m_unke0 = nullptr;
    }
    if (m_unke8) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
}

void BattleNormal::vf12() {
    switch (g_14157f2b8->mode) {
    case 1:
        if (!sub_14080f110(g_1415681b8)) {
            return;
        }
        break;
    default:
        break;
    }
    vf13();
}

void BattleNormal::vf10() {
    switch (g_14157f2b8->mode) {
    case 1:
        if (!sub_140813160(g_1415681b8)) {
            return;
        }
        break;
    default:
        break;
    }
    vf11();
}

void BattleNormal::vf36() {
    if (!m_unk6c || sub_1402c50e0(g_141568230)) {
        m_unk08 &= ~1u;
        m_unk10 = 1;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
