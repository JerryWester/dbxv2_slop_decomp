#include "Eva/IEmSpriteNode.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

extern "C" char* sub_18007d7d0(const char* name, int line, const char* file);
extern "C" IEmSpriteNode* sub_18007cf50(void* pool);
extern "C" int sub_18007c820(IEmSpriteNode* node, const EMS_HEADER* header, int node_index,
                             EmTextureContainer* textures);

IEmSpriteNode::IEmSpriteNode(const IEmSpriteNode&) {}

IEmSpriteNode::~IEmSpriteNode() {}

IEmSpriteNode* IEmSpriteNode::Instantiate(const char* name, int line, const char* file,
                                          const EMS_HEADER* header, int node_index,
                                          EmTextureContainer* textures) {
    char* sys = sub_18007d7d0(name, line, file);
    IEmSpriteNode* node = sub_18007cf50(sys + 0x60);
    if (!node) return nullptr;
    if (sub_18007c820(node, header, node_index, textures) < 0) {
        node->Uninstantiate();
        return nullptr;
    }
    return node;
}

IEmSpriteNode* IEmSpriteNode::Instantiate(const char* name, int line, const char* file,
                                          const EMS_HEADER* header, const char* node_name,
                                          EmTextureContainer* textures) {
    char* sys = sub_18007d7d0(name, line, file);
    IEmSpriteNode* node = sub_18007cf50(sys + 0x60);
    if (!node) return nullptr;
    int node_index = FindSpriteNodeIndex(header, node_name);
    if (sub_18007c820(node, header, node_index, textures) < 0) {
        node->Uninstantiate();
        return nullptr;
    }
    return node;
}

}  // namespace Eva
}  // namespace XG
