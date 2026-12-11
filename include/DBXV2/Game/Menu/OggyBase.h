#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Helper.h"
#include <list>
#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {

// GUESS: borrowed UI ABI view names. Only the observed string argument and
// slot37 call are exposed; no complete middleware type or ownership model.
// Only one argument is observed; no argument-array stride is established.
struct OggyUiValuePrefix {
    int type;
    unsigned char opaque04[0x0c];
    const char* string;
    int length;
};
struct OggyUiPrefix {
    struct Interface {
        void* unknown_slot00;
        void (*advance)(OggyUiPrefix* self);   // slot1, Common::OggyBase::vf09
        void* unknown_slot02;
        void (*display)(OggyUiPrefix* self);   // slot3, Common::OggyBase::vf10
        void* unknown_slots04[32];
        std::uintptr_t (*lookup)(OggyUiPrefix* self, const char* name);
        void (*invoke)(OggyUiPrefix* self, const char* method, void* result,
                       int count, const OggyUiValuePrefix* arguments);
        void (*set_member)(OggyUiPrefix* self, std::uintptr_t member,
                           void* result, int count, const void* arguments);
    };
    const Interface* interface;
    void Advance() { interface->advance(this); }
    void Display() { interface->display(this); }
};

static_assert(offsetof(OggyUiValuePrefix, string) == 0x10, "borrowed string offset");
static_assert(offsetof(OggyUiValuePrefix, length) == 0x18, "borrowed length offset");
static_assert(offsetof(OggyUiPrefix::Interface, advance) == 0x08, "observed UI slot1");
static_assert(offsetof(OggyUiPrefix::Interface, display) == 0x18, "observed UI slot3");
static_assert(offsetof(OggyUiPrefix::Interface, invoke) == 0x128, "observed UI slot37");
static_assert(offsetof(OggyUiPrefix::Interface, lookup) == 0x120, "observed UI slot36");
static_assert(offsetof(OggyUiPrefix::Interface, set_member) == 0x130, "observed UI slot38");

// RTTI (vtable 0x140fa6090): the polymorphic layout-fixer base occupies +0x00
// and only restores its own table on destruction.
class OggyBaseLayoutFixer {
public:
    virtual ~OggyBaseLayoutFixer() {}
};

// RTTI places the nonpolymorphic Job::Helper base at +0x08. Job/Helper.h types
// that list as HandlePrefix*, while the OggyBase family stores and removes
// several job object types through m_list08. Until the two declarations are
// unified (that touches the derived TUs), this view mirrors the observed Helper
// prefix: inline list/state initialization and the out-of-line destructor,
// which is folded with ao::CSysMsgListenerList::~CSysMsgListenerList.
class OggyJobHelper {
public:
    OggyJobHelper() : m_state18(1) {}
    ~OggyJobHelper();
protected:
    std::list<void*> m_list08;  // +0x008
    int m_state18;              // +0x018
};

// GUESS: opaque member with its own table (ctor sub_140790770, dtor
// sub_140790800); only its 0xb0-byte footprint is used here.
class OggyView80 {
public:
    OggyView80();
    ~OggyView80();
private:
    void* m_table;
    unsigned char m_opaque08[0xa8];
};

// GUESS: name. Pending UI value slot flushed by sub_1402c86c0: type 5/6 carry
// strings, other types a 32-bit integer.
struct OggySlot {
    int pending;
    int type;
    union {
        const void* string;
        int integer;
    } value;
};

// GUESS: method names and opaque job argument type. Slot order and the
// observed pointer/integer/return ABIs follow the original 12-entry table.
class OggyBase : public OggyJobHelper, public OggyBaseLayoutFixer {
public:
    OggyBase(int file_count, int slot_count);
    virtual ~OggyBase();
    virtual void vf01(void* job);
    virtual void vf02(void* job);
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int vf06();
    virtual int vf07();
    virtual void vf08(int first, int second, int third);
    virtual void vf09(float elapsed);
    virtual void vf10();
    virtual void vf11(Eva::EmDrawContext* ctx);

protected:
    void FlushSlots();        // sub_1402c86c0, implementation external.
    // GUESS: submits the update job (m_jobs58[0]) to job queue `queue` when
    // none is pending; implementation external.
    void sub_1402c75d0(int queue);

    Battle::CharacterFileTable m_files20;    // +0x020
    OggyUiPrefix* m_ui40;                    // Borrowed dispatch view, +0x040.
    int m_unk48;                             // +0x048
    int m_unk4c;                             // +0x04c
    int m_unk50;                             // +0x050
    unsigned int m_flags54;                  // +0x054
    Job::HandlePrefix* m_jobs58[2];          // +0x058
    int m_unk68;                             // +0x068
    int m_priority6c;                        // +0x06c, draw priority user
    int m_unk70;                             // +0x070
    unsigned char m_pad74[0x0c];
    OggyView80 m_view80;                     // +0x080
    int m_unk130;                            // +0x130
    int m_unk134;                            // +0x134
    void* m_unk138;                          // +0x138
    void* m_unk140;                          // +0x140
    void* m_unk148;                          // +0x148
    void* m_unk150;                          // +0x150
    unsigned char m_pad158[0x08];
    std::vector<OggySlot> m_slots160;        // +0x160
    int m_unk178;                            // +0x178
    std::string m_name180;                   // +0x180
    int m_unk1a0;                            // +0x1a0
    Battle::CharacterFileHandle* m_file1a8;  // +0x1a8
};
static_assert(sizeof(OggyBase) == 0x1b0, "common oggy size");
}  // namespace Common

namespace Menu {
struct OggyEventPrefix;

// Adds slots 12..17 to the inherited common interface. Names and event type
// remain inferred; the rest of the object and original API are not recovered.
class OggyBase : public Common::OggyBase {
public:
    OggyBase(int file_count, int slot_count);
    ~OggyBase() override;
    void vf05() override;
    int vf07() override;
    void vf08(int first, int second, int third) override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    virtual void vf12();
    virtual void vf13();
    virtual void vf14(const OggyEventPrefix* event);
    virtual void vf15();
    virtual void vf16(const OggyEventPrefix* event);
    virtual void vf17(const OggyEventPrefix* event);

protected:
    bool m_unk1b0;                           // +0x1b0
    int m_unk1b4;                            // +0x1b4
    Battle::CharacterFileTable m_char_files; // +0x1b8
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG
