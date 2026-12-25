#include <algorithm>
#include <vector>
#include "Eva/EmVertexDeclaration.h"
#include "Eva/EmDrawContext.h"

// Called in retail, not expanded.
extern template std::vector<XG::Eva::EmInstancedVertexElement>::vector(
    const std::vector<XG::Eva::EmInstancedVertexElement>&);
extern template void std::vector<XG::Eva::EmVertexElement>::_Reserve(std::size_t);
extern template void std::vector<int>::_Reallocate(std::size_t);

namespace XG {
namespace GE {
// Builds the platform input layout from the element list (sub_180101990).
ErrorCode CreatePlatformInputLayout(const Eva::EmVertexElement* elements, unsigned int count, void** platform);
}  // namespace GE

namespace Eva {

enum EmResult : int {};

enum {
    CMD_SET_INPUT_LAYOUT = 0x2a,
    USAGE_INSTDATA = 9,
};

// The semantic each EmVertexDeclUsage stands for (dat_180113c08).
extern const int g_vertex_decl_usages[];

// Per-instance data types: the DXGI format of one register, its size and how
// many registers the type takes (dat_180113b50). GUESS: names.
struct EmInstancedFormat {
    int format;          // 0x00
    unsigned int size;   // 0x04
    unsigned int count;  // 0x08
};
extern const EmInstancedFormat g_instanced_formats[];

namespace {

template <class T>
inline void releaseResource(T*& member) {
    T* resource = member;
    if (resource) {
        long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&resource->m_ref));
        if (count == 0)
            GE::ResourceManager::GetInstancePtr()->Release(resource);
        member = nullptr;
    }
}

// DeviceBase::SetInputLayout, inlined. The two calls of ApplyVertexDeclaration
// are merged into one again by the compiler.
inline void setInputLayout(GE::DeviceBase* device, GE::InputLayout* layout) {
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_SET_INPUT_LAYOUT << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

__forceinline void createInputLayout(const EmVertexElement* elements, unsigned int count, GE::InputLayout** out) {
    GE::InputLayout* layout = XG_NEW_ALIGNED(16) GE::InputLayout;
    if (layout) {
        GE::CreatePlatformInputLayout(elements, count, &layout->m_platform);
        GE::ResourceManager::GetInstancePtr()->Add(layout);
        *out = layout;
    }
}

// Releases the instanced layouts. GUESS: LTCG inlined
// DestroyInstancedVertexDeclarations only into the container's version.
__forceinline void destroyInstancedLayouts(EmVertexDeclaration* decl) {
    for (std::vector<GE::InputLayout*>::iterator it = decl->m_instanced.begin(); it != decl->m_instanced.end(); ++it) {
        GE::InputLayout* layout = *it;
        long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&layout->m_ref));
        if (count == 0)
            GE::ResourceManager::GetInstancePtr()->Release(layout);
    }
    decl->m_instanced.clear();
}

}  // namespace

// Expands the design's elements into INSTDATA registers (sub_1800b74e0).
__declspec(noinline) void expandInstancedElements(const EmInstancedVertexDeclDesign& design,
                                                  std::vector<EmVertexElement>& out) {
    EmVertexElement element;
    element.usage = USAGE_INSTDATA;
    element.index = 0;
    unsigned int offset = 0;
    std::vector<EmInstancedVertexElement> elements = design.elements;
    for (const EmInstancedVertexElement& instanced : elements) {
        const EmInstancedFormat& format = g_instanced_formats[(int)instanced.usage];
        element.slot = instanced.instanced;
        element.format = format.format;
        for (unsigned int i = 0; i < format.count; ++i) {
            element.offset = offset;
            out.emplace_back(element);
            offset += format.size;
        }
    }
}

// Builds one instanced input layout: the declaration's own elements followed
// by the design's per-instance registers (sub_1800b70e0).
__declspec(noinline) EmResult buildInstancedLayout(const EmVsDeclId& type, const EmInstancedVertexDeclDesign& design,
                                                   GE::InputLayout** out) {
    EmResult result = (EmResult)0;
    std::vector<EmVertexElement> instanced;
    expandInstancedElements(design, instanced);
    const EmVertexElementList& list = g_vertex_element_lists[type];
    size_t instanced_count = instanced.size();
    size_t total = list.count + instanced_count;
    EmVertexElement* elements = XG_NEW_ALIGNED(16) EmVertexElement[total];
    if (!elements) {
        result = (EmResult)-6;
    } else {
        std::vector<int> usages;
        usages.reserve(total);
        for (unsigned int i = 0; i < list.count; ++i) {
            elements[i] = list.elements[i];
            usages.emplace_back(list.elements[i].usage);
        }
        for (unsigned int i = 0; i < instanced_count; ++i) {
            EmVertexElement& element = elements[list.count + i];
            element = instanced[i];
            element.index = (unsigned int)std::count(usages.begin(), usages.end(), element.usage);
            usages.emplace_back(element.usage);
        }
        createInputLayout(elements, (unsigned int)total, out);
        delete[] elements;
    }
    return result;
}

// EmVertexDeclaration ---------------------------------------------------------

