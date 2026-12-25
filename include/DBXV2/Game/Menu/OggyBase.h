#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Helper.h"
// No <string> here: it changes how cl expands std::wstring in every file that includes
// this header (docs/matching_idioms.md). <list> and <vector> bring the string classes.
#include <list>
#include <vector>
#include <cstddef>
#include <cstdint>

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Menu { struct OggyEventPrefix; }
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
// A type-4 numeric argument, observed in TextDrawMulti. Opaque scalar words
// preserve the shared payload offset without classifying the local as a /GS
// character buffer. TextDrawMulti also observes three arguments at 0x20 stride.
struct OggyUiNumberPrefix {
    int type;
    unsigned int opaque04;
    std::uintptr_t opaque08;
    union {
        double number;
        unsigned int word;  // tag3 scalar payload observed by text drawing
        const char* string;  // same tagged payload as the borrowed string view
        const wchar_t* wide_string;
    };
    int length;  // observed for the type-6 UTF-16 payload
    unsigned int opaque1c;
};
static_assert(offsetof(OggyUiNumberPrefix, number) == 0x10, "numeric UI payload offset");
static_assert(offsetof(OggyUiNumberPrefix, word) == 0x10, "tag3 scalar payload offset");
static_assert(offsetof(OggyUiNumberPrefix, length) == 0x18, "UTF-16 length offset");
static_assert(sizeof(OggyUiNumberPrefix) == 0x20, "observed UI argument stride");
// Borrowed callback: opaque player handle and client payload; void return is assumed.
using OggyUiDrawCallback = void (*)(void* player, void* payload);

struct OggyUiPrefix {
    struct Interface {
        void* unknown_slot00;
        void (*advance)(OggyUiPrefix* self);   // slot1, Common::OggyBase::vf09
        void* unknown_slot02;
        void (*display)(OggyUiPrefix* self);   // slot3, Common::OggyBase::vf10
        // slot4/slot5: Common::OggyBase::vf11 draws with the full view, or
        // with a region pair and optional rect.
        void (*draw)(OggyUiPrefix* self, Eva::EmDrawContext* ctx);
        void (*draw_region)(OggyUiPrefix* self, Eva::EmDrawContext* ctx,
                            OggyUiDrawCallback callback, void* payload,
                            void* region_a, void* region_b, int unknown6, int unknown7, const int* rect);
        void* unknown_slots06[3];
        int (*width)(OggyUiPrefix* self);      // slot9
        int (*height)(OggyUiPrefix* self);     // slot10
        void* unknown_slots11[3];
        void (*set_slot14)(OggyUiPrefix* self, float first, float second);
        void* unknown_slots15[2];
        void (*set_slot17)(OggyUiPrefix* self, float first, float second, float third, float fourth);
        void* unknown_slots18[2];
        // GUESS: forwards the two scalar arguments from Common::OggyBase.
        void (*set_slot20)(OggyUiPrefix* self, int first, int second);
        int (*query_slot21)(OggyUiPrefix* self);  // GUESS: observed cleanup query
        int (*query_slot22)(OggyUiPrefix* self);  // GUESS: observed 32-bit identifier
        void* unknown_slot23;
        // slots 24/25: QuestUI::Build starts the movie again with the value of slot 25 when
        // slot 24 is not zero.
        int (*query_slot24)(OggyUiPrefix* self);
        int (*get_slot25)(OggyUiPrefix* self);
        void* unknown_slot26;
        // slots 27..29 and 35: configured by Menu::OggyBase::vf08 after creation.
        void (*set_slot27)(OggyUiPrefix* self, void* value);
        void (*set_slot28)(OggyUiPrefix* self, void* value);
        void (*set_slot29)(OggyUiPrefix* self, int enable);
        void* unknown_slot30;
        void (*refresh_slot31)(OggyUiPrefix* self);  // GUESS: ItemList::vf09 after vf08
        // Message::TextDrawMulti forwards four scalar words under its Monitor.
        void (*set_slot32)(OggyUiPrefix* self, unsigned int first, unsigned int second,
                           unsigned int third, unsigned int fourth);
        void* unknown_slot33;
        // slot34: opaque handle compared with the drawing callback player.
        void* (*get_slot34)(OggyUiPrefix* self);
        void (*set_callback)(OggyUiPrefix* self,
                             void (*callback)(const Menu::OggyEventPrefix* event,
                                              void* second, void* context),
                             void* context);
        std::uintptr_t (*lookup)(OggyUiPrefix* self, const char* name);
        void (*invoke)(OggyUiPrefix* self, const char* method, void* result,
                       int count, const OggyUiValuePrefix* arguments);
        // Nonzero on success: StoreTitle::IsEnded (0x1405f21a0) tests it
        // before reading the result value.
        int (*set_member)(OggyUiPrefix* self, std::uintptr_t member,
                          void* result, int count, const void* arguments);
        void* unknown_slot39;
        // GUESS: name. LoadNormal clears its record of the view in the callback.
        void (*set_delete_callback)(OggyUiPrefix* self, void (*callback)(OggyUiPrefix* self));
    };
    const Interface* interface;
    void Advance() { interface->advance(this); }
    void Display() { interface->display(this); }
    void Draw(Eva::EmDrawContext* ctx) { interface->draw(this, ctx); }
    void DrawRegion(Eva::EmDrawContext* ctx, OggyUiDrawCallback callback, void* payload,
                    void* region_a, void* region_b,
                    int unknown6, int unknown7, const int* rect) {
        interface->draw_region(this, ctx, callback, payload, region_a, region_b, unknown6, unknown7, rect);
    }
    int Width() { return interface->width(this); }
    int Height() { return interface->height(this); }
};

