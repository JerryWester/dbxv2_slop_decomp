#pragma once
// XG::DynToon::DynToonMaterialBlockMapper: maps the materials of an
// EmMaterialContainer to the toon blocks they use. A toon material keeps its
// block index in a shader parameter; the mapper reads those into a table that
// can be edited and written back (to the same container or to another one).
// DBXV2 calls the constructor, the destructor and GetBlockIndex(int) through
// their imports, so clients see plain declarations.
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md
#include <unordered_map>
#include <vector>
#include "XG/Api.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva { class EmMaterialContainer; }
namespace DynToon {

class RENDERPASS_API DynToonMaterialBlockMapper {
public:
    static const unsigned int INVALID_BLOCK_INDEX = 0xffffffff;  // GUESS: name
    // GUESS: name. The shader parameter that holds the block index of a material.
    static const Eva::EmShaderParamId BLOCK_INDEX_PARAM = (Eva::EmShaderParamId)0x3f;

    DynToonMaterialBlockMapper();
    ~DynToonMaterialBlockMapper();

    void Build(const Eva::EmMaterialContainer* container);
    void Destroy();
    int CheckValidity(const Eva::EmMaterialContainer* container) const;

    unsigned int GetBlockIndex(int material) const;
    unsigned int GetBlockIndex(const char* material_name) const;
    void GetMaterialIndices(std::vector<int>* materials, unsigned int block) const;
    unsigned int FindBlockIndexByPrefix(const char* prefix, unsigned int start) const;
    unsigned int FindBlockIndexBySuffix(const char* suffix, unsigned int start) const;
    void FindBlockIndicesByPrefix(std::vector<unsigned int>* blocks, const char* prefix) const;
    void FindBlockIndicesBySuffix(std::vector<unsigned int>* blocks, const char* suffix) const;

    int Update(int material, unsigned int block) {
        if (!m_built) return 0;
        MatBlockTable::iterator it = m_table.find(material);
        if (it == m_table.end()) return 0;
        it->second = block;
        return 1;
    }
    int Update(const char* material_name, unsigned int block);
    int ResetAllMapping(unsigned int block) {
        if (!m_built) return 0;
        for (MatBlockTable::iterator it = m_table.begin(); it != m_table.end(); ++it) it->second = block;
        return 1;
    }
    int Remap(Eva::EmMaterialContainer* container) const;
    int RemapToArbitraryMaterialContainer(Eva::EmMaterialContainer* container) const;

    static int HasAssignedBlockIndexInMaterial(const Eva::EmMaterial* material);
    static int GetAssignedBlockIndexFromMaterial(unsigned int* block, const Eva::EmMaterial* material) {
        if (!HasAssignedBlockIndexInMaterial(material)) return 0;
        float value;
        if (!material->GetParameter(BLOCK_INDEX_PARAM, &value, 1)) return 0;
        if (value < 0.0f) value = 0.0f;
        *block = (unsigned int)(float)(int)(value >= 0.0f ? value + 0.5f : value - 0.49999994f);
        return 1;
    }
#ifdef RENDERPASS_EXPORTS
    static int AssignBlockIndexToMaterial(Eva::EmMaterial* material, unsigned int block) {
        if (!HasAssignedBlockIndexInMaterial(material)) return 0;
        float value = (float)block;
        if (!material->SetParameter(BLOCK_INDEX_PARAM, &value, 1)) return 0;
        return 1;
    }
#else
    static int AssignBlockIndexToMaterial(Eva::EmMaterial* material, unsigned int block);
#endif

private:
    typedef std::unordered_map<int, unsigned int> MatBlockTable;

    void buildMatBlockTable(const Eva::EmMaterialContainer* container);
    void destroyMatBlockTable() { m_table.clear(); }

    int m_built;                                // 0x00
    const Eva::EmMaterialContainer* m_container; // 0x08
    MatBlockTable m_table;                      // 0x10 material index -> block index
};

#ifdef RENDERPASS_EXPORTS
inline DynToonMaterialBlockMapper::DynToonMaterialBlockMapper() : m_built(0), m_container(nullptr) {}

inline DynToonMaterialBlockMapper::~DynToonMaterialBlockMapper() {
    m_built = 0;
    destroyMatBlockTable();
    m_container = nullptr;
}

inline unsigned int DynToonMaterialBlockMapper::GetBlockIndex(int material) const {
    if (!m_built) return INVALID_BLOCK_INDEX;
    MatBlockTable::const_iterator it = m_table.find(material);
    if (it != m_table.end()) return it->second;
    return INVALID_BLOCK_INDEX;
}
#endif

}  // namespace DynToon
}  // namespace XG
