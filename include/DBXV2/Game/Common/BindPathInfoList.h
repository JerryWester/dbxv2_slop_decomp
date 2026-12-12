#pragma once

namespace XG {
namespace Game {
namespace Common {

struct BindPathInfo {
    char path[0x104];
    int priority;
    int bindId;
    int flag;
    int isOptional;
};

class BindPathInfoList {
public:
    BindPathInfoList();
    virtual ~BindPathInfoList();

    void Clear();
    const BindPathInfo* GetInfo(int index) const;
    int GetCount() const;
    void Setup();
    void Add(const char* path, int priority, int bindId, int flag, int isOptional);

private:
    BindPathInfo m_infos[29];
    int m_count;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