static_assert(offsetof(OggyUiValuePrefix, string) == 0x10, "borrowed string offset");
static_assert(offsetof(OggyUiValuePrefix, length) == 0x18, "borrowed length offset");
static_assert(offsetof(OggyUiPrefix::Interface, advance) == 0x08, "observed UI slot1");
static_assert(offsetof(OggyUiPrefix::Interface, display) == 0x18, "observed UI slot3");
static_assert(offsetof(OggyUiPrefix::Interface, draw_region) == 0x28, "observed UI slot5");
static_assert(offsetof(OggyUiPrefix::Interface, width) == 0x48, "observed UI slot9");
static_assert(offsetof(OggyUiPrefix::Interface, set_slot14) == 0x70, "observed UI slot14");
static_assert(offsetof(OggyUiPrefix::Interface, set_slot17) == 0x88, "observed UI slot17");
static_assert(offsetof(OggyUiPrefix::Interface, set_slot20) == 0xa0, "observed UI slot20");
static_assert(offsetof(OggyUiPrefix::Interface, query_slot21) == 0xa8, "observed UI slot21");
static_assert(offsetof(OggyUiPrefix::Interface, query_slot22) == 0xb0, "observed UI slot22");
static_assert(offsetof(OggyUiPrefix::Interface, set_slot27) == 0xd8, "observed UI slot27");
static_assert(offsetof(OggyUiPrefix::Interface, refresh_slot31) == 0xf8, "observed UI slot31");
static_assert(offsetof(OggyUiPrefix::Interface, set_slot32) == 0x100, "observed UI slot32");
static_assert(offsetof(OggyUiPrefix::Interface, get_slot34) == 0x110, "observed UI slot34");
static_assert(offsetof(OggyUiPrefix::Interface, set_callback) == 0x118, "observed UI slot35");
static_assert(offsetof(OggyUiPrefix::Interface, invoke) == 0x128, "observed UI slot37");
static_assert(offsetof(OggyUiPrefix::Interface, lookup) == 0x120, "observed UI slot36");
static_assert(offsetof(OggyUiPrefix::Interface, set_member) == 0x130, "observed UI slot38");
static_assert(offsetof(OggyUiPrefix::Interface, set_delete_callback) == 0x140, "observed UI slot40");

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
    // As Job::Helper::RegisterJob; defined in Game/Common/OggyBaseJob.h.
    template <class T>
    Job::HandlePrefix* RegisterJob(Job::QueuePrefix* queue, T* receiver, void (T::*callback)(Job::HandlePrefix*),
                                   void* owner);
