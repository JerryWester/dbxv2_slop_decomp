#pragma once

#include "Eva/EmHandlePool.h"
#include "XG/Singleton.h"
#include <map>

namespace XG {
namespace Eva {

struct EMD_HEADER;
class ModelCore;

class ModelCoreStore : public Singleton<ModelCoreStore> {
public:
    ~ModelCoreStore() override;

private:
    friend ModelCore* sub_1800aa660(ModelCoreStore*, const EMD_HEADER*, unsigned int key);
    friend void sub_1800aa780(ModelCoreStore*, ModelCore*);
    static ModelCore* Allocate(const EMD_HEADER* header, unsigned int key);

    EmCriticalSection m_lock{0};
    std::map<unsigned int, ModelCore*> m_cores;
};

static_assert(sizeof(ModelCoreStore) == 0x40, "Model core store size");

extern ModelCoreStore* dat_1805f7f08;
ModelCore* sub_1800aa660(ModelCoreStore* store, const EMD_HEADER* header, unsigned int key);
void sub_1800aa780(ModelCoreStore* store, ModelCore* core);

}  // namespace Eva

template <>
inline Eva::ModelCoreStore*& Singleton<Eva::ModelCoreStore>::Instance() {
    return Eva::dat_1805f7f08;
}

}  // namespace XG
