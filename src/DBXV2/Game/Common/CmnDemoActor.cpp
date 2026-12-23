#include "XG/Heap.h"
#include "Game/Common/CmnDemoActor.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"

namespace XG { namespace Game { namespace Common {
// Pointer-only owned objects: their concrete types and sizes stay unknown.
struct DemoActorOwnedView { virtual ~DemoActorOwnedView(); };
// The external Helper lifetime call is 0x140046b80 here; its folded map
// label names CSysMsgListenerList. No provider body read or map rename.

CmnDemoActor::CmnDemoActor(int slot)
    : m_chara28(nullptr), m_resource30(nullptr), m_unknown40(nullptr),
      m_ownership48(0), m_unknown50(nullptr), m_unknown58(0),
      m_avatar5c(0), m_unknown60(nullptr), m_unknownb8(nullptr) {
    m_slot20 = slot;
    m_unknown38 = -1;
    m_unknown3c = -1;
    for (unsigned int i = 0; i < 10; ++i) m_owned68[i] = nullptr;
}

void CmnDemoActor::sub_1402b3170() {
    if (m_ownership48 != 1) {
        if (m_chara28) m_chara28->vf169();
        if (m_chara28) {
            delete m_chara28;
            m_chara28 = nullptr;
        }
        if (m_resource30) m_resource30->Unload();
        if (m_resource30) {
            delete m_resource30;
            m_resource30 = nullptr;
        }
    }
    for (unsigned int i = 0; i < 10; ++i) {
        if (m_owned68[i]) {
            delete m_owned68[i];
            m_owned68[i] = nullptr;
        }
    }
    m_chara28 = nullptr;
    m_resource30 = nullptr;
    m_unknown60 = nullptr;
    if (m_avatar5c > 0) {
        AvatarDataManager::GetInstancePtr()->RemoveEntry(m_avatar5c);
        m_avatar5c = 0;
    }
}

} } }
