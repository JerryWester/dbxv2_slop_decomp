// XG::DynToon::DynToonMaterialBlockMapper
#include "DynToon/DynToonMaterialBlockMapper.h"
#include <string.h>
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"

namespace XG {
namespace DynToon {

using Eva::EmMaterial;
using Eva::EmMaterialContainer;

namespace {

inline int startsWith(const std::string& str, const std::string& prefix) {
    if (str.size() < prefix.size()) return 0;
    return str.compare(0, prefix.size(), prefix) == 0;
}

inline int endsWith(const std::string& str, const std::string& suffix) {
    if (str.size() < suffix.size()) return 0;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

void DynToonMaterialBlockMapper::Build(const EmMaterialContainer* container) {
    m_container = container;
    buildMatBlockTable(container);
    m_built = 1;
}

void DynToonMaterialBlockMapper::Destroy() {
    m_built = 0;
    destroyMatBlockTable();
    m_container = nullptr;
}

int DynToonMaterialBlockMapper::CheckValidity(const EmMaterialContainer* container) const {
    if (m_container->GetSize() != container->GetSize()) return 0;
    int num = m_container->GetSize();
    for (int i = 0; i < num; ++i) {
        const EmMaterial* material = m_container->GetMaterial(i);
        const EmMaterial* other = container->GetMaterial(i);
        if (std::string(material->GetMaterialName()).compare(other->GetMaterialName()) != 0) return 0;
        if (std::string(material->GetTechName()).compare(other->GetTechName()) != 0) return 0;
    }
    return 1;
}

unsigned int DynToonMaterialBlockMapper::FindBlockIndexByPrefix(const char* prefix, unsigned int start) const {
    if (!m_built) return INVALID_BLOCK_INDEX;
    for (int i = start; i < m_container->GetSize(); ++i) {
        unsigned int block = GetBlockIndex(i);
        if (block != INVALID_BLOCK_INDEX) {
            std::string name(m_container->GetMaterial(i)->GetMaterialName());
            if (startsWith(name, std::string(prefix))) return block;
        }
    }
    return INVALID_BLOCK_INDEX;
}

unsigned int DynToonMaterialBlockMapper::FindBlockIndexBySuffix(const char* suffix, unsigned int start) const {
    if (!m_built) return INVALID_BLOCK_INDEX;
    for (int i = start; i < m_container->GetSize(); ++i) {
        unsigned int block = GetBlockIndex(i);
        if (block != INVALID_BLOCK_INDEX) {
            std::string name(m_container->GetMaterial(i)->GetMaterialName());
            if (endsWith(name, std::string(suffix))) return block;
        }
    }
    return INVALID_BLOCK_INDEX;
}

void DynToonMaterialBlockMapper::FindBlockIndicesByPrefix(std::vector<unsigned int>* blocks, const char* prefix) const {
    if (!m_built) return;
    for (int i = 0; i < m_container->GetSize(); ++i) {
        unsigned int block = GetBlockIndex(i);
        if (block != INVALID_BLOCK_INDEX) {
            std::string name(m_container->GetMaterial(i)->GetMaterialName());
            if (startsWith(name, std::string(prefix))) blocks->push_back(block);
        }
    }
}

void DynToonMaterialBlockMapper::FindBlockIndicesBySuffix(std::vector<unsigned int>* blocks, const char* suffix) const {
    if (!m_built) return;
    for (int i = 0; i < m_container->GetSize(); ++i) {
        unsigned int block = GetBlockIndex(i);
        if (block != INVALID_BLOCK_INDEX) {
            std::string name(m_container->GetMaterial(i)->GetMaterialName());
            if (endsWith(name, std::string(suffix))) blocks->push_back(block);
        }
    }
}

unsigned int DynToonMaterialBlockMapper::GetBlockIndex(const char* material_name) const {
    if (!m_built) return INVALID_BLOCK_INDEX;
    int material = m_container->GetIndex(material_name);
    if (material < 0) return INVALID_BLOCK_INDEX;
    return GetBlockIndex(material);
}

void DynToonMaterialBlockMapper::GetMaterialIndices(std::vector<int>* materials, unsigned int block) const {
    if (!m_built) return;
    for (int i = 0; i < m_container->GetSize(); ++i) {
        if (GetBlockIndex(i) == block) materials->push_back(i);
    }
}

int DynToonMaterialBlockMapper::HasAssignedBlockIndexInMaterial(const EmMaterial* material) {
    const char* tech = material->GetTechName();
    bool toon = true, unif = true, tnuf = true;
    if (!strstr(tech, "TOON")) toon = false;
    if (!strstr(tech, "UNIF")) unif = false;
    if (!strstr(tech, "TNUF")) tnuf = false;
    if ((!toon || !unif) && !tnuf) return 0;
    return 1;
}

int DynToonMaterialBlockMapper::Remap(EmMaterialContainer* container) const {
    if (!m_built || !CheckValidity(container)) return 0;
    for (MatBlockTable::const_iterator it = m_table.begin(); it != m_table.end(); ++it) {
        EmMaterial* material = container->GetMaterial(it->first);
        if (HasAssignedBlockIndexInMaterial(material)) AssignBlockIndexToMaterial(material, it->second);
    }
    return 1;
}

int DynToonMaterialBlockMapper::RemapToArbitraryMaterialContainer(EmMaterialContainer* container) const {
    if (!m_built) return 0;
    for (MatBlockTable::const_iterator it = m_table.begin(); it != m_table.end(); ++it) {
        int index = container->GetIndex(m_container->GetMaterial(it->first)->GetMaterialName());
        if (index == -1) continue;
        EmMaterial* material = container->GetMaterial(index);
        if (HasAssignedBlockIndexInMaterial(material)) AssignBlockIndexToMaterial(material, it->second);
    }
    return 1;
}

int DynToonMaterialBlockMapper::Update(const char* material_name, unsigned int block) {
    if (!m_built) return 0;
    int material = m_container->GetIndex(material_name);
    if (material < 0) return 0;
    MatBlockTable::iterator it = m_table.find(material);
    if (it == m_table.end()) return 0;
    it->second = block;
    return 1;
}

void DynToonMaterialBlockMapper::buildMatBlockTable(const EmMaterialContainer* container) {
    m_table.clear();
    for (int i = 0; i < container->GetSize(); ++i) {
        unsigned int block;
        if (GetAssignedBlockIndexFromMaterial(&block, container->GetMaterial(i))) m_table.emplace(i, block);
    }
}

}  // namespace DynToon
}  // namespace XG
