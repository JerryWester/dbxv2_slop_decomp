#pragma once

namespace XG { namespace Game { namespace MatchingLobby {

// Declaration-only contract from packet RTTI, caller ABI and folded getters.
// Provider bodies remain external; these declarations add no matching credit.
class INetPacket {
public:
    virtual ~INetPacket();
    virtual int vf01() = 0;
    virtual int GetType() = 0;
    virtual int GetSubType() = 0;
    virtual const void* GetData() = 0;
    virtual int GetSize() = 0;
};

class NetPacketBase : public INetPacket {
public:
    NetPacketBase(const void* data, int size);  // 0x14046c430, caller ABI
    ~NetPacketBase() override;                 // 0x14046c450, caller ABI
    int vf01() override;                       // external base validator, 0x14046c4a0
    int GetType() override;                    // ICF 0x1401ff580
    int GetSubType() override;                 // ICF 0x1401ff570
    const void* GetData() override;            // ICF 0x140098f00, reads +8
    int GetSize() override;                    // ICF 0x1400433d0, reads +0x10

    const void* m_data08;
    int m_size10;
    unsigned char m_unknown14[4];
};
static_assert(sizeof(NetPacketBase) == 0x18, "observed wrapper/getter contract");

}}}
