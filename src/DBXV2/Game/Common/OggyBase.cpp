#include "Game/Menu/OggyBase.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/OggyBaseJob.h"
#include "Eva/EmCanvas.h"
#include <cstring>
#include <cwchar>

// Windows SDK defines this token as a COM declaration macro.
#ifdef interface
#undef interface
#endif

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace {
// Non-owning ABI view: the observed movie creation (slots 23/24), release
// (slot 25) and device begin/end (slots 36/37) calls.
struct OggyManagerABI;
struct OggyManagerVTableABI {
    void* unreviewed_slots[23];
    XG::Game::Common::OggyUiPrefix* (*create)(OggyManagerABI* manager, const void* file0, unsigned int size0,
                                              const void* file1, unsigned int size1, void* data,
                                              unsigned int data_size);
    XG::Game::Common::OggyUiPrefix* (*create_ex)(OggyManagerABI* manager, const void* file0,
                                                 unsigned int size0, const void* file1, unsigned int size1,
                                                 void* data, unsigned int data_size, int second, int third);
    void (*release)(OggyManagerABI* manager, void* handle);
    void* unreviewed_slots26[10];
    void (*begin)(OggyManagerABI* manager, XG::GE::DeviceWin32Dx11* device);
    void (*end)(OggyManagerABI* manager, XG::GE::DeviceWin32Dx11* device);
};
struct OggyManagerABI {
    const OggyManagerVTableABI* table;
};

// GUESS: view name. Only the busy query in slot 0 is observed.
struct FileHandleABI {
    struct Interface {
        int (*is_busy)(FileHandleABI* self);
        int (*is_ready)(FileHandleABI* self);
        void* unreviewed_slots02[2];
        void* (*data)(FileHandleABI* self);
        void* unreviewed_slots05[2];
        unsigned int (*size)(FileHandleABI* self);
    };
    const Interface* table;
};
}  // namespace

// GUESS: language suffix identity follows existing clients; its body is external.
const char* sub_1402b9940();

// Free path helper, grouped here from its caller SetSourceCharacterFile.
// The original does not validate capacity or recheck space before appending.
extern "C" void sub_1402c7f60(const char* path, char* output, int capacity) {
    std::memset(output, 0, capacity);
    std::strncpy(output, path, capacity - 1);
    char* extension = std::strstr(output, ".iggytex");
    if (extension) {
        *extension = 0;
        std::strcat(extension, "_");
        std::strcat(extension, sub_1402b9940());
        std::strcat(extension, ".iggytex");
    }
}

// As above for a file of any kind: the suffix goes in front of the extension.
// GUESS: the function is only known from OggyBase::SetExtraFile.
extern "C" void sub_1402c7e50(const char* path, char* output, int capacity) {
    const unsigned int length = static_cast<unsigned int>(std::strlen(path));
    unsigned int dot = length;
    for (int i = length - 1; i >= 0; --i) {
        if (path[i] == '.') {
            dot = i;
            break;
        }
    }
    if (dot < length) {
        std::memset(output, 0, capacity);
        if (dot > 0) std::memcpy(output, path, dot);
        std::strcat(output, "_");
        std::strcat(output, sub_1402b9940());
        std::strcat(output, path + dot);
    } else {
        std::strncpy(output, path, capacity - 1);
    }
}

// Identity and arguments only (C581). Menu/Main.h names this address
// MenuListenerList::Remove(void*); the nominal Helper unification is separate.
extern "C" void sub_140153c00(void* helper, void* job);

// Lazy instance accessor; concrete manager implementation is outside this TU.
extern "C" void* sub_140790710();
// GUESS: draws the movie into a canvas; implementation external.
extern "C" void sub_1407914b0(XG::Eva::EmDrawContext* ctx, XG::Game::Common::OggyUiPrefix* ui,
                              XG::Eva::EmCanvas* canvas, const int* rect, int unknown,
                              XG::Game::Common::OggyView80* view);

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
    m_index4c.Reset();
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
    std::memset(m_rect138, 0, sizeof(m_rect138));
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

void OggyBase::SetStateMask(int mask, int enabled) {
    static_assert(offsetof(OggyBase, m_unk48) == 0x48, "Common state word offset");
    static_assert(sizeof(m_unk48) == 4, "Common state word width");
    int state = m_unk48;
    if (enabled) {
        m_unk48 = state | mask;
    } else {
        m_unk48 = state & ~mask;
    }
}

int* OggyBase::GetRectangle() {
    static_assert(offsetof(OggyBase, m_rect138) == 0x138, "Observed rectangle offset");
    return m_rect138;
}

int OggyBase::HasStateMask(int mask) {
    static_assert(offsetof(OggyBase, m_unk48) == 0x48, "Observed Common state word");
    return (m_unk48 & mask) != 0;
}

OggyView80* OggyBase::GetViewPrefix() {
    static_assert(offsetof(OggyBase, m_view80) == 0x80, "Observed embedded view offset");
    return &m_view80;
}

