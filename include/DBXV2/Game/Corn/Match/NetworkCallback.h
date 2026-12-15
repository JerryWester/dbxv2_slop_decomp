#pragma once

namespace XG { namespace Game { namespace Corn { namespace Match {

// Network event sink (RTTI NetworkCallback, vtable 0x1410feca0); empty handlers fold to 0x14001f580.
class NetworkCallback {
public:
    NetworkCallback();           // sub_140764a00
    virtual ~NetworkCallback();  // sub_140764a20
    virtual void OnEvent(unsigned int unused, unsigned short code, void* arg3, int result) {}  // [1]
    virtual void vf02() {}                                                                          // [2]
    virtual void OnData(unsigned int unused, void* key, unsigned short channel, const void* data) {}  // [3]
    virtual void OnStatus(unsigned int unused, void* key, const void* data, unsigned short kind,
                          const void* extra) {}                                                       // [4]
    virtual void vf05() {}                                                                          // [5]
    virtual void vf06() {}                                                                          // [6]
    virtual void OnPacket(unsigned int unused, void* key, const void* data, unsigned short kind,
                          unsigned int size) {}                                                       // [7]
    unsigned short m_unk08;  // ctor writes only this word; six tail-padding bytes unchanged
};

}}}}
