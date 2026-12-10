#pragma once
#include "Game/MatchingLobby/CMap.h"

namespace XG {
namespace Game {
namespace Lobby {

class CMap : public CSingleton<CMap> {
public:
    virtual ~CMap();

private:
    void Finalize();  // sub_1403f57a0

    ao::CSysMsgListenerList m_listeners;          // +0x08..+0x1f
    unsigned char m_pad20[0x120];                 // +0x20..+0x13f
    MatchingLobby::MMapSub3E8B0 m_sub140;         // +0x140..+0x157
    MatchingLobby::MMapSub70770 m_sub158;         // +0x158..+0x16f
    MatchingLobby::MMapSub70770 m_sub170;         // +0x170..+0x187
    MatchingLobby::MMapSub70770 m_sub188;         // +0x188..+0x19f
    unsigned char m_pada0[0x08];                  // +0x1a0..+0x1a7
    MatchingLobby::MMapSub70770 m_suba8;          // +0x1a8..+0x1bf
    MatchingLobby::MMapSub70770 m_subc0;          // +0x1c0..+0x1d7
    unsigned char m_padd8[0x10];                  // +0x1d8..+0x1e7
    MatchingLobby::MMapSub3E8B0 m_sub1e8;         // +0x1e8..+0x1ff
    unsigned char m_pad200[0x110];                // +0x200..+0x30f
    MatchingLobby::MMapList218 m_list310;         // +0x310..+0x31f
    MatchingLobby::MMapSub3E8B0 m_sub320;         // +0x320..+0x337
    unsigned char m_pad338[0x18];                 // +0x338..+0x34f
    MatchingLobby::MMapSub41A50 m_sub350;         // +0x350..+0x36f
    unsigned char m_pad370[0x08];                 // +0x370..+0x377
    MatchingLobby::MMapSub41A50 m_sub378;         // +0x378..+0x397
    unsigned char m_pad398[0x20];                 // +0x398..+0x3b7
    ao::SysMsgListener* m_unk3b8;                 // +0x3b8
    ao::SysMsgListener* m_unk3c0;                 // +0x3c0
    ao::SysMsgListener* m_unk3c8;                 // +0x3c8
    ao::SysMsgListener* m_unk3d0;                 // +0x3d0
    MatchingLobby::MMapSub3E8B0 m_sub3d8;         // +0x3d8..+0x3ef
    MatchingLobby::MMapOwnedObj* m_unk3f0;        // +0x3f0
    MatchingLobby::MMapOwnedObj* m_unk3f8;        // +0x3f8
    MatchingLobby::MMapOwnedObj* m_unk400;        // +0x400
    MatchingLobby::MMapOwnedObj* m_unk408;        // +0x408
    MatchingLobby::MMapOwnedObj* m_unk410;        // +0x410
    XG::Monitor m_monitor;                        // +0x418..+0x43f
    unsigned char m_pad440[0x10];                 // +0x440..+0x44f
    MatchingLobby::MMapSub3FE2E0 m_sub450;        // +0x450
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
