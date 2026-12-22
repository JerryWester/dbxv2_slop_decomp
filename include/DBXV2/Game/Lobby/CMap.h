#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "Game/MatchingLobby/CMap.h"

namespace XG {
namespace Game {
namespace Lobby {

// Hash-map value (0x30 bytes): vtable dat_1410837e0, one word, a string.
class CUniValue {
public:
    virtual ~CUniValue();
    void* m_unk08;      // +0x08
    std::string m_str;  // +0x10
};

// GUESS: element types. Only the 8-byte element size is known.
struct CMapEntry140;
struct CMapEntry158;

// The listener list is a second, non-polymorphic base at +0x08: the
// constructor stores the CMap vtable only after building it.
class CMap : public CSingleton<CMap>, public ao::CSysMsgListenerList {
public:
    CMap();
    virtual ~CMap();

private:
    void Finalize();  // sub_1403f57a0
    void Setup();     // sub_1403fca00

    void* m_unk20;                                    // +0x020
    unsigned char m_unk28[0x118];                     // +0x028..+0x13f
    std::vector<CMapEntry140*> m_vec140;              // +0x140
    std::vector<CMapEntry158*> m_vec158;              // +0x158
    std::vector<CMapEntry158*> m_vec170;              // +0x170
    std::vector<CMapEntry158*> m_vec188;              // +0x188
    unsigned char m_pad1a0[0x08];                     // +0x1a0
    std::vector<CMapEntry158*> m_vec1a8;              // +0x1a8
    std::vector<CMapEntry158*> m_vec1c0;              // +0x1c0
    unsigned char m_pad1d8[0x10];                     // +0x1d8
    std::vector<CMapEntry140*> m_vec1e8;              // +0x1e8
    unsigned char m_unk200[0xfc];                     // +0x200..+0x2fb
    unsigned char m_pad2fc[0x0c];                     // +0x2fc
    std::unordered_map<std::string, CUniValue> m_values;  // +0x308 (0x40B)
    unsigned char m_pad348[0x08];                     // +0x348
    std::string m_str350;                             // +0x350
    unsigned char m_pad370[0x08];                     // +0x370
    std::string m_str378;                             // +0x378
    unsigned char m_pad398[0x18];                     // +0x398
    void* m_unk3b0;                                   // +0x3b0
    ao::SysMsgListener* m_unk3b8;                     // +0x3b8
    ao::SysMsgListener* m_unk3c0;                     // +0x3c0
    ao::SysMsgListener* m_unk3c8;                     // +0x3c8
    ao::SysMsgListener* m_unk3d0;                     // +0x3d0
    std::vector<CMapEntry140*> m_vec3d8;              // +0x3d8
    MatchingLobby::MMapOwnedObj* m_unk3f0;            // +0x3f0
    MatchingLobby::MMapOwnedObj* m_unk3f8;            // +0x3f8
    MatchingLobby::MMapOwnedObj* m_unk400;            // +0x400
    MatchingLobby::MMapOwnedObj* m_unk408;            // +0x408
    MatchingLobby::MMapOwnedObj* m_unk410;            // +0x410
    XG::Monitor m_monitor;                            // +0x418..+0x43f
    void* m_unk440;                                   // +0x440
    int m_unk448;                                     // +0x448
    float m_unk44c;                                   // +0x44c
    MatchingLobby::MMapSub3FE2E0 m_sub450;            // +0x450
    unsigned char m_unk458[0x20];                     // +0x458, GetInstance allocates 0x478 bytes
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
