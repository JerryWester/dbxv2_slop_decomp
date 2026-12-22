#include "Eva/IEmSpriteContainer.h"
#include <string.h>
#include "Eva/EmSpriteHeader.h"
#include "Eva/EmSpriteNode.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

// The concrete container. GUESS: name (the class has no RTTI).
class EmSpriteContainer : public IEmSpriteContainer {
public:
    EmSpriteContainer() : m_header(nullptr), m_nodes(nullptr), m_root_count(0), m_node_count(0) {}

    void Uninstantiate();
    void Reset();
    IEmSpriteNode* FindNode(const char* name);
    const IEmSpriteNode* FindNodeConst(const char* name) const;
    IEmSpriteNode* GetNode(unsigned int index) { return m_nodes[index]; }
    const IEmSpriteNode* GetNodeConst(unsigned int index) const { return m_nodes[index]; }
    int GetNodeIndex(const char* name) const;
    int GetNodeCount() { return m_root_count; }
    int GetTotalNodeCount() const { return m_node_count; }
    const EMS_HEADER* GetHeader() const { return m_header; }
    void SetTextureContainer(EmTextureContainer* textures);

    int Initialize(const EMS_HEADER* header, EmTextureContainer* textures);

private:
    void finalize();
    // Enters a node and its children in the table by their index in the file.
    void addNode(IEmSpriteNode* node);

    const EMS_HEADER* m_header;   // 0x08
    IEmSpriteNode** m_nodes;      // 0x10: every node of the file; the roots come first
    unsigned int m_root_count;    // 0x18
    unsigned int m_node_count;    // 0x1c
};
static_assert(sizeof(EmSpriteContainer) == 0x20, "sprite container allocation");

IEmSpriteContainer* CreateSpriteContainer(const char* name, int line, const char* file, const EMS_HEADER* header,
                                          EmTextureContainer* textures);

IEmSpriteContainer::IEmSpriteContainer(const IEmSpriteContainer&) {}

IEmSpriteContainer::~IEmSpriteContainer() {}

IEmSpriteContainer* IEmSpriteContainer::Instantiate(const char* name, int line, const char* file,
                                                    const EMS_HEADER* data, EmTextureContainer* textures) {
    return CreateSpriteContainer(name, line, file, data, textures);
}

__declspec(noinline) IEmSpriteContainer* CreateSpriteContainer(const char* name, int line, const char* file,
                                                               const EMS_HEADER* header,
                                                               EmTextureContainer* textures) {
    EmSpriteContainer* container = XG_NEW_ALIGNED(16) EmSpriteContainer;
    if (container->Initialize(header, textures) < 0) {
        if (container) container->Uninstantiate();
        return nullptr;
    }
    return container;
}

void EmSpriteContainer::Uninstantiate() {
    finalize();
    delete this;
}

void EmSpriteContainer::Reset() {
    EnterCriticalSection(&g_sprite_lock);
    for (unsigned int i = 0; i < m_root_count; ++i) m_nodes[i]->Reset();
    LeaveCriticalSection(&g_sprite_lock);
}

IEmSpriteNode* EmSpriteContainer::FindNode(const char* name) {
    int index = FindSpriteNodeIndex(m_header, name);
    if (index == -1) return nullptr;
    return m_nodes[index];
}
const IEmSpriteNode* EmSpriteContainer::FindNodeConst(const char* name) const {
    int index = FindSpriteNodeIndex(m_header, name);
    if (index == -1) return nullptr;
    return m_nodes[index];
}

int EmSpriteContainer::GetNodeIndex(const char* name) const { return FindSpriteNodeIndex(m_header, name); }

void EmSpriteContainer::SetTextureContainer(EmTextureContainer* textures) {
    for (unsigned int i = 0; i < m_root_count; ++i) m_nodes[i]->SetTextureContainer(textures);
}

int EmSpriteContainer::Initialize(const EMS_HEADER* header, EmTextureContainer* textures) {
    m_header = header;
    m_root_count = header->root_count;
    m_node_count = header->node_count;
    m_nodes = XG_NEW_ALIGNED(16) IEmSpriteNode*[m_node_count];
    if (!m_nodes) return -6;
    memset(m_nodes, 0, sizeof(IEmSpriteNode*) * m_node_count);
    for (unsigned int i = 0; i < m_root_count; ++i) {
        IEmSpriteNode* node = CreateSpriteNode(m_header, i, textures);
        if (!node) return -4;
        addNode(node);
    }
    return 0;
}

void EmSpriteContainer::finalize() {
    for (unsigned int i = 0; i < m_root_count; ++i) {
        if (m_nodes[i]) {
            m_nodes[i]->Uninstantiate();
            m_nodes[i] = nullptr;
        }
    }
    if (m_nodes) {
        delete[] m_nodes;
        m_nodes = nullptr;
    }
    m_header = nullptr;
    m_root_count = 0;
    m_node_count = 0;
}

void EmSpriteContainer::addNode(IEmSpriteNode* node) {
    int index = static_cast<const EMS_NODE*>(node->GetRecord())->index;
    m_nodes[index] = node;
    for (IEmSpriteNode* child = node->GetChild(0); child; child = child->GetNext()) addNode(child);
}

// Finds a node record by its name.
int FindSpriteNodeIndex(const EMS_HEADER* header, const char* name) {
    const char* data = reinterpret_cast<const char*>(header);
    const unsigned int* offsets = reinterpret_cast<const unsigned int*>(data + header->name_offsets);
    for (int index = 0; index < header->node_count; ++index, ++offsets) {
        const EMS_NODE* record = reinterpret_cast<const EMS_NODE*>(data + *offsets);
        if (strncmp(name, record->name, sizeof(record->name)) == 0) return index;
    }
    return -1;
}

}  // namespace Eva
}  // namespace XG
