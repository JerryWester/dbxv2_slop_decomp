#include "Game/Event/EditCharacter.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

struct EditGlobalMgr1D0 {
    unsigned char m_pad00[0x38];
    void* m_unk38;
};

extern EditGlobalMgr1D0* g_1415681d0;
extern void* g_1415681f0;
extern void* g_141568230;

extern void sub_140363bf0(void* handle);
extern void sub_140668640(EditGlobalMgr1D0* mgr);
extern void sub_140669700(EditGlobalMgr1D0* mgr, float x, float y, float z);
extern void sub_140668700(EditGlobalMgr1D0* mgr);
extern void sub_140668790(EditGlobalMgr1D0* mgr);
extern void sub_1402c9b80(Common::Message::File* msg);
extern void sub_1404fe860();
extern int sub_140043140(void* mgr);
extern void sub_14017ab20(void* mgr, int val);
extern void sub_140364350(void* mgr, int flag);

EditCharacter::~EditCharacter() {
    if (m_unk68 != nullptr) {
        delete m_unk68;
        m_unk68 = nullptr;
    }
    if (m_unk58 != nullptr) {
        delete m_unk58;
        m_unk58 = nullptr;
    }
    if (m_unk50 != nullptr) {
        delete m_unk50;
        m_unk50 = nullptr;
    }
    if (m_unk38 != nullptr) {
        delete m_unk38;
        m_unk38 = nullptr;
    }
    if (m_unk78 != nullptr) {
        delete m_unk78;
        m_unk78 = nullptr;
    }
    if (m_unk80 != nullptr) {
        delete m_unk80;
        m_unk80 = nullptr;
    }
    if (m_unk40 != nullptr) {
        delete m_unk40;
        m_unk40 = nullptr;
    }
    if (m_unk48 != nullptr) {
        delete m_unk48;
        m_unk48 = nullptr;
    }
    sub_140363bf0(m_unk90);
    sub_140363bf0(m_unk98);
    EditGlobalMgr1D0* mgr = g_1415681d0;
    mgr->m_unk38 = nullptr;
    sub_140668640(mgr);
    sub_140669700(mgr, 0.0f, 0.0f, 0.0f);
    sub_140668700(mgr);
    sub_140668790(mgr);
    Battle::ReleaseCharacterFiles(&m_files);
    sub_1402c9b80(&m_msg_d8);
    sub_1402c9b80(&m_msg_e8);
    sub_1404fe860();
    void* mgr2 = g_141568230;
    if (sub_140043140(mgr2) != 0) {
        sub_14017ab20(mgr2, m_unka8);
    }
    sub_140364350(g_1415681f0, 0x20);
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
