#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

class NrtClient {
public:
    virtual ~NrtClient() {}
    virtual void vf01() = 0;
    virtual void Stop() = 0;  // [2] +0x10
};

struct NrtSub0008 {
    void Reset();  // sub_140722ef0
    unsigned char m_data[0x2d0];
};

struct NrtSub02D8 {
    void Reset();  // sub_140722ea0
    unsigned char m_data[0x1508];
};

struct NrtSub3768 {
    void Reset();       // sub_1406f2ac0
    ~NrtSub3768();      // sub_1406e5350
    unsigned char m_data[0x18];
};

struct NrtSub3780 {
    void Reset();       // sub_140722b70
    ~NrtSub3780();      // sub_1406c0550
    unsigned char m_data[0x20];
};

struct NrtSub37A0 {
    ~NrtSub37A0();      // sub_1403c7000
    void Clear() { m_end = m_begin; }
    void* m_begin;
    void* m_end;
    void* m_cap;
};

struct NrtSub3E8B0 { ~NrtSub3E8B0(); unsigned char m_data[0x18]; };  // 0x14003e8b0
struct NrtSub6CE580 { ~NrtSub6CE580(); unsigned char m_data[0x20]; };  // sub_1406ce580
struct NrtSub6BD060 { ~NrtSub6BD060(); unsigned char m_data[0x28]; };  // sub_1406bd060
struct NrtSub6C0890 { ~NrtSub6C0890(); unsigned char m_data[0x28]; };  // sub_1406c0890
struct NrtSub41A50 { ~NrtSub41A50(); unsigned char m_data[0x20]; };    // sub_140041a50
struct NrtSub6C06E0 { ~NrtSub6C06E0(); unsigned char m_data[0x20]; };  // sub_1406c06e0
struct NrtSubF3920 { ~NrtSubF3920(); unsigned char m_data[0x18]; };    // sub_1400f3920
struct NrtSub6CE4C0 { ~NrtSub6CE4C0(); unsigned char m_data[0x20]; };  // sub_1406ce4c0
struct NrtSub577F0 { ~NrtSub577F0(); unsigned char m_data[0x18]; };    // 0x1400577f0
struct NrtSub6CE830 { ~NrtSub6CE830(); unsigned char m_data[0x28]; };  // sub_1406ce830
struct NrtSub51CCB0 { ~NrtSub51CCB0(); unsigned char m_data[0x58]; };  // sub_14051ccb0
struct NrtSub390DA0 { ~NrtSub390DA0(); unsigned char m_data[0x60]; };  // sub_140390da0
struct NrtSub6CE600 { ~NrtSub6CE600(); unsigned char m_data[0x40]; };  // sub_1406ce600
struct NrtSub6CE720 { ~NrtSub6CE720(); unsigned char m_data[0x18]; };  // sub_1406ce720
struct NrtSub5EAFC0 { ~NrtSub5EAFC0(); unsigned char m_data[0x78]; };  // sub_1405eafc0
struct NrtSub6CE7A0 { ~NrtSub6CE7A0(); unsigned char m_data[0x40]; };  // sub_1406ce7a0
struct NrtSub6C0860 { ~NrtSub6C0860(); unsigned char m_data[0x68]; };  // sub_1406c0860

struct NrtSub4110 {
    ~NrtSub4110();      // sub_1406fc8a0
    void Clear() { m_end = m_begin; }
    void* m_begin;
    void* m_end;
    void* m_cap;
};

struct NrtListNode {
    void Reset() {
        m_prev = this;
        m_next = this;
    }
    NrtListNode* m_next;
    NrtListNode* m_prev;
};

