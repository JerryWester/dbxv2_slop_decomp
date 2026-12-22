#pragma once
#include "XG/Api.h"
#include "Eva/EmSprite.h"
#include "Eva/EmSpriteHeader.h"

namespace XG {
namespace Eva {

class EmTextureContainer;

// A tree of sprite actions. The slot order is the exported table's
// (0x18034f388); names are GUESSES, most of them after the slots IEmSpriteAction
// shares. The vfNN slots are not identified yet.
class XGCORE_API IEmSpriteNode {
public:
    typedef Sfix<SfixPolicy64> Fix;

    IEmSpriteNode(const IEmSpriteNode& other);

    virtual void Uninstantiate() = 0;                                 // 0
    virtual IEmSpriteNode* Clone() = 0;                               // 1
    virtual void Reset() = 0;                                         // 2
    virtual void Update() = 0;                                        // 3
    virtual void Draw(EmDrawContext* context) = 0;                    // 4
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void SetTechniqueByName(const char* name, int slot) = 0;  // 27
    virtual void SetTechnique(int technique, int slot) = 0;           // 28
    virtual void AddFrameFix(const Fix& frame) = 0;                   // 29
    virtual void AddFrameInt(int frame) = 0;                          // 30
    virtual void AddFramePer(float per) = 0;                          // 31
    virtual void AddFrameFloat(float frame) = 0;                      // 32
    virtual void SetFrameFix(const Fix& frame) = 0;                   // 33
    virtual void SetFrameInt(int frame) = 0;                          // 34
    virtual void SetFramePer(float per) = 0;                          // 35
    virtual void SetFrameFloat(float frame) = 0;                      // 36
    virtual void SetStepFix(const Fix& step) = 0;                     // 37
    virtual void SetStepInt(int step) = 0;                            // 38
    virtual void SetStepCount(int count) = 0;                         // 39
    virtual void SetStepFloat(float step) = 0;                        // 40
    virtual int IsFinished() const = 0;                               // 41
    virtual unsigned int GetFlag() const = 0;                         // 42
    virtual void SetFlag(unsigned int flag, int on) = 0;              // 43
    virtual void OnFlag(unsigned int flag) = 0;                       // 44
    virtual void OffFlag(unsigned int flag) = 0;                      // 45

    static IEmSpriteNode* Instantiate(const char* name, int line, const char* file,
                                      const EMS_HEADER* header, int node_index,
                                      EmTextureContainer* textures);
    static IEmSpriteNode* Instantiate(const char* name, int line, const char* file,
                                      const EMS_HEADER* header, const char* node_name,
                                      EmTextureContainer* textures);

protected:
    virtual ~IEmSpriteNode();  // 46
};

}  // namespace Eva
}  // namespace XG
