#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/ShenronObserver.h"
#include "Game/Vfx/IVfxOwner.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {
class Skeleton;
}

namespace Game {
namespace Battle {

// Struct ('U' in MSVC RTTI) passed to ShenronSubject<ShenronErodeCommand>::Notify.
// GUESS: member names.
struct ShenronErodeCommand {
    explicit ShenronErodeCommand(int type = 0)
        : m_type00(type), m_id04(0), m_unk08(0), m_unk0c(0) {}

    int m_type00;   // +0x00 (0 = end, 1 = event)
    int m_id04;     // +0x04 (ShenronErode::GetType())
    int m_unk08;    // +0x08
    int m_unk0c;    // +0x0c
};
static_assert(sizeof(ShenronErodeCommand) == 0x10, "ShenronErodeCommand size");

// Forward declaration for ShenronErode::vf05 argument.
struct ShenronErodeArg {
    unsigned char m_pad00[0x0c];
    float m_unk0c;  // +0x0c
};

class ShenronErodeObject;

static_assert(sizeof(ShenronSubject<ShenronErodeCommand>) == 0x48, "ShenronSubject size");

// RTTI ShenronErodeSubject (vtable 0x140f97c88, base ShenronSubject<ShenronErodeCommand>, 0x48 bytes).
class ShenronErodeSubject : public ShenronSubject<ShenronErodeCommand> {
public:
    ShenronErodeSubject();  // 0x140250fb0
};
static_assert(sizeof(ShenronErodeSubject) == 0x48, "ShenronErodeSubject size");

// RTTI ShenronErode (vtable 0x140f98318, 8 slots, 0x18 bytes):
// abstract base class for Shenron erosion effects.
// GUESS: virtual slot names, getter names, and member names.
class ShenronErode {
public:
    ShenronErode(unsigned char type, int unk0c);  // 0x140250f50
    virtual ~ShenronErode();                      // 0x140251040 (deleting 0x140251080)

    virtual void vf01() {}                                                               // [1] +0x08 (0x14001f580)
    virtual void vf02(float dt) {}                                                       // [2] +0x10 (0x14001f580)
    virtual void vf03() {}                                                               // [3] +0x18 (0x14001f580)
    virtual void vf04(unsigned char mode) = 0;                                           // [4] +0x20 (_purecall)
    virtual void vf05(unsigned char mode, const ShenronErodeArg* arg2, void* arg3) = 0;  // [5] +0x28 (_purecall)
    virtual ShenronErodeObject* GetObject() const { return nullptr; }                    // [6] +0x30 (0x14001f590)
    virtual int vf07() const { return 0; }                                               // [7] +0x38 (0x14001f590)

    unsigned char GetType() const;                // 0x1402510e0
    ShenronErodeSubject* GetSubject() const;      // 0x1402510f0

protected:
    unsigned char m_type08;                       // +0x08
    int m_unk0c;                                  // +0x0c
    ShenronErodeSubject* m_subject10;             // +0x10
};
static_assert(sizeof(ShenronErode) == 0x18, "ShenronErode size");

// RTTI ShenronErodeObject (vtable 0x140f98388, 3 slots, 0x30 bytes):
// base class for erosion-affected objects (subclassed by ShenronErodeBreakObject).
// GUESS: virtual method and member names.
class ShenronErodeObject {
public:
    ShenronErodeObject();                         // 0x140251100
    virtual ~ShenronErodeObject();                // 0x140251130 (deleting 0x140251140)

    virtual Eva::Skeleton* GetSkeleton() const { return nullptr; }              // [1] +0x08 (0x14001f590)
    virtual Eva::EmMatrix GetMatrix() const { return Eva::EmMathConst::mIdentity; }  // [2] +0x10 (0x1401a6970)

protected:
    Eva::EmVector m_vec10;                        // +0x10 (init vW)
    Eva::EmVector m_vec20;                        // +0x20 (init vW)
};
static_assert(sizeof(ShenronErodeObject) == 0x30, "ShenronErodeObject size");

// RTTI ShenronErodeVfxOwner (vtable 0x140f983d0, base Vfx::IVfxOwner, 0x10 bytes):
// VFX owner delegating skeleton and transform queries to a ShenronErodeObject.
// Non-dtor overrides fold with shared VfxOwner methods at 0x1401a69c0..0x1401a7140.
// GUESS: member name.
class ShenronErodeVfxOwner : public Vfx::IVfxOwner {
public:
    explicit ShenronErodeVfxOwner(ShenronErodeObject* object);  // 0x140251180
    ~ShenronErodeVfxOwner() override {}                         // [5] deleting 0x1402511a0

    ShenronErodeObject* m_object08;               // +0x08
};
static_assert(sizeof(ShenronErodeVfxOwner) == 0x10, "ShenronErodeVfxOwner size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
