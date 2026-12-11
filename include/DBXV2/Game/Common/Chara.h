#pragma once
#include <list>
#include "XG/Api.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Eva/EmMath.h"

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

class Skeleton;

}  // namespace Eva

namespace Game {
namespace Common {

struct CharaWorld778;

// Pure interface: 174 virtuals (all purecall in the IChara vtable 0x140f9b580)
// followed by the virtual destructor in slot 174. Unrecovered slots keep
// placeholder signatures.
class IChara {
public:
    virtual void vf00() = 0;  // [0] +0x0
    virtual void vf01(float dt, int arg) = 0;  // [1] +0x8
    virtual void vf02(float dt) = 0;  // [2] +0x10
    virtual void vf03(float dt) = 0;  // [3] +0x18
    virtual void vf04(float dt, int arg) = 0;  // [4] +0x20
    virtual void vf05() = 0;  // [5] +0x28
    virtual void vf06() = 0;  // [6] +0x30
    virtual void vf07() = 0;  // [7] +0x38
    virtual void vf08() = 0;  // [8] +0x40
    virtual void vf09() = 0;  // [9] +0x48
    virtual void vf10() = 0;  // [10] +0x50
    virtual void vf11() = 0;  // [11] +0x58
    virtual void vf12() = 0;  // [12] +0x60
    virtual void vf13() = 0;  // [13] +0x68
    virtual void vf14() = 0;  // [14] +0x70
    virtual void vf15() = 0;  // [15] +0x78
    virtual void vf16() = 0;  // [16] +0x80
    virtual void vf17() = 0;  // [17] +0x88
    virtual void vf18() = 0;  // [18] +0x90
    virtual void vf19() = 0;  // [19] +0x98
    virtual void vf20() = 0;  // [20] +0xa0
    virtual void vf21() = 0;  // [21] +0xa8
    virtual void vf22() = 0;  // [22] +0xb0
    virtual void vf23() = 0;  // [23] +0xb8
    virtual void vf24() = 0;  // [24] +0xc0
    virtual void vf25() = 0;  // [25] +0xc8
    virtual void vf26() = 0;  // [26] +0xd0
    virtual void vf27() = 0;  // [27] +0xd8
    virtual void vf28() = 0;  // [28] +0xe0
    virtual void vf29() = 0;  // [29] +0xe8
    virtual void vf30() = 0;  // [30] +0xf0
    virtual void vf31() = 0;  // [31] +0xf8
    virtual void vf32() = 0;  // [32] +0x100
    virtual void vf33() = 0;  // [33] +0x108
    virtual void vf34() = 0;  // [34] +0x110
    virtual void vf35(CharaWorld778* world) = 0;  // [35] +0x118
    virtual void vf36() = 0;  // [36] +0x120
    virtual void vf37() = 0;  // [37] +0x128
    virtual void vf38(int value) = 0;  // [38] +0x130
    virtual void vf39() = 0;  // [39] +0x138
    virtual void vf40() = 0;  // [40] +0x140
    virtual void vf41() = 0;  // [41] +0x148
    virtual void vf42() = 0;  // [42] +0x150
    virtual void vf43() = 0;  // [43] +0x158
    virtual void vf44() = 0;  // [44] +0x160
    virtual void vf45() = 0;  // [45] +0x168
    virtual void vf46() = 0;  // [46] +0x170
    virtual void vf47() = 0;  // [47] +0x178
    virtual void vf48() = 0;  // [48] +0x180
    virtual void vf49() = 0;  // [49] +0x188
    virtual void vf50() = 0;  // [50] +0x190
    virtual void vf51() = 0;  // [51] +0x198
    virtual void vf52() = 0;  // [52] +0x1a0
    virtual void vf53() = 0;  // [53] +0x1a8
    virtual void vf54() = 0;  // [54] +0x1b0
    virtual void vf55() = 0;  // [55] +0x1b8
    virtual void vf56() = 0;  // [56] +0x1c0
    virtual void vf57() = 0;  // [57] +0x1c8
    virtual void vf58() = 0;  // [58] +0x1d0
    virtual void vf59() = 0;  // [59] +0x1d8
    virtual void vf60() = 0;  // [60] +0x1e0
    virtual void vf61(XG::Eva::EmVector& out) = 0;  // [61] +0x1e8
    virtual void vf62(XG::Eva::EmMatrix& out) = 0;  // [62] +0x1f0
    virtual void vf63() = 0;  // [63] +0x1f8
    virtual void vf64() = 0;  // [64] +0x200
    virtual void vf65() = 0;  // [65] +0x208
    virtual void vf66(XG::Eva::EmVector& out, int slot) = 0;  // [66] +0x210
    virtual void vf67(XG::Eva::EmVector& out, int node) = 0;  // [67] +0x218
    virtual void vf68() = 0;  // [68] +0x220
    virtual void vf69() = 0;  // [69] +0x228
    virtual void vf70() = 0;  // [70] +0x230
    virtual void vf71() = 0;  // [71] +0x238
    virtual void vf72(XG::Eva::EmMatrix& out, int slot) = 0;  // [72] +0x240
    virtual void vf73(XG::Eva::EmMatrix& out, int node) = 0;  // [73] +0x248
    virtual void vf74() = 0;  // [74] +0x250
    virtual void vf75() = 0;  // [75] +0x258
    virtual void vf76() = 0;  // [76] +0x260
    virtual void vf77() = 0;  // [77] +0x268
    virtual void vf78() = 0;  // [78] +0x270
    virtual void vf79() = 0;  // [79] +0x278
    virtual void vf80() = 0;  // [80] +0x280
    virtual void vf81() = 0;  // [81] +0x288
    virtual void vf82() = 0;  // [82] +0x290
    virtual void vf83() = 0;  // [83] +0x298
    virtual void vf84() = 0;  // [84] +0x2a0
    virtual void vf85() = 0;  // [85] +0x2a8
    virtual void vf86() = 0;  // [86] +0x2b0
    virtual void vf87() = 0;  // [87] +0x2b8
    virtual void vf88() = 0;  // [88] +0x2c0
    virtual void vf89() = 0;  // [89] +0x2c8
    virtual void vf90() = 0;  // [90] +0x2d0
    virtual void vf91() = 0;  // [91] +0x2d8
    virtual void vf92() = 0;  // [92] +0x2e0
    virtual void vf93() = 0;  // [93] +0x2e8
    virtual void vf94() = 0;  // [94] +0x2f0
    virtual void vf95() = 0;  // [95] +0x2f8
    virtual void vf96() = 0;  // [96] +0x300
    virtual void vf97() = 0;  // [97] +0x308
    virtual void vf98() = 0;  // [98] +0x310
    virtual void vf99() = 0;  // [99] +0x318
    virtual void vf100() = 0;  // [100] +0x320
    virtual void vf101() = 0;  // [101] +0x328
    virtual void vf102() = 0;  // [102] +0x330
    virtual void vf103() = 0;  // [103] +0x338
    virtual void vf104() = 0;  // [104] +0x340
    virtual void vf105() = 0;  // [105] +0x348
    virtual void vf106() = 0;  // [106] +0x350
    virtual void vf107() = 0;  // [107] +0x358
    virtual void vf108() = 0;  // [108] +0x360
    virtual void vf109() = 0;  // [109] +0x368
    virtual void vf110() = 0;  // [110] +0x370
    virtual void vf111() = 0;  // [111] +0x378
    virtual void vf112() = 0;  // [112] +0x380
    virtual void vf113() = 0;  // [113] +0x388
    virtual void vf114(int index, void* arg) = 0;  // [114] +0x390
    virtual void vf115() = 0;  // [115] +0x398
    virtual void vf116() = 0;  // [116] +0x3a0
    virtual void vf117(int id) = 0;  // [117] +0x3a8
    virtual void vf118() = 0;  // [118] +0x3b0
    virtual void vf119() = 0;  // [119] +0x3b8
    virtual void vf120() = 0;  // [120] +0x3c0
    virtual void vf121() = 0;  // [121] +0x3c8
    virtual void vf122() = 0;  // [122] +0x3d0
    virtual void vf123() = 0;  // [123] +0x3d8
    virtual void vf124() = 0;  // [124] +0x3e0
    virtual void vf125() = 0;  // [125] +0x3e8
    virtual void vf126() = 0;  // [126] +0x3f0
    virtual void vf127(int index) = 0;  // [127] +0x3f8
    virtual void vf128() = 0;  // [128] +0x400
    virtual void vf129() = 0;  // [129] +0x408
    virtual void vf130() = 0;  // [130] +0x410
    virtual void vf131() = 0;  // [131] +0x418
    virtual void vf132() = 0;  // [132] +0x420
    virtual void vf133() = 0;  // [133] +0x428
    virtual void vf134() = 0;  // [134] +0x430
    virtual void vf135() = 0;  // [135] +0x438
    virtual void vf136() = 0;  // [136] +0x440
    virtual void vf137() = 0;  // [137] +0x448
    virtual void vf138() = 0;  // [138] +0x450
    virtual void vf139() = 0;  // [139] +0x458
    virtual void vf140() = 0;  // [140] +0x460
    virtual void vf141() = 0;  // [141] +0x468
    virtual void vf142() = 0;  // [142] +0x470
    virtual void vf143() = 0;  // [143] +0x478
    virtual void vf144() = 0;  // [144] +0x480
    virtual void vf145() = 0;  // [145] +0x488
    virtual void vf146() = 0;  // [146] +0x490
    virtual void vf147() = 0;  // [147] +0x498
    virtual void vf148() = 0;  // [148] +0x4a0
    virtual void vf149() = 0;  // [149] +0x4a8
    virtual void vf150() = 0;  // [150] +0x4b0
    virtual void vf151() = 0;  // [151] +0x4b8
    virtual void vf152(const char* node_name) = 0;  // [152] +0x4c0
    virtual void vf153() = 0;  // [153] +0x4c8
    virtual void vf154(const char* node_name, const XG::Eva::EmVector& offset) = 0;  // [154] +0x4d0
    virtual void vf155() = 0;  // [155] +0x4d8
    virtual void vf156() = 0;  // [156] +0x4e0
    virtual void vf157() = 0;  // [157] +0x4e8
    virtual void vf158() = 0;  // [158] +0x4f0
    virtual void vf159() = 0;  // [159] +0x4f8
    virtual void vf160() = 0;  // [160] +0x500
    virtual void vf161() = 0;  // [161] +0x508
    virtual void vf162() = 0;  // [162] +0x510
    virtual void vf163() = 0;  // [163] +0x518
    virtual void vf164() = 0;  // [164] +0x520
    virtual void vf165() = 0;  // [165] +0x528
    virtual XG::Eva::Skeleton* vf166() = 0;  // [166] +0x530
    virtual XG::Eva::Skeleton* vf167() = 0;  // [167] +0x538
    virtual void vf168() = 0;  // [168] +0x540
    virtual void vf169() = 0;  // [169] +0x548
    virtual void vf170() = 0;  // [170] +0x550
    virtual void vf171() = 0;  // [171] +0x558
    virtual void vf172() = 0;  // [172] +0x560
    virtual void vf173() = 0;  // [173] +0x568
    virtual ~IChara() {}  // [174] +0x570
};

struct CharaUnk30 {
    void RemoveColorFade(void* const& engine);  // sub_14027ad60
    void Release();                             // sub_140299840
    void* Func8090(int kind);                   // sub_140298090
};

// Element type of the +0x58 and +0x3c0 part arrays (the last four +0x3c0
// entries, +0x4b0, form a separate group). Members by address.
class CharaPolyObj {
public:
    virtual ~CharaPolyObj() {}
    void FuncCB50(int value);                            // sub_14028cb50
    void FuncDBC0();                                     // sub_14028dbc0
    void FuncDA20();                                     // sub_14028da20
    void FuncDFC0(void* arg, CharaWorld778* world);      // sub_14028dfc0
    void FuncC440();                                     // sub_14028c440
    void FuncD9A0();                                     // sub_14028d9a0
    void FuncDD50();                                     // sub_14028dd50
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

// std::list<CharaNodeOffset> node: value at +0x10 (node index), +0x20 offset.
struct CharaNodeOffset {
    int node;
    XG::Eva::EmVector offset;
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
    virtual void vf01(float dt, int arg);  // [1] +0x8
    virtual void vf19();  // [19] +0x98
    virtual void vf35(CharaWorld778* world);  // [35] +0x118
    virtual void vf38(int value);  // [38] +0x130
    virtual void vf61(XG::Eva::EmVector& out);  // [61] +0x1e8
    virtual void vf66(XG::Eva::EmVector& out, int slot);  // [66] +0x210
    virtual void vf67(XG::Eva::EmVector& out, int node);  // [67] +0x218
    virtual void vf114(int index, void* arg);  // [114] +0x390
    virtual void vf116();  // [116] +0x3a0
    virtual void vf117(int id);  // [117] +0x3a8
    virtual void vf127(int index);  // [127] +0x3f8
    virtual void vf152(const char* node_name);  // [152] +0x4c0
    virtual void vf153();  // [153] +0x4c8
    virtual void vf154(const char* node_name, const XG::Eva::EmVector& offset);  // [154] +0x4d0
    virtual XG::Eva::Skeleton* vf166();  // [166] +0x530
    virtual ~Chara();

private:
    XG::Monitor m_monitor;                    // +0x008 (0x28B)
    CharaUnk30* m_unk30;                      // +0x030
    XG::Eva::Skeleton* m_skeleton;            // +0x038
    unsigned char m_pad040[0x08];             // +0x040
    CharaPolyObj* m_obj48;                    // +0x048
    CharaPolyObj* m_obj50;                    // +0x050
    CharaPolyObj* m_arr58[0x63];              // +0x058..+0x370 (99 * 8 = 0x318)
    unsigned char m_pad370[0x50];             // +0x370
    CharaPolyObj* m_arr3c0[0x22];             // +0x3c0..+0x4d0 (34 * 8 = 0x110)
    int m_group_id4d0[4];                     // +0x4d0 (ids of m_arr3c0[30..33])
    unsigned char m_pad4e0[0x90];             // +0x4e0
    std::list<CharaListEntry570> m_list570;   // +0x570 (0x10B)
    std::list<CharaNodeOffset> m_list580;     // +0x580 (0x10B)
    std::list<CharaListEntry570> m_list590;   // +0x590 (0x10B)
    unsigned char m_pad5a0[0x14];             // +0x5a0
    int m_unk5b4;                             // +0x5b4
    unsigned char m_pad5b8[0x98];             // +0x5b8
    int m_unk650;                             // +0x650
    unsigned char m_pad654[0x04];             // +0x654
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