EmVertexDeclaration::EmVertexDeclaration(void*) : m_layout(nullptr), m_format(0), m_type(0) {}

EmVertexDeclaration::~EmVertexDeclaration() {}

EmVertexDeclaration* EmVertexDeclaration::Instantiate(const char* file, int line, const char* name, void*) {
    return new (XG::g_heap.Alloc(sizeof(EmVertexDeclaration), 16, file, line, name)) EmVertexDeclaration(nullptr);
}

EmResult EmVertexDeclaration::Create(EmVsDeclId id) {
    const EmVertexElementList& list = g_vertex_element_lists[id];
    createInputLayout(list.elements, list.count, &m_layout);
    m_format = list.vtx_flag;
    m_type = id;
    return (EmResult)0;
}

__declspec(noinline) EmResult EmVertexDeclaration::BuildInstancedVertexDeclarations(
    const std::vector<EmInstancedVertexDeclDesign>& designs) {
    if (designs.size() == 0) return (EmResult)-4;
    if (m_instanced.size() != 0) return (EmResult)-3;
    m_instanced.reserve(designs.size());
    for (unsigned int i = 0; i < designs.size(); ++i) {
        GE::InputLayout* layout = nullptr;
        EmResult result = buildInstancedLayout(reinterpret_cast<const EmVsDeclId&>(m_type), designs[i], &layout);
        if (result) {
            DestroyInstancedVertexDeclarations();
            return result;
        }
        m_instanced.push_back(layout);
    }
    return (EmResult)0;
}

__declspec(noinline) void EmVertexDeclaration::DestroyInstancedVertexDeclarations() {
    destroyInstancedLayouts(this);
}

void EmVertexDeclaration::Release() {
    DestroyInstancedVertexDeclarations();
    releaseResource(m_layout);
}

void EmVertexDeclaration::ApplyVertexDeclaration(EmDrawContext* context, int instance) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (instance == -1) {
        setInputLayout(device, m_layout);
    } else if (instance >= 0 && (size_t)instance < m_instanced.size()) {
        setInputLayout(device, m_instanced[instance]);
    }
}

unsigned short EmVertexDeclaration::GetOffset(EmVertexDeclUsage usage) const {
    const EmVertexElementList& list = g_vertex_element_lists[m_type];
    for (unsigned int i = 0; i < list.count - 1; ++i)
        if (list.elements[i].usage == g_vertex_decl_usages[usage]) return list.elements[i].offset;
    return 0xffff;
}

unsigned int EmVertexDeclaration::GetVtxFlag() const { return m_format; }

// EmVsDeclContainer -----------------------------------------------------------

EmVsDeclContainer::EmVsDeclContainer() : m_instancing_open(0) {}

EmVsDeclContainer::~EmVsDeclContainer() {}

EmVsDeclContainer* EmVsDeclContainer::GetInstance() {
    static EmVsDeclContainer s_instance;
    return &s_instance;
}

EmVsDeclContainer* EmVsDeclContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmVsDeclContainer::Initialize() {
    m_decls.Reserve(76);
    for (int i = 0; i < 76; ++i) {
        EmVertexDeclaration* decl =
            new (XG::g_heap.Alloc(sizeof(EmVertexDeclaration), 16, nullptr, -1, nullptr)) EmVertexDeclaration(nullptr);
        if (decl->Create((EmVsDeclId)i)) {
            decl->Release();
            decl->Uninstantiate();
            return;
        }
        m_decls.Add(decl);
    }
    m_instancing_open = 1;
}

void EmVsDeclContainer::Finalize() {
    for (unsigned int i = 0; i < m_decls.m_count; ++i) {
        m_decls[i]->Release();
        if (m_decls[i]) {
            m_decls[i]->Uninstantiate();
            m_decls[i] = nullptr;
        }
    }
    m_decls.m_count = 0;
    m_decls.Reserve(1);
}

EmResult EmVsDeclContainer::BuildInstancedVertexDeclarations(
    const std::vector<EmInstancedVertexDeclDesign>& designs) {
    if (!m_instancing_open) return (EmResult)-3;
    if (!&designs) return (EmResult)-4;
    unsigned int count = m_decls.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        EmResult result = m_decls[i]->BuildInstancedVertexDeclarations(designs);
        if (result) {
            DestroyInstancedVertexDeclarations();
            return result;
        }
    }
    m_instancing_open = 0;
    return (EmResult)0;
}

void EmVsDeclContainer::DestroyInstancedVertexDeclarations() {
    m_instancing_open = 1;
    for (unsigned int i = 0; i < m_decls.m_count; ++i) destroyInstancedLayouts(m_decls[i]);
}

void EmVsDeclContainer::ApplyVertexDeclaration(EmDrawContext* context, int index, int instance) {
    m_decls[(unsigned int)index]->ApplyVertexDeclaration(context, instance);
}

const EmVertexDeclaration* EmVsDeclContainer::GetVertexDeclaration(int index) const {
    return m_decls[(unsigned int)index];
}


unsigned int EmVsDeclContainer::GetVtxFlag(int index) const { return m_decls[(unsigned int)index]->m_format; }

}  // namespace Eva
}  // namespace XG
