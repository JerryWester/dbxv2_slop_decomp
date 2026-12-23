#pragma once
#include <string>
#include <unordered_map>
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// The toon techniques of the engine, by the part of their name between "TOON"
// and the next "_" (the variant) and by their whole name. The class name comes
// from the RTTI, the others are guesses.
class CharaTechniqueTable : public Singleton<CharaTechniqueTable> {
public:
    CharaTechniqueTable();           // 0x140291320
    virtual ~CharaTechniqueTable();  // inlined into 0x1402919f0

    int Build();                                                         // 0x1402922b0, 0: no techniques
    int Find(const std::string& name, const std::string& variant) const;  // 0x140292050, -1: unknown
    int IsBuilt() const { return m_built; }

private:
    typedef std::unordered_map<std::string, int> TechniqueMap;

    int GetVariant(std::string& variant, const std::string& name, const std::string& prefix,
                   const std::string& separator) const;  // 0x1402936b0, 0: not a toon technique

    std::unordered_map<std::string, TechniqueMap> m_variants;  // +0x08
    int m_built;                                               // +0x48
};

static_assert(sizeof(CharaTechniqueTable) == 0x50, "CharaTechniqueTable size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
