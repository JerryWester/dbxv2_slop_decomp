#pragma once
#include "render_pass_x64/XG/SingletonObj.h"
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG { namespace Game {
namespace Vfx { class IVfxOwner; }
namespace Demo {
struct FileHeader;

// The effects of a cutscene, a member of its player. It creates the effect
// manager if there is none and loads what the file asks for.
// GUESS: class, method and member names; there is no RTTI.
class Effects {
public:
    Effects();   // 0x1403892b0
    ~Effects();  // 0x140389420

    void Load(const FileHeader* file);  // 0x1403895b0
    void Release();                     // 0x1403899d0
    int IsReady();                      // 0x140389570
    std::string GetName();              // 0x1403894d0

    void StopOwner(Vfx::IVfxOwner* owner, unsigned int mask, int mode);  // 0x140389490
    void ResetOwner(Vfx::IVfxOwner* owner);                              // 0x1403894b0

private:
    static const unsigned int kExtras = 4;

    void Clear();
    void CreateManager();

    int m_loaded;
    int m_stage;
    int m_extras[kExtras];
    std::string m_name;               // +0x18
    SingletonObjList* m_singletons;  // +0x38, the effect manager if it was created here
};
static_assert(sizeof(Effects) == 0x40, "last member is at +0x38");
}}}
