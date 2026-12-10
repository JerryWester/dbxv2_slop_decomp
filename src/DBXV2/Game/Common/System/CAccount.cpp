#include "Game/Common/System/CAccount.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

extern void sub_1402dca50(void* file);

CAccount::~CAccount() {
    if (m_initialized != 0) {
        m_unk6c = 0;
        SetProc(nullptr);
        m_unk70 = 0;
        m_unk74 = -1;
        if (m_unk78 != nullptr) {
            delete m_unk78;
            m_unk78 = nullptr;
        }
        if (m_unk80 != nullptr) {
            delete m_unk80;
            m_unk80 = nullptr;
        }
        if (m_unk88 != nullptr) {
            delete m_unk88;
            m_unk88 = nullptr;
        }
        m_initialized = 0;
    }
    if (m_unkc8 != nullptr) {
        delete m_unkc8;
        m_unkc8 = nullptr;
    }
    if (m_unke8 != nullptr) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
    if (m_unkc0 != nullptr) {
        delete m_unkc0;
        m_unkc0 = nullptr;
    }
    if (m_unkd8 != nullptr) {
        delete m_unkd8;
        m_unkd8 = nullptr;
    }
    if (m_unkd0 != nullptr) {
        sub_1402dca50(m_unkd0);
        m_unkd0 = nullptr;
    }
    m_unkf4 = 0;
    m_unkf8 = 0;
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
