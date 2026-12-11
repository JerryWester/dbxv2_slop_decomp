#pragma once
#include <map>
#include <string>

namespace XG {
namespace Game {
namespace Common {
namespace Message {

class OverrideMgr {
public:
    static OverrideMgr* GetInstance();
    const wchar_t* Find(const wchar_t* key);

private:
    std::map<std::wstring, std::wstring> m_map;
};

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
