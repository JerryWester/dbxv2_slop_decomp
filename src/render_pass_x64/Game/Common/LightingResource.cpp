// XG::Game::Common::LightingResource: holds the lighting resource file.
#include "Game/Common/LightingInterface.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Common {

static inline void releaseLightingData(unsigned char*& data, unsigned int& size) {
    XG_SAFE_DELETE_ARRAY(data);
    size = 0;
}

static inline int lightingDataValid(unsigned int size, const void* data) {
    return (size > 0) & (data != nullptr);
}

LightingResource::LightingResource() {
    m_entries[0].data = nullptr;
    m_entries[0].size = 0;
}

LightingResource::~LightingResource() {
    releaseLightingData(m_entries[0].data, m_entries[0].size);
}

const void* LightingResource::Get(unsigned int index) const {
    if (index < kNum && lightingDataValid(m_entries[0].size, m_entries[0].data)) {
        return m_entries[index].data;
    }
    return nullptr;
}

int LightingResource::IsValid() const {
    return lightingDataValid(m_entries[0].size, m_entries[0].data);
}

void LightingResource::Release() {
    releaseLightingData(m_entries[0].data, m_entries[0].size);
}

int LightingResource::Set(const void* data, unsigned int size, unsigned int index) {
    if (!data || !size || index >= kNum) return 0;
    const size_t entry_index = index;
    unsigned char* copy = XG_NEW unsigned char[size];
    if (!copy) return 0;
    memcpy(copy, data, size);
    m_entries[entry_index].data = copy;
    m_entries[entry_index].size = size;
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
