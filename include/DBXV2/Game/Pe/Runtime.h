#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Vfx {
class IVfxOwner;
}
namespace Pe {

class Resource;

// GUESS: field names, from the callers in Game/Battle.
struct EffectParam {
    int id;                 // 0x00
    Vfx::IVfxOwner* owner;  // 0x08
    int bone;               // 0x10
    Eva::EmVector position; // 0x20
    unsigned __int64 value30;
    unsigned int screen;    // 0x38 of the split screen
    int value3c;
};
static_assert(sizeof(EffectParam) == 0x40, "Pe::EffectParam size");

// Size 0x80. The name comes from the RTTI of its job functor. GUESS: names of
// the functions; the layout is not declared yet.
class Runtime {
public:
    explicit Runtime(Resource* resource);                      // 0x14079c7d0
    ~Runtime();                                                // 0x14079ca00
    void StopAll();                                            // 0x14079cb30
    void Stop(Vfx::IVfxOwner* owner);                          // 0x14079cb70
    void Stop(Vfx::IVfxOwner* owner, int id);                  // 0x14079cbf0
    void Detach(Vfx::IVfxOwner* owner);                        // 0x14079cd70
    void RegisterJobs(void* queue0, void* queue1, void* queue2);  // 0x14079cdf0
    void SetActive(int active);                                // 0x14079cfe0
    void Play(const EffectParam& param);                              // 0x14079d010
    void sub_14079d1d0();

private:
    unsigned char m_unk00[0x80];
};

}  // namespace Pe
}  // namespace Game
}  // namespace XG