class NonRealTimeObserver {
public:
    virtual ~NonRealTimeObserver();
    void Finalize();

private:
    NrtSub0008 m_sub0008;                 // +0x0008 (0x2d0)
    NrtSub02D8 m_sub02d8;                 // +0x02d8 (0x1508)
    unsigned char m_arr17e0[0x14];        // +0x17e0
    unsigned char m_flag17f4;             // +0x17f4
    unsigned char m_pad17f5[0xfa3];       // +0x17f5
    unsigned char m_arr2798[0x14];        // +0x2798
    unsigned char m_flag27ac;             // +0x27ac
    unsigned char m_pad27ad[0xfa3];       // +0x27ad
    unsigned char m_arr3750[0x14];        // +0x3750
    unsigned char m_flag3764;             // +0x3764
    unsigned char m_pad3765[0x03];        // +0x3765
    NrtSub3768 m_sub3768;                 // +0x3768
    NrtSub3780 m_sub3780;                 // +0x3780
    NrtSub37A0 m_sub37a0;                 // +0x37a0
    NrtSub3E8B0 m_sub37b8;                // +0x37b8
    unsigned char m_pad37d0[0x58];        // +0x37d0
    NrtSub6CE580 m_sub3828;               // +0x3828
    unsigned char m_pad3848[0x90];        // +0x3848
    NrtSub6BD060 m_sub38d8;               // +0x38d8
    NrtSub6C0890 m_sub3900;               // +0x3900
    NrtSub41A50 m_sub3928;                // +0x3928
    NrtSub41A50 m_sub3948;                // +0x3948
    NrtSub41A50 m_sub3968;                // +0x3968
    unsigned char m_pad3988[0x88];        // +0x3988
    NrtSub41A50 m_sub3a10;                // +0x3a10
    NrtSub41A50 m_sub3a30;                // +0x3a30
    unsigned char m_pad3a50[0x18];        // +0x3a50
    NrtSub41A50 m_sub3a68;                // +0x3a68
    NrtSub41A50 m_sub3a88;                // +0x3a88
    unsigned char m_pad3aa8[0x10];        // +0x3aa8
    NrtSub6C06E0 m_sub3ab8;               // +0x3ab8
    NrtSub6C06E0 m_sub3ad8;               // +0x3ad8
    unsigned char m_pad3af8[0x10];        // +0x3af8
    NrtSubF3920 m_sub3b08;                // +0x3b08
    unsigned char m_pad3b20[0x18];        // +0x3b20
    NrtSub41A50 m_sub3b38;                // +0x3b38
    unsigned char m_pad3b58[0x50];        // +0x3b58
    NrtSub6CE4C0 m_sub3ba8;               // +0x3ba8
    unsigned char m_pad3bc8[0x30];        // +0x3bc8
    NrtSub41A50 m_sub3bf8;                // +0x3bf8
    NrtSub41A50 m_sub3c18;                // +0x3c18
    unsigned char m_pad3c38[0x08];        // +0x3c38
    NrtSub41A50 m_sub3c40;                // +0x3c40
    unsigned char m_pad3c60[0x88];        // +0x3c60
    NrtSub577F0 m_sub3ce8;                // +0x3ce8
    NrtSub6CE830 m_sub3d00;               // +0x3d00
    NrtSub6CE580 m_sub3d28;               // +0x3d28
    NrtSub577F0 m_sub3d48;                // +0x3d48
    unsigned char m_pad3d60[0x18];        // +0x3d60
    NrtSubF3920 m_sub3d78;                // +0x3d78
    NrtSub51CCB0 m_sub3d90;               // +0x3d90
    NrtSub390DA0 m_sub3de8;               // +0x3de8
    NrtSub6CE600 m_sub3e48;               // +0x3e48
    NrtSub6CE720 m_sub3e88;               // +0x3e88
    NrtSub51CCB0 m_sub3ea0;               // +0x3ea0
    NrtSub5EAFC0 m_sub3ef8;               // +0x3ef8
    NrtSub5EAFC0 m_sub3f70;               // +0x3f70
    unsigned char m_pad3fe8[0x18];        // +0x3fe8
    NrtSub6CE7A0 m_sub4000;               // +0x4000
    NrtSub6C0860 m_sub4040;               // +0x4040
    NrtSub41A50 m_sub40a8;                // +0x40a8
    NrtSub41A50 m_sub40c8;                // +0x40c8
    unsigned char m_pad40e8[0x10];        // +0x40e8
    NrtClient* m_client40f8;              // +0x40f8
    unsigned char m_pad4100[0x08];        // +0x4100
    int m_unk4108;                        // +0x4108
    int m_pad410c;                        // +0x410c
    NrtSub4110 m_sub4110;                 // +0x4110
    unsigned char m_pad4128[0x08];        // +0x4128
    NrtListNode m_list4130;               // +0x4130
    unsigned char m_pad4140[0x20];        // +0x4140
    void* m_unk4160;                      // +0x4160
    int m_unk4168;                        // +0x4168
};

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