void OggyBase::ClearStateFlags() {
    m_unk48 = 0;
}

void OggyBase::SetRectangleEnabled(int enabled) {
    static_assert(offsetof(OggyBase, m_unk134) == 0x134, "Observed rectangle flag offset");
    m_unk134 = enabled;
}

void OggyBase::SetControlWord70(int value) {
    static_assert(offsetof(OggyBase, m_unk70) == 0x70, "Observed control word offset");
    m_unk70 = value;
}

void OggyBase::SetFileIndices(int first, int second) {
    static_assert(offsetof(OggyBase, m_index4c) == 0x4c, "Observed file indices offset");
    static_assert(sizeof(m_index4c) == 8, "Observed pair of file indices");
    m_index4c.first = first;
    m_index4c.second = second;
}

void OggyBase::SetColorWord(const void* value) {
    static_assert(offsetof(OggyBase, m_unk130) == 0x130, "Observed color word offset");
    static_assert(sizeof(m_unk130) == 4, "Observed color copy width");
    std::memcpy(&m_unk130, value, sizeof(m_unk130));
}

void OggyBase::ClearJob1() {
    Job::HandlePrefix* job = m_jobs58[1];
    if (job) {
        sub_140153c00(static_cast<OggyJobHelper*>(this), job);
        m_jobs58[1] = nullptr;
    }
}

void OggyBase::ClearJob0() {
    Job::HandlePrefix* job = m_jobs58[0];
    if (job) {
        sub_140153c00(static_cast<OggyJobHelper*>(this), job);
        m_jobs58[0] = nullptr;
    }
}

void OggyBase::ReleaseUiMovie() {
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
}

void OggyBase::SetUiSlot20(int first, int second) {
    if (m_ui40) {
        m_ui40->interface->set_slot20(m_ui40, first, second);
    }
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


void OggyBase::vf05() {
    Battle::RequestCharacterFiles(&m_files20);
    if (m_file1a8) {
        ReleaseFile(m_file1a8);
        m_file1a8 = nullptr;
    }
    if (m_name180.size() > 0) {
        m_file1a8 = RequestFile(m_name180.c_str(), m_unk1a0, 0x80);
    }
}

int OggyBase::vf07() {
    auto* file = reinterpret_cast<FileHandleABI*>(m_file1a8);
    if (file && !file->table->is_ready(file)) {
        return 0;
    }
    return Battle::AreCharacterFilesReady(&m_files20);
}

void OggyBase::vf08(int first, unsigned int second, unsigned int third) {
    if (m_ui40) {
        return;
    }
    int index = m_index4c.first;
    if (index < 0) {
        return;
    }
    const void* file0 = Battle::GetLoadedCharacterFile(&m_files20, index);
    if (!file0) {
        return;
    }
    unsigned int size0 = Battle::GetLoadedCharacterFileSize(&m_files20, index);
    int index1 = m_index4c.second;
    const void* file1 = nullptr;
    unsigned int size1 = 0;
    if (index1 >= 0) {
        file1 = Battle::GetLoadedCharacterFile(&m_files20, index1);
        if (file1) {
            size1 = Battle::GetLoadedCharacterFileSize(&m_files20, index1);
        }
    }
    auto* file = reinterpret_cast<FileHandleABI*>(m_file1a8);
    void* data = nullptr;
    unsigned int data_size = 0;
    if (file) {
        data = file->table->data(file);
        if (data) {
            data_size = reinterpret_cast<FileHandleABI*>(m_file1a8)->table->size(
                reinterpret_cast<FileHandleABI*>(m_file1a8));
        }
    }
    auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
    if (second == -1 && third == -1) {
        m_ui40 = manager->table->create(manager, file0, size0, file1, size1, data, data_size);
    } else {
        m_ui40 = manager->table->create_ex(manager, file0, size0, file1, size1, data, data_size, second, third);
    }
    if (first) {
        sub_1402c8200();
    }
}

void OggyBase::vf11(Eva::EmDrawContext* ctx) {
    if (!m_ui40) {
        return;
    }
    if (m_unk70) {
        int rect[4];
        if (m_unk134) {
            std::memcpy(rect, m_rect138, sizeof(rect));
        } else {
            rect[0] = 0;
            rect[1] = 0;
            rect[2] = m_ui40->Width();
            rect[3] = m_ui40->Height();
        }
        sub_1407914b0(ctx, m_ui40,
                      Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(
                          GameRenderPass::GetInstancePtr()->GetTextureHandle(static_cast<CanvasId>(14))),
                      rect, m_unk130, &m_view80);
    } else {
        auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
        manager->table->begin(manager, ctx->GetGeDevice());
        if (m_unk134) {
            m_ui40->DrawRegion(ctx, 0, 0, m_unk148, m_unk150, 0, 0, m_rect138);
        } else if (!m_unk148 && !m_unk150) {
            m_ui40->Draw(ctx);
        } else {
            m_ui40->DrawRegion(ctx, 0, 0, m_unk148, m_unk150, 0, 0, nullptr);
        }
        manager->table->end(manager, ctx->GetGeDevice());
    }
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

void OggyBase::vf02(Job::HandlePrefix* job) {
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

void OggyBase::SubmitDrawJob(int queue, int priority) {
    if (m_jobs58[1]) return;
    m_jobs58[1] = RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(queue)), this,
        &OggyBase::vf02, this);
    m_priority6c = priority;
}

void OggyBase::sub_1402c75d0(int queue) {
    if (m_jobs58[0]) return;
    m_jobs58[0] = RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(queue)), this,
        &OggyBase::vf01, this);
}

