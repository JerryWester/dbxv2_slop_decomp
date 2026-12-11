#include "Game/Common/Message/OverrideMgr.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Message {

OverrideMgr* OverrideMgr::GetInstance() {
    static OverrideMgr s_instance;
    return &s_instance;
}

const wchar_t* OverrideMgr::Find(const wchar_t* key) {
    if (key[0] == L'C' && key[1] == L'H' && key[2] == L'T') {
        return nullptr;
    }
    std::map<std::wstring, std::wstring>::iterator it = m_map.find(key);
    if (it != m_map.end()) {
        return it->second.c_str();
    }
    return nullptr;
}

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
