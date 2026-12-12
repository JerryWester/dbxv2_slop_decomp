#pragma once

namespace XG {
namespace Game {
namespace Common {

class BindPathInfoList;

class Binder {
public:
    Binder();
    virtual ~Binder();

    void Finalize();
    void Initialize(BindPathInfoList* list);
    void Start(int bindOptional);
    void Update();

private:
    BindPathInfoList* m_list;
    int m_bindOptional;
    int m_running;
    int m_success;
    int m_step;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
