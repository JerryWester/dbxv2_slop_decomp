#include "Game/Menu/OggyBase.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include <cstring>

namespace {
// Non-owning ABI view: only the observed slot-25 release call is known.
struct OggyManagerABI;
struct OggyManagerVTableABI {
    void* unreviewed_slots[25];
    void (*release)(OggyManagerABI* manager, void* handle);
};
struct OggyManagerABI {
    const OggyManagerVTableABI* table;
};

// GUESS: view name. Only the busy query in slot 0 is observed.
struct FileHandleABI {
    struct Interface {
        int (*is_busy)(FileHandleABI* self);
    };
    const Interface* table;
};
}  // namespace

// Lazy instance accessor; concrete manager implementation is outside this TU.
extern "C" void* sub_140790710();

namespace XG {
namespace Game {
namespace Common {

// GUESS: name. sub_1402c6ea0 swaps the string with an empty one and frees the
// old buffer; its definition is not part of this unit.
void ClearString(std::string& value);

// The constructor inlines this body while dispatching vf04 virtually, and the
// derived classes call the out-of-line copy: an inline-defined virtual whose
// emitted COMDAT is referenced by the vtable. A separate inline helper is not
// expanded by /Ob1 here (tested), so the definition stays on vf03 itself.
inline void OggyBase::vf03() {
    vf04();
    m_unk48 = 0;
    m_unk4c = -1;
    m_unk50 = -1;
    for (unsigned int i = 0; m_slots160.size() > i; ++i) {
        m_slots160[i].pending = 0;
        m_slots160[i].type = 0;
        m_slots160[i].value.integer = 0;
    }
    m_flags54 = 0;
    m_unk68 = 1;
}

OggyBase::OggyBase(int file_count, int slot_count)
    : m_files20(file_count),
      m_ui40(nullptr),
      m_unk48(0),
      m_flags54(0),
      m_unk68(1),
      m_priority6c(0),
      m_unk70(0),
      m_unk134(0),
      m_unk178(1),
      m_unk1a0(0),
      m_file1a8(nullptr) {
    static_assert(offsetof(OggyBase, m_files20) == 0x20, "file table offset");
    static_assert(offsetof(OggyBase, m_ui40) == 0x40, "ui offset");
    static_assert(offsetof(OggyBase, m_view80) == 0x80, "view offset");
    static_assert(offsetof(OggyBase, m_slots160) == 0x160, "slot vector offset");
    static_assert(offsetof(OggyBase, m_name180) == 0x180, "name offset");
    // The body clears these with a fresh zero register, the memset expansion
    // signature; individual assignments reuse the initializer-list zero.
    std::memset(&m_unk130, 0, sizeof(m_unk130));
    std::memset(&m_unk138, 0, sizeof(m_unk138) + sizeof(m_unk140));
    std::memset(m_jobs58, 0, sizeof(m_jobs58));
    m_slots160.resize(slot_count);
    vf03();
}

OggyBase::~OggyBase() {
    if (m_ui40) {
        for (int i = 0; i < 2; ++i) {
            Job::HandlePrefix* job = m_jobs58[i];
            if (job) {
                job->Detach();
                m_list08.remove(job);
                m_jobs58[i] = nullptr;
            }
        }
        auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
        manager->table->release(manager, m_ui40);
        m_ui40 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files20);
    ClearString(m_name180);
    m_unk1a0 = 0;
    if (m_file1a8) {
        ReleaseFile(m_file1a8);
        m_file1a8 = nullptr;
    }
    m_unk148 = nullptr;
    m_unk150 = nullptr;
}

void OggyBase::vf04() {
    if (m_ui40) {
        for (int i = 0; i < 2; ++i) {
            Job::HandlePrefix* job = m_jobs58[i];
            if (job) {
                job->Detach();
                m_list08.remove(job);
                m_jobs58[i] = nullptr;
            }
        }
        auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
        manager->table->release(manager, m_ui40);
        m_ui40 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files20);
    ClearString(m_name180);
    m_unk1a0 = 0;
    if (m_file1a8) {
        ReleaseFile(m_file1a8);
        m_file1a8 = nullptr;
    }
    m_unk148 = nullptr;
    m_unk150 = nullptr;
}


int OggyBase::vf06() {
    auto* file = reinterpret_cast<FileHandleABI*>(m_file1a8);
    if (file && file->table->is_busy(file)) {
        return 1;
    }
    return Battle::AreCharacterFilesLoading(&m_files20);
}

void OggyBase::vf09(float) {
    if (Afx::IFramework::GetInstance()->vf15() && m_unk178 != 0) {
        return;
    }
    if (m_ui40) {
        FlushSlots();
        m_ui40->Advance();
    }
}

void OggyBase::vf10() {
    if (m_ui40) {
        FlushSlots();
        m_ui40->Display();
    }
}

void OggyBase::vf02(void* job_arg) {
    auto* job = static_cast<Job::HandlePrefix*>(job_arg);
    OggyBase* target = static_cast<OggyBase*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context =
        Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(m_priority6c);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    target->vf11(context);
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
}

void OggyBase::vf01(void* job_arg) {
    auto* job = static_cast<Job::HandlePrefix*>(job_arg);
    OggyBase* target = static_cast<OggyBase*>(job->GetTarget());
    if (target) {
        float delta = GetFrameDelta();
        target->vf09(delta);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
