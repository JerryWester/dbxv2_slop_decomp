#pragma once
#include "XG/Api.h"
#include "Eva/EmSpriteHeader.h"

namespace XG {
namespace Eva {

class EmTextureContainer;

class XGCORE_API IEmSpriteNode {
public:
    IEmSpriteNode(const IEmSpriteNode& other);

    virtual void Uninstantiate() = 0;

    static IEmSpriteNode* Instantiate(const char* name, int line, const char* file,
                                      const EMS_HEADER* header, int node_index,
                                      EmTextureContainer* textures);
    static IEmSpriteNode* Instantiate(const char* name, int line, const char* file,
                                      const EMS_HEADER* header, const char* node_name,
                                      EmTextureContainer* textures);

protected:
    virtual ~IEmSpriteNode();
};

}  // namespace Eva
}  // namespace XG
