#pragma once
#include "XG/Api.h"
#include "Eva/EmSprite.h"
#include "Eva/EmSpriteHeader.h"

namespace XG {
namespace Eva {

class EmTextureContainer;
class IEmSpriteAction;

// A tree of sprite actions. The slot order is the exported table's
// (0x18034f388); names are GUESSES, most of them after the slots IEmSpriteAction
// shares.
class XGCORE_API IEmSpriteNode {
public:
    typedef Sfix<SfixPolicy64> Fix;

    IEmSpriteNode(const IEmSpriteNode& other);

    virtual void Uninstantiate() = 0;                                 // 0
    virtual IEmSpriteNode* Clone() = 0;                               // 1
    virtual void Reset() = 0;                                         // 2
    virtual void Update() = 0;                                        // 3
    virtual void Draw(EmDrawContext* context) = 0;                    // 4
    virtual void SetUserData(int value, void* pointer) = 0;           // 5
    virtual int GetUserValue() const = 0;                             // 6
    virtual void* GetUserPointer() const = 0;                         // 7
    virtual int GetChildCount() const = 0;                            // 8
    virtual IEmSpriteNode* GetChild(unsigned int index) = 0;          // 9
    virtual const IEmSpriteNode* GetChildConst(unsigned int index) const = 0; // 10
    virtual IEmSpriteNode* GetChildByName(const char* name) = 0;      // 11
    virtual const IEmSpriteNode* GetChildByNameConst(const char* name) const = 0; // 12
    virtual IEmSpriteNode* Find(const char* name) = 0;                // 13
    virtual const IEmSpriteNode* FindConst(const char* name) const = 0; // 14
    virtual IEmSpriteNode* GetNext() = 0;                             // 15
    virtual const IEmSpriteNode* GetNextConst() const = 0;            // 16
    virtual IEmSpriteNode* GetParent() = 0;                           // 17
    virtual const IEmSpriteNode* GetParentConst() const = 0;          // 18
    virtual IEmSpriteAction* GetAction() = 0;                         // 19
    virtual const IEmSpriteAction* GetActionConst() const = 0;        // 20
    virtual EmSpriteAccum* GetAccum() = 0;                            // 21
    virtual const EmSpriteAccum* GetAccumConst() const = 0;           // 22
    virtual const char* GetName() const = 0;                          // 23
    virtual const EMS_HEADER* GetHeader() const = 0;                  // 24
    virtual const void* GetRecord() const = 0;                        // 25
    virtual void SetTextureContainer(EmTextureContainer* textures) = 0; // 26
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
    IEmSpriteNode() {}
    virtual ~IEmSpriteNode();  // 46
};

}  // namespace Eva
}  // namespace XG
