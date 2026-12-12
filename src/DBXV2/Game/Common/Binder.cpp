#include "XG/Heap.h"
#include "Game/Common/Binder.h"
#include "Game/Common/BindPathInfoList.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Common {

class IFileSystem {
public:
    virtual ~IFileSystem() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void BindCpk(int bindId, const char* path, int priority, int flag) = 0;
    virtual void vf12() = 0;
    virtual int IsBound(int bindId) = 0;
};

Binder::Binder() {
    m_list = nullptr;
    m_bindOptional = 0;
    m_running = 0;
    m_success = 0;
    m_step = 0;
}

inline Binder::~Binder() {
    m_list = nullptr;
    m_bindOptional = 0;
    m_running = 0;
    m_success = 0;
    m_step = 0;
}

void Binder::Finalize() {
    m_list = nullptr;
    m_bindOptional = 0;
    m_running = 0;
    m_success = 0;
    m_step = 0;
}

void Binder::Initialize(BindPathInfoList* list) {
    m_list = list;
    m_bindOptional = 0;
    m_running = 0;
    m_success = 0;
    m_step = 0;
}

void Binder::Start(int bindOptional) {
    m_bindOptional = bindOptional;
    m_running = 1;
    m_success = 1;
    m_step = 0;
}

void Binder::Update() {
    if (m_running == 0) {
        return;
    }

    IFileSystem* fs = GetFileSystem();
    int index = m_step / 3;
    int phase = m_step % 3;

    if (phase == 0) {
        const BindPathInfo* info = m_list->GetInfo(index);
        int shouldBind = 1;
        if (fs->IsBound(info->bindId) != 0) {
            shouldBind = 0;
        }
        if (info->isOptional != 0 && m_bindOptional == 0) {
            shouldBind = 0;
            m_success = 0;
        }
        if (shouldBind != 0) {
            fs->BindCpk(info->bindId, info->path, info->priority, info->flag);
            ++m_step;
        } else {
            m_step += 2;
        }
        return;
    }
    if (phase == 1) {
        const BindPathInfo* info = m_list->GetInfo(index);
        if (fs->IsBound(info->bindId) != 0) {
            ++m_step;
        }
        return;
    }
    if (index >= m_list->GetCount() - 1) {
        m_running = 0;
    } else {
        ++m_step;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
