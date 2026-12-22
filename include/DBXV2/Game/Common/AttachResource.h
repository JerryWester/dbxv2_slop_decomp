#pragma once
#include <bitset>
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class AnimationSequencer;
class Skeleton;
}  // namespace Eva
namespace DynToon {
class DynToonRUController;
class IDynToonLightSource;
}  // namespace DynToon

namespace Game {
namespace Common {

// How the toon shader draws a model. GUESS: names.
struct ToonFlags {
    void Set(int bit) { bits.set(bit); }

    std::bitset<32> bits;
    int m_unk04;
    int m_unk08;
};

// The material functors a resource keeps for its model. GUESS: names; only
// what Common::CharaAttach touches is known.
struct ToonLightFunctor {
    void* m_vtable;
    const DynToon::IDynToonLightSource* m_light;  // +0x08
    Eva::EmVector m_position;                     // +0x10
};
struct SubBufferFunctor {
    void* m_vtable;
    int m_value;  // +0x08
    int m_index;  // +0x0c, -1: none
};

class ModelResourceBase {
public:
    virtual ~ModelResourceBase();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual DynToon::DynToonRUController* GetController();  // [6] 0x14029df80
    virtual void SetToonFlags(const ToonFlags& flags);      // [7] 0x14029de70

    Eva::AnimationSequencer* GetSequencer();  // 0x14029df60
    const ToonFlags* GetToonFlags();          // 0x14029df70
    int GetUnknownDFA0();                     // 0x14029dfa0
    void* GetFunctor(int index);              // 0x14029dfb0
    int GetDefaultCluster();                  // 0x14029e010
    void ResetToonFlags();                    // 0x14029e370
};

// The resource of an attached model.
class AttachResource : public ModelResourceBase {
public:
    unsigned int GetFlags();                // 0x14029ae70
    const char* GetNodeName();              // 0x14029aeb0
    const void* GetPhysicsData();           // 0x14029aed0
    Eva::Skeleton* GetSkeleton();           // 0x14029aee0
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