protected:
    template <class T>
    inline Job::HandlePrefix* RegisterJobImpl(Job::QueuePrefix* queue, T* receiver,
                                              void (T::*callback)(Job::HandlePrefix*), void* owner);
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
    virtual void vf01(Job::HandlePrefix* job);  // update job, see sub_1402c75d0
    virtual void vf02(Job::HandlePrefix* job);  // draw job, see SubmitDrawJob
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int vf06();
    virtual int vf07();
    // second/third are unsigned (-1 = none): with int parameters, callers that
    // also run an inline strlen share the 64-bit -1 constant (#709, #714).
    virtual void vf08(int first, unsigned int second, unsigned int third);
    virtual void vf09(float elapsed);
    virtual void vf10();
    virtual void vf11(Eva::EmDrawContext* ctx);

    // GUESS: names describe only the observed fields and borrowed addresses.
    int* GetRectangle();
    int HasStateMask(int mask);
    OggyView80* GetViewPrefix();
    void ClearStateFlags();
    void SetRectangleEnabled(int enabled);
    void SetControlWord70(int value);
    void SetFileIndices(int first, int second);
    // GUESS: name. Submits the draw job (m_jobs58[1], vf02) to job queue `queue`
    // when none is pending, with the draw priority. The callers use a declaration
    // of their own under the name sub_1402c7560.
    void SubmitDrawJob(int queue, int priority);  // 0x1402c7560
    // Copies four representation bytes; existing caller color types stay distinct.
    void SetColorWord(const void* value);

protected:
    // GUESS: behavior-derived names; these leave the source files intact.
    // GUESS: updates masked bits in the existing Common state word at +0x48.
    void SetStateMask(int mask, int enabled);       // 0x1402c83f0
    // GUESS: remove the tracked job through the existing external helper, then clear.
    void ClearJob1();                              // 0x1402c77b0
    void ClearJob0();                              // 0x1402c77e0
    void ReleaseUiMovie();                         // 0x1402c7810
    void SetUiSlot20(int first, int second);        // 0x1402c8420
    void FlushSlots();        // sub_1402c86c0: pending values and frame controls.
    // GUESS: submits the update job (m_jobs58[0], vf01) to job queue `queue`
    // when none is pending.
    void sub_1402c75d0(int queue);
    // Releases character files, clears the source name and releases the extra file.
    // Behavior-derived name: ReleaseSourceFiles. Keep this address-named entry
    // because OsqArchiveUI1/2/3 also call it (sub_1402c8200).
    void sub_1402c8200();

    // GUESS: name. Optionally transforms index-1 paths through the external
    // bounded helper, then sets this base's character-file entry.
    void SetSourceCharacterFile(int index, const char* path, int flags, int resolve);  // 0x1402c8040
    // GUESS: name. Path and load flags of the extra file.
    void SetExtraFile(const char* path, int flags, int resolve);  // 0x1402c8170
    // GUESS: names. Ignore indices outside the signed slot-count range.
    void SetIntegerSlotValue(int index, int value);             // 0x1402c82a0
    // Borrowed pointers; null normalization happens during FlushSlots().
    void SetStringSlotValue(int index, const char* value);      // 0x1402c82f0
    void SetWideStringSlotValue(int index, const wchar_t* value);  // 0x1402c8340

    Battle::CharacterFileTable m_files20;    // +0x020
    OggyUiPrefix* m_ui40;                    // Borrowed dispatch view, +0x040.
    int m_unk48;                             // +0x048
    // GUESS: names. The two character-file indices vf08 loads (-1 = none).
    struct FileIndexPair {
        void Reset() {
            first = -1;
            second = -1;
        }
        int first;
        int second;
    } m_index4c;                             // +0x04c
    unsigned int m_flags54;                  // +0x054
    Job::HandlePrefix* m_jobs58[2];          // +0x058
    int m_unk68;                             // +0x068
    int m_priority6c;                        // +0x06c, draw priority user
    int m_unk70;                             // +0x070
    unsigned char m_pad74[0x0c];
    OggyView80 m_view80;                     // +0x080
    int m_unk130;                            // +0x130
    int m_unk134;                            // +0x134, use m_rect138
    int m_rect138[4];                        // +0x138, x, y, width, height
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

