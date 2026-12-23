#include "XG/Heap.h"
#include "Game/TtlTdbData.h"

#include "Game/SystemResourceManager.h"

namespace XG {
namespace Game {

TtlTdbData::TtlTdbData() {}

const void* TtlTdbData::GetTable5() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(5);
}

const void* TtlTdbData::GetTable1() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(1);
}

const void* TtlTdbData::GetTable0() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(0);
}

const void* TtlTdbData::GetTable3() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(3);
}

const void* TtlTdbData::GetTable4() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(4);
}

const void* TtlTdbData::GetTable2() {
    return Singleton<SystemResourceManager>::GetInstancePtr()->GetFile27(2);
}

}  // namespace Game
}  // namespace XG