void OggyBase::vf01(Job::HandlePrefix* job) {
    OggyBase* target = static_cast<OggyBase*>(job->GetTarget());
    if (target) {
        float delta = GetFrameDelta();
        target->vf09(delta);
    }
}


void OggyBase::SetSourceCharacterFile(int index, const char* path, int flags, int resolve) {
    char resolved_path[0x104];
    if (index == 1 && resolve) {
        sub_1402c7f60(path, resolved_path, sizeof(resolved_path));
        path = resolved_path;
    }
    Battle::SetCharacterFile(&m_files20, index, path, flags, 0x80);
}

void OggyBase::SetExtraFile(const char* path, int flags, int resolve) {
    char resolved_path[0x104];
    if (resolve) {
        sub_1402c7e50(path, resolved_path, sizeof(resolved_path));
        path = resolved_path;
    }
    ClearString(m_name180);
    m_name180 = path;
    m_unk1a0 = flags;
}

void OggyBase::sub_1402c8200() {
    Battle::ReleaseCharacterFiles(&m_files20);
    ClearString(m_name180);
    m_unk1a0 = 0;
    if (m_file1a8) {
        ReleaseFile(m_file1a8);
        m_file1a8 = nullptr;
    }
}

void OggyBase::FlushSlots() {
    if (!m_ui40) {
        return;
    }
    if (m_flags54 & 1) {
        OggyUiNumberPrefix arguments[2];
        for (unsigned int i = 0; m_slots160.size() > i; ++i) {
            OggySlot& slot = m_slots160[i];
            if (slot.pending) {
                arguments[0].type = 4;
                arguments[0].number = static_cast<double>(i);
                if (slot.type == 6) {
                    arguments[1].type = 6;
                    if (!slot.value.string) {
                        slot.value.string = L"";
                    }
                    arguments[1].wide_string = static_cast<const wchar_t*>(slot.value.string);
                    arguments[1].length = static_cast<int>(std::wcslen(static_cast<const wchar_t*>(slot.value.string)));
                } else if (slot.type == 5) {
                    arguments[1].type = 5;
                    if (!slot.value.string) {
                        slot.value.string = "";
                    }
                    arguments[1].string = static_cast<const char*>(slot.value.string);
                    arguments[1].length = static_cast<int>(std::strlen(static_cast<const char*>(slot.value.string)));
                } else {
                    arguments[1].type = 4;
                    arguments[1].number = static_cast<double>(slot.value.integer);
                }
                m_ui40->interface->invoke(m_ui40, "SetUserData", nullptr, 2,
                    reinterpret_cast<const OggyUiValuePrefix*>(arguments));
                slot.pending = 0;
            }
        }
        m_flags54 &= ~1u;
    }
    if (m_flags54 & 2) {
        OggyUiNumberPrefix argument;
        argument.type = 4;
        argument.number = static_cast<double>(m_unk68);
        m_ui40->interface->invoke(m_ui40, "GotoAndPlayFrame", nullptr, 1,
            reinterpret_cast<const OggyUiValuePrefix*>(&argument));
        m_flags54 &= ~2u;
    } else if (m_flags54 & 4) {
        OggyUiNumberPrefix argument;
        argument.type = 4;
        argument.number = static_cast<double>(m_unk68);
        m_ui40->interface->invoke(m_ui40, "GotoAndStopFrame", nullptr, 1,
            reinterpret_cast<const OggyUiValuePrefix*>(&argument));
        m_flags54 &= ~4u;
    }
}


void OggyBase::SetIntegerSlotValue(int index, int value) {
    if (index >= 0 && index < static_cast<int>(m_slots160.size())) {
        m_slots160[index].value.integer = value;
        m_slots160[index].type = 4;
        m_slots160[index].pending = 1;
        m_flags54 |= 1;
    }
}

void OggyBase::SetStringSlotValue(int index, const char* value) {
    if (index >= 0 && index < static_cast<int>(m_slots160.size())) {
        m_slots160[index].value.string = value;
        m_slots160[index].type = 5;
        m_slots160[index].pending = 1;
        m_flags54 |= 1;
    }
}

void OggyBase::SetWideStringSlotValue(int index, const wchar_t* value) {
    if (index >= 0 && index < static_cast<int>(m_slots160.size())) {
        m_slots160[index].value.string = value;
        m_slots160[index].type = 6;
        m_slots160[index].pending = 1;
        m_flags54 |= 1;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
