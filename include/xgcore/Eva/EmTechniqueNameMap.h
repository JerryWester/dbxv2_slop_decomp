#pragma once

#include "XG/Api.h"

#include <array>
#include <map>

namespace XG {
namespace Eva {

enum EmResult : int;
struct EmTechniqueKeyFormat;

class XGCORE_API EmTechniqueNameMap {
public:
    EmTechniqueNameMap();
    EmTechniqueNameMap(const EmTechniqueNameMap& other);
    EmTechniqueNameMap& operator=(const EmTechniqueNameMap& other);
    virtual ~EmTechniqueNameMap();

    static EmTechniqueNameMap* GetInstance();
    static EmTechniqueNameMap* Instantiate(const char* file, int line, const char* name);

    EmResult CreateAdd(const void* data, unsigned int size, unsigned int* id);
    void Finalize();
    void Release();
    unsigned int GetKeyFormatVersion(unsigned int id) const;
    int QueryTechniqueName(const char** name, std::array<unsigned char, 16>* hash,
                          unsigned int id, const void* data, unsigned int size) const;
    int QueryKeyData(const void** key, unsigned int* size, unsigned int id, const char* name,
                     const std::array<unsigned char, 16>* hash) const;

private:
    std::map<unsigned int, EmTechniqueKeyFormat*> m_formats;
};

}  // namespace Eva
}  // namespace XG
