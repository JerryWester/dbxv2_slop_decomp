#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

struct EMS_HEADER;
class EmTextureContainer;
class IEmSpriteNode;

// The node trees of one EMS file, found by index or name. The slot order is
// the exported table's (0x18034f1b0); names are GUESSES.
class XGCORE_API IEmSpriteContainer {
public:
    IEmSpriteContainer(const IEmSpriteContainer& other);

    virtual void Uninstantiate() = 0;                                      // 0
    virtual void Reset() = 0;                                              // 1
    virtual IEmSpriteNode* FindNode(const char* name) = 0;                 // 2
    virtual const IEmSpriteNode* FindNodeConst(const char* name) const = 0;  // 3
    virtual IEmSpriteNode* GetNode(unsigned int index) = 0;                // 4
    virtual const IEmSpriteNode* GetNodeConst(unsigned int index) const = 0;  // 5
    virtual int GetNodeIndex(const char* name) const = 0;                  // 6
    virtual int GetNodeCount() = 0;                                        // 7: the root nodes only
    virtual int GetTotalNodeCount() const = 0;                             // 8
    virtual const EMS_HEADER* GetHeader() const = 0;                       // 9
    virtual void SetTextureContainer(EmTextureContainer* textures) = 0;    // 10

    static IEmSpriteContainer* Instantiate(const char* name, int line, const char* file, const EMS_HEADER* data,
                                           EmTextureContainer* textures);

protected:
    IEmSpriteContainer() {}
    virtual ~IEmSpriteContainer();  // 11
};

}  // namespace Eva
}  // namespace XG
