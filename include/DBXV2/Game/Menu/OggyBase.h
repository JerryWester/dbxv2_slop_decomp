#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include <list>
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
        void* unknown_slots00[36];
        std::uintptr_t (*lookup)(OggyUiPrefix* self, const char* name);
        void (*invoke)(OggyUiPrefix* self, const char* method, void* result,
                       int count, const OggyUiValuePrefix* arguments);
        void (*set_member)(OggyUiPrefix* self, std::uintptr_t member,
                           void* result, int count, const void* arguments);
    };
    const Interface* interface;
};

static_assert(offsetof(OggyUiValuePrefix, string) == 0x10, "borrowed string offset");
static_assert(offsetof(OggyUiValuePrefix, length) == 0x18, "borrowed length offset");
static_assert(offsetof(OggyUiPrefix::Interface, invoke) == 0x128, "observed UI slot37");
static_assert(offsetof(OggyUiPrefix::Interface, lookup) == 0x120, "observed UI slot36");
static_assert(offsetof(OggyUiPrefix::Interface, set_member) == 0x130, "observed UI slot38");

// GUESS: method names and opaque job argument type. Slot order and the
// observed pointer/integer/return ABIs follow the original 12-entry table.
class OggyBase {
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
    std::list<void*> m_list08;               // +0x008
    unsigned char m_common_oggy_pad18[0x28];
    OggyUiPrefix* m_ui40;                   // Borrowed dispatch view, +0x040.
    unsigned char m_common_oggy_pad48[0x168]; // Rest of required prefix.
};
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