// Adds slots 12..17 to the inherited common interface. Names and event type
// remain inferred; the rest of the object and original API are not recovered.
// The 16-byte alignment shows in the layout of the derived classes: ImageFull
// has this base at 0x50 behind a base of 0x48 bytes, and the members of classes
// derived from FlowBase start at 0x220 instead of 0x214. Its cause is unknown.
class __declspec(align(16)) OggyBase : public Common::OggyBase {
public:
    OggyBase(int file_count, int slot_count);
    ~OggyBase() override;
    void vf05() override;
    int vf07() override;
    void vf08(int first, unsigned int second, unsigned int third) override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    virtual void vf12();
    virtual void vf13(const OggyEventPrefix* event);
    virtual void vf14(const OggyEventPrefix* event);
    virtual void vf15(const OggyEventPrefix* event);
    virtual void vf16(const OggyEventPrefix* event);
    virtual void vf17(const OggyEventPrefix* event);

    // GUESS: names expose the observed flag bits and shared notification byte.
    int GetMenuFlag2();  // 0x14066d580
    int GetMenuFlag1();  // 0x14066d590
    int IsSuspended();  // 0x14066d5a0: m_flags1b4.suspended
    int GetMenuFlag3();  // 0x14066d570
    int GetMenuFlag6();  // 0x14066d5b0, set when a dialog is closed without a decision
    int GetMenuFlag4();  // 0x14066d5c0
    int IsUiSlot29Enabled();  // 0x14066d5d0: not m_flags1b4.bit5
    void ClearMenuFlags();  // 0x14066d7d0
    // GUESS: names. The texts of the message file, and one of them by name. With `lite` the
    // name with _LITE is tried first, with `pc` the one with -PC. A name that is not found
    // is returned as it is.
    const void* GetMessages();  // 0x14066d140, null while it loads
    const wchar_t* GetMessageText(const wchar_t* name, int pc, int lite);  // 0x14066d170
    int HasTranslatedTexts(int index);  // 0x14066d5e0, receiver unused
    // GUESS: names. Kept, the destructor leaves the count of open menus alone.
    void ClearKeepsCount();  // 0x14066ddd0: m_unk1b0 = false
    void SetKeepsCount();    // 0x14066dde0: m_unk1b0 = true
    int GetDialogNotification();  // 0x14066d130, receiver unused
    void SetDialogNotification(int value);  // 0x14066d820, stores the low byte

    friend void sub_14066d850(OggyBase* self, int enabled);
    friend void sub_14066dbd0(OggyBase* self);
    friend void sub_14066d890(OggyBase* self, int first, int second, int third);
    friend void sub_14066ce70(const OggyEventPrefix* event, void* second, void* context);

protected:
    // GUESS: behavior-derived name. Updates bits in the existing menu flag word.
    void SetMenuFlagMask(int mask, int enabled);  // 0x14066d830
    // GUESS: registers <path>_<text suffix>.msg in the secondary file table.
    void SetMessageSourceFile(const char* path, int flags);  // 0x14066d620

    bool m_unk1b0;                           // +0x1b0
    union {
        int m_unk1b4;                        // +0x1b4
        struct {
            unsigned int suspended : 1;      // skips vf09/vf11
            unsigned int bit1 : 1;
            unsigned int bit2 : 1;
            unsigned int bit3 : 1;
            unsigned int bit4 : 1;
            unsigned int bit5 : 1;           // disables UI slot 29 when set
            unsigned int bit6 : 1;
        } m_flags1b4;
    };
    Battle::CharacterFileTable m_char_files; // +0x1b8
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG
