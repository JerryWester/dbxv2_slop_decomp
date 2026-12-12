// XG::Game::Common::MaterialModifier
#include "XG/Heap.h"
#include "Game/Common/MaterialModifier.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"

namespace XG {
namespace Game {
namespace Common {

MaterialModifier::TechniqueTable::TechniqueTable() : m_map() {}

int MaterialModifier::TechniqueTable::Add(int from_tech, int to_tech) {
    return m_map.insert(std::make_pair(from_tech, to_tech)).second ? 1 : 0;
}

MaterialModifier::MaterialModifier(Eva::EmMaterialContainer* container) : m_container(container) {}

inline MaterialModifier::~MaterialModifier() {}

int MaterialModifier::BuildTechniqueList(std::vector<int>& out, const TechniqueTable& table) {
    if (m_container == nullptr) {
        return 0;
    }

    std::vector<int> old_list;
    out.swap(old_list);

    for (int i = 0; i < m_container->GetSize(); ++i) {
        int tech = m_container->GetMaterial(i)->GetTechIndex();
        int mapped = table.Find(tech);
        mapped = (mapped == -1) ? tech : mapped;
        out.push_back(mapped);
    }
    return 1;
}

int MaterialModifier::Modify(const std::vector<int>& tech_list) {
    if (m_container == nullptr) {
        return 0;
    }
    if (static_cast<size_t>(m_container->GetSize()) != tech_list.size()) {
        return 0;
    }

    for (int i = 0; i < m_container->GetSize(); ++i) {
        Eva::EmMaterial* prev = m_container->GetMaterial(i);
        m_container->EditTechnique(i, tech_list[i]);
        Eva::EmMaterial* curr = m_container->GetMaterial(i);
        if (prev != nullptr && curr != nullptr) {
            curr->CopyMaterial(prev);
        }
    }
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
