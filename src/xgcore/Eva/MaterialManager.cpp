#include "Eva/MaterialManager.h"
#include "Eva/Animation.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmMotion.h"
#include "Eva/MotionNodeHead.h"
#include "Eva/NodeMapManager.h"
#include "XG/Heap.h"

#include <cstdint>
#include <cstring>
#include <new>

struct MaterialManagerStorage {
    std::size_t bytes;
};

inline void* operator new(std::size_t, MaterialManagerStorage storage) noexcept {
    return xgHeapAlloc(storage.bytes, 16);
}

inline void operator delete(void* address, MaterialManagerStorage) noexcept {
    xgHeapFree(address);
}

namespace XG {
namespace Eva {

class MaterialNodeHead : public NodeHead {
public:
    explicit MaterialNodeHead(EmMaterialContainer* container) : m_container(container) {}
    virtual ~MaterialNodeHead() = default;
    // The caller owns this placement storage.
    static void* operator new(std::size_t, void* storage) { return storage; }
    static void operator delete(void*, void*) {}
    static void operator delete(void*) {}
    void Release() override { delete this; }

    unsigned int GetNodeNum() const override;
    const char* GetNodeName(unsigned int index) const override;
    int GetBaseNodeIndex() const override { return -1; }
    void SetBaseNodeIndex(int) override {}
    const Transform* GetBindTransforms() const override { return nullptr; }
    unsigned int GetCRC32() const override { return 0; }
    unsigned int GetAdler32() const override { return 0; }
    unsigned long long GetAlignment() const override { return 8; }
    unsigned long long GetSize() const override;
    NodeHead* Clone(void* storage) const override;

private:
    EmMaterialContainer* m_container;
};

// EmMaterialContainer::GetMaterial, inlined.
inline const EmMaterial* getMaterial(const EmMaterialContainer* container, int index) {
    if (index < 0 || index >= static_cast<int>(container->m_impl->m_materials.m_count)) return nullptr;
    return container->m_impl->m_materials[index]->m_material;
}

unsigned int MaterialNodeHead::GetNodeNum() const { return m_container->m_impl->m_materials.m_count; }

const char* MaterialNodeHead::GetNodeName(unsigned int index) const {
    const auto* material = getMaterial(m_container, static_cast<int>(index));
    return material ? material->m_name : nullptr;
}

unsigned long long MaterialNodeHead::GetSize() const { return sizeof(MaterialNodeHead); }

NodeHead* MaterialNodeHead::Clone(void* storage) const {
    return new (storage) MaterialNodeHead(m_container);
}

unsigned int MaterialMotionNodeHead::GetNodeNum() const { return m_head->node_count; }

const char* MaterialMotionNodeHead::GetNodeName(unsigned int index) const {
    const auto* head = m_head;
    const auto* base = reinterpret_cast<const char*>(head);
    const auto* names = reinterpret_cast<const unsigned int*>(base + head->node_name_table_offset);
    return base + names[static_cast<int>(index)];
}

int MaterialMotionNodeHead::GetBaseNodeIndex() const { return m_head->base_node_index; }
unsigned int MaterialMotionNodeHead::GetCRC32() const { return m_head->crc32; }
unsigned int MaterialMotionNodeHead::GetAdler32() const { return m_head->crc32_2; }

NodeHead* MaterialMotionNodeHead::Clone(void* storage) const {
    return new (storage) MaterialMotionNodeHead(m_head);
}

MaterialManager::MaterialManager(EmMaterialContainer* source, int owned)
    : container(source), owns_container(owned), material_count(0), materials(nullptr), material_data(nullptr) {
    if (!source)
        return;

    auto address = reinterpret_cast<std::uintptr_t>(this + 1);
    material_count = source->m_impl->m_materials.m_count;
    if (material_count) {
        address = (address + 15) & ~std::uintptr_t(15);
        materials = reinterpret_cast<Material*>(address);
        for (unsigned int i = 0; i < material_count; ++i) {
            auto* material = source->m_impl->GetMaterial(static_cast<int>(i));
            auto* slot = ::new (&materials[i]) Material;
            slot->material = material;
            slot->animation_flags = 0;
            for (auto& value : slot->animation_values)
                value = EmMathConst::vZero;
        }
        address += material_count * sizeof(Material);
    }

    address = (address + 15) & ~std::uintptr_t(15);
    const MaterialNodeHead head(source);
    if (address)
        material_data = sub_1800ada50(reinterpret_cast<void*>(address), head);
    address += NodeMapDetail::ManagerSize(head);
}

MaterialManager::~MaterialManager() throw() {
    if (material_data)
        sub_1800a0510(material_data);
    if (container && owns_container) {
        EmMaterialContainer::Impl::Release(container);
        container = nullptr;
    }
}

MaterialManager* sub_1800a90f0(EmMaterialContainer* container, int owned) {
    std::size_t size = sizeof(MaterialManager);
    if (container) {
        size += container->m_impl->m_materials.m_count * sizeof(Material);
        size = (size + 15) & ~std::size_t(15);
        const MaterialNodeHead head(container);
        size += sub_1800add10(head);
        size = (size + 15) & ~std::size_t(15);
    }
    return new (MaterialManagerStorage{size}) MaterialManager(container, owned);
}

__forceinline const Material* MaterialManager::GetMaterial(unsigned int index) const {
    return index < material_count ? &materials[index] : nullptr;
}

void MaterialManager::ResetAnimation() {
    const auto count = material_count;
    for (unsigned int i = 0; i < count; ++i)
        materials[i].animation_flags = 0;
}

int MaterialAnimator::Visit(MaterialManager* manager) {
    const Animation* animation = m_animation;
    if (!animation || animation->m_type != 3)
        return 0;

    const NodeHead& head = *animation->m_node_map->m_head;
    const auto* map = sub_1800adbb0(manager->material_data, head);
    const auto count = manager->material_count;
    const auto* flags = m_animation->m_node_flags;
    const auto* values = static_cast<const char*>(m_animation->m_data);
    for (unsigned int i = 0; i < count; ++i) {
        auto* material = const_cast<Material*>(manager->GetMaterial(i));
        const int node = map->Map(i);
        material->animation_flags = flags[node];
        const auto stride = static_cast<std::ptrdiff_t>(sizeof(material->animation_values));
        std::memcpy(material->animation_values, values + node * stride, stride);
    }
    return 0;
}

struct MaterialMotionValue {
    unsigned int flags;
    EmVector values[8];
};

static_assert(sizeof(MaterialMotionValue) == 0x90, "Material motion value size");

int MaterialMotioner::Visit(MaterialManager* manager) {
    if (!m_motion)
        return 0;

    const auto* values = reinterpret_cast<const MaterialMotionValue*>(m_motion->m_values->data);
    const auto* map = sub_1800adbb0(manager->material_data,
                                    MaterialMotionNodeHead(m_motion->m_node_head));
    const auto count = manager->material_count;
    for (unsigned int i = 0; i < count; ++i) {
        auto* material = const_cast<Material*>(manager->GetMaterial(i));
        const int node = map->Map(i);
        const auto* value = node < 0 ? nullptr : &values[node];
        if (!value || !value->flags) {
            material->animation_flags = 0;
            continue;
        }
        const auto flags = value->flags;
        material->animation_flags = flags;
        if (flags & 0x01) material->animation_values[0] = value->values[0];
        if (flags & 0x02) material->animation_values[1] = value->values[1];
        if (flags & 0x04) material->animation_values[2] = value->values[2];
        if (flags & 0x08) material->animation_values[3] = value->values[3];
        if (flags & 0x10) material->animation_values[4] = value->values[4];
        if (flags & 0x20) material->animation_values[5] = value->values[5];
        if (flags & 0x40) material->animation_values[6] = value->values[6];
        if (flags & 0x80) material->animation_values[7] = value->values[7];
    }
    return 0;
}

}  // namespace Eva
}  // namespace XG
