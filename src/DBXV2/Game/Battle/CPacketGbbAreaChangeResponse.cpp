#include "Game/Battle/NeGbbAreaChangeResponse.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbAreaChangeResponse::CPacketGbbAreaChangeResponse(const GbbAreaChangeResponseData* data)
    : NetPacketBase(data, sizeof(GbbAreaChangeResponseData)) {
}

// Request calls this out of line; the packet TU inlines it into its deleting
// wrapper with /Ob2 (#848/#895).
CPacketGbbAreaChangeResponse::~CPacketGbbAreaChangeResponse() {
}

CPacketGbbAreaChangeResponse* CPacketGbbAreaChangeResponse::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbAreaChangeResponse(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
