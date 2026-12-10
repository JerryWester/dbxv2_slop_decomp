#pragma once
#include <list>
#include "XG/Api.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {

namespace Eva {

class IEmColorFadeEngineHolder {
public:
    virtual ~IEmColorFadeEngineHolder() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void DestroyEngine(void* engine) = 0;  // [3] +0x18

    static XGCORE_API IEmColorFadeEngineHolder* GetInstance();
};

}  // namespace Eva

namespace Game {
namespace Common {

class IChara {
public:
    virtual ~IChara() {}
};

struct CharaUnk30 {
    void RemoveColorFade(void* const& engine);  // sub_14027ad60
    void Release();                             // sub_140299840
};

class CharaPolyObj {
public:
    virtual ~CharaPolyObj() {}
};

struct CharaSub798 {
    ~CharaSub798();  // sub_1402901d0
};

struct CharaBodyId {
    unsigned int raw;
    bool IsValid() const { return (raw & 0xffffff) != 0xffffff; }
};

struct CharaWorld778 {
    void Func86F0(CharaBodyId id, int arg);  // sub_1403086f0
    void Func8560(CharaBodyId id, int arg);  // sub_140308560

    unsigned char m_pad000[0xa50];
    XG::Monitor m_monitor;  // +0xa50
};

struct CharaListEntry570 {
    unsigned int unk0;
    CharaBodyId id;  // at node +0x14
};

struct CharaSub738 {
    ~CharaSub738();  // 0x1400577f0
    unsigned char m_data[0x20];
};

struct CharaSub758 {
    ~CharaSub758();  // sub_14027c9a0
    unsigned char m_data[0x20];
};

struct CharaSub800 {
    ~CharaSub800();  // sub_14027c8e0
    unsigned char m_data[0x10];
};

class Chara : public IChara {
public:
    virtual ~Chara();

private:
    XG::Monitor m_monitor;                    // +0x008 (0x28B)
    CharaUnk30* m_unk30;                      // +0x030
    unsigned char m_pad038[0x10];             // +0x038
    CharaPolyObj* m_obj48;                    // +0x048
    CharaPolyObj* m_obj50;                    // +0x050
    CharaPolyObj* m_arr58[0x63];              // +0x058..+0x370 (99 * 8 = 0x318)
    unsigned char m_pad370[0x50];             // +0x370
    CharaPolyObj* m_arr3c0[0x22];             // +0x3c0..+0x4d0 (34 * 8 = 0x110)
    unsigned char m_pad4d0[0xa0];             // +0x4d0
    std::list<CharaListEntry570> m_list570;   // +0x570 (0x10B)
    std::list<CharaListEntry570> m_list580;   // +0x580 (0x10B)
    std::list<CharaListEntry570> m_list590;   // +0x590 (0x10B)
    unsigned char m_pad5a0[0xb8];             // +0x5a0
    unsigned char* m_buf658;                  // +0x658
    unsigned char* m_buf660;                  // +0x660
    unsigned char m_pad668[0xd0];             // +0x668
    CharaSub738 m_sub738;                     // +0x738 (0x20B)
    CharaSub758 m_sub758;                     // +0x758 (0x20B)
    CharaWorld778* m_world778;                // +0x778
    unsigned char m_pad780[0x08];             // +0x780
    void* m_color_fade_engine;                // +0x788
    unsigned char m_pad790[0x08];             // +0x790
    CharaSub798* m_arr798[2];                 // +0x798..+0x7a8
    unsigned char m_pad7a8[0x30];             // +0x7a8
    CharaSub738 m_sub7d8;                     // +0x7d8 (0x20B)
    unsigned char m_pad7f8[0x08];             // +0x7f8
    CharaSub800 m_sub800;                     // +0x800
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
