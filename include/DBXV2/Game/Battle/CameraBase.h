#pragma once
#include "Eva/EmCamera.h"
#include "XG/Heap.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
class Mob;

// Declaration-only RTTI base. No lifetime body or original API is recovered.
class CameraBaseLayoutFixer {
public:
    virtual ~CameraBaseLayoutFixer();
};

// Minimum caller ABI prefix for CameraScouter. The 0x3a0 split expresses the
// observed offsets; it does not prove original CameraBase sizeof/field ownership.
// Uncalled vfNN slots are declaration-only order placeholders, not recovered API.
class CameraBase : public CameraBaseLayoutFixer {
public:
    CameraBase();
    virtual ~CameraBase();
    virtual void vf01();
    virtual void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3);
    virtual void vf03(unsigned __int64 arg1);
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22(const Eva::EmVector* arg1, const Eva::EmVector* arg2);
    virtual void vf23(const Eva::EmVector* arg);
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62(void* out, Mob* subject);
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();

    Eva::EmCamera* m_camera008;
    unsigned __int64 m_word010;
    unsigned char m_opaque018[0x18];
    unsigned __int64 m_word030; // Raw caller-ABI word; original type/ownership unknown.
    unsigned char m_opaque038[0x2d8];
    unsigned int m_word310;
    unsigned char m_opaque314[0x8c];
};
static_assert(offsetof(CameraBase, m_word030) == 0x30, "observed raw caller word");
static_assert(sizeof(CameraBase) == 0x3a0, "bounded ABI prefix view, not original sizeof proof");
}}}
