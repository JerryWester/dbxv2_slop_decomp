#include "Game/Battle/CPacketSystemCombiNetDisconnectReq.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombiNetDisconnectReq::CPacketSystemCombiNetDisconnectReq(const void* data)
    : NetPacketBase(data, 0xc) {}

CPacketSystemCombiNetDisconnectReq::~CPacketSystemCombiNetDisconnectReq() {}

CPacketSystemCombiNetDisconnectReq* CPacketSystemCombiNetDisconnectReq::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemCombiNetDisconnectReq(data, size);
}

}}}
