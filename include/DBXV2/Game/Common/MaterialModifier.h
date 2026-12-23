#pragma once
#include <unordered_map>
#include <vector>

namespace XG {
namespace Eva {
class EmMaterialContainer;
}

namespace Game {
namespace Common {

class MaterialModifier {
public:
    class TechniqueTable {
    public:
        TechniqueTable();

        int Add(int from_tech, int to_tech);

        inline int Find(int key) const {
            std::unordered_map<int, int>::const_iterator it = m_map.find(key);
            return (it != m_map.end()) ? it->second : -1;
        }

        std::unordered_map<int, int> m_map;  // 0x00..0x40
    };

    explicit MaterialModifier(Eva::EmMaterialContainer* container);
    virtual ~MaterialModifier();

    Eva::EmMaterialContainer* GetContainer();  // 0x140098f00 (folded)
    int BuildTechniqueList(std::vector<int>& out, const TechniqueTable& table);
    int Modify(const std::vector<int>& tech_list);

    Eva::EmMaterialContainer* m_container;  // 0x08
};

static_assert(sizeof(MaterialModifier) == 0x10, "MaterialModifier size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
