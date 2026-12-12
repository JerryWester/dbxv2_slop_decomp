#include "Game/Battle/NeSystemResult.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemResultEvaluate::CPacketSystemResultEvaluate(const SystemResultEvaluateData* data)
    : NetPacketBase(data, sizeof(SystemResultEvaluateData)) {
}

// External to the event TU; packet wrappers inline this lifetime with /Ob2 (#913).
CPacketSystemResultEvaluate::~CPacketSystemResultEvaluate() {
}

CPacketSystemResultEvaluate* CPacketSystemResultEvaluate::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResultEvaluate(data, size);
}

CPacketSystemResult::CPacketSystemResult(const SystemResultData* data)
    : NetPacketBase(data, sizeof(SystemResultData)) {
}

// External to the event TU; packet wrappers inline this lifetime with /Ob2 (#913).
CPacketSystemResult::~CPacketSystemResult() {
}

CPacketSystemResult* CPacketSystemResult::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResult(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
