#pragma once
#include <list>
#include <vector>
#include "XG/Api.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Eva/EmMath.h"

namespace XG {

namespace DynToon {
class DynToonRUController;
}  // namespace DynToon

namespace Eva {

class IEmColorFadeEngineHolder {
public:
    virtual ~IEmColorFadeEngineHolder() {}
    virtual void vf01() = 0;
    virtual void* CreateEngine(const char* name, const void* desc, void* arg) = 0;  // [2] +0x10
    virtual void DestroyEngine(void* engine) = 0;  // [3] +0x18

    static XGCORE_API IEmColorFadeEngineHolder* GetInstance();
};

class Skeleton;
class Model;
class AnimationSequencer;
struct EAN_HEADER;
class EmDrawContext;

}  // namespace Eva

// Havok command callbacks: RTTI names HavokCommandCallbackFunctor<Chara>
// (vtable 0x140f9c0e0, slot 0 folded with ~IHavokCommandCallbackFunctor).
class IHavokCommandCallbackFunctor {
public:
    virtual ~IHavokCommandCallbackFunctor() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
};

template <class T>
class HavokCommandCallbackFunctor : public IHavokCommandCallbackFunctor {
public:
    typedef void (T::*Callback)(void* arg);
    HavokCommandCallbackFunctor(T* object, Callback callback)
        : m_object(object), m_callback(callback), m_user(nullptr) {}
    virtual void vf01();
    virtual void vf02();

    T* m_object;          // +0x08
    Callback m_callback;  // +0x10
    void* m_user;         // +0x18
};

namespace Game {

const char* GetCharaNodeSlotName(int slot);  // sub_14028ff20 (GUESS: name)
const char* GetCharacterCode(int code);       // 0x14028ff60

namespace Common {

struct CharaWorld778;
struct CharaDataFile;
struct CharaSub798;
struct CharaRange7a8;
struct CharaPartModel;
struct CharaDataAttach;
class CharaAnimation;
class CharaPolyObj;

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
    virtual void vf05(float rate) = 0;  // [5] +0x28
    virtual void vf06() = 0;  // [6] +0x30
    virtual void vf07() = 0;  // [7] +0x38
    virtual void vf08() = 0;  // [8] +0x40
    virtual void vf09(XG::Eva::EmDrawContext* ctx) = 0;  // [9] +0x48 (QuestNpcModel: draw)
    virtual void vf10() = 0;  // [10] +0x50
    virtual void vf11() = 0;  // [11] +0x58
    virtual void vf12() = 0;  // [12] +0x60
    virtual void vf13(XG::Eva::EmDrawContext* ctx) = 0;  // [13] +0x68 (QuestNpcModel: draw shadow)
    virtual void vf14() = 0;  // [14] +0x70
    virtual void vf15() = 0;  // [15] +0x78
    virtual void vf16() = 0;  // [16] +0x80
    virtual void vf17() = 0;  // [17] +0x88
    virtual void vf18() = 0;  // [18] +0x90
    virtual void vf19() = 0;  // [19] +0x98
    virtual void vf20() = 0;  // [20] +0xa0
    virtual void vf21(int kind, int id, float blend, int flag) = 0;  // [21] +0xa8 (QuestNpcModel: play motion)
    virtual void vf22(short index) = 0;  // [22] +0xb0
    virtual void vf23() = 0;  // [23] +0xb8
    virtual void vf24(short index, void* resource) = 0;  // [24] +0xc0
    virtual void vf25(short index) = 0;  // [25] +0xc8
    virtual void vf26(int value) = 0;  // [26] +0xd0
    virtual void vf27() = 0;  // [27] +0xd8
    virtual void vf28() = 0;  // [28] +0xe0
    virtual int vf29() = 0;  // [29] +0xe8
    virtual int vf30() = 0;  // [30] +0xf0
    virtual int vf31() = 0;  // [31] +0xf8
    virtual int vf32() = 0;  // [32] +0x100
    virtual int vf33() = 0;  // [33] +0x108
    virtual void vf34(CharaWorld778* world) = 0;  // [34] +0x110
    virtual void vf35(CharaWorld778* world) = 0;  // [35] +0x118
    virtual void vf36(int value) = 0;  // [36] +0x120
    virtual void vf37() = 0;  // [37] +0x128
    virtual void vf38(int value) = 0;  // [38] +0x130
    virtual void vf39(int cluster) = 0;  // [39] +0x138
    virtual void vf40(int cluster, int fallback) = 0;  // [40] +0x140
    virtual void vf41(int cluster) = 0;  // [41] +0x148
    virtual void vf42(float ratio) = 0;  // [42] +0x150
    virtual void vf43() = 0;  // [43] +0x158
    virtual void vf44() = 0;  // [44] +0x160
    virtual void vf45() = 0;  // [45] +0x168
    virtual void vf46() = 0;  // [46] +0x170
    virtual void vf47() = 0;  // [47] +0x178
    virtual void vf48() = 0;  // [48] +0x180
    virtual void vf49(int group_mask) = 0;  // [49] +0x188
    virtual void vf50(void* arg, float value, int group_mask) = 0;  // [50] +0x190
    virtual void vf51(int group_mask, float value) = 0;  // [51] +0x198
    virtual void vf52(int value, int group_mask) = 0;  // [52] +0x1a0
    virtual void vf53() = 0;  // [53] +0x1a8
    virtual void vf54(int value, int group_mask) = 0;  // [54] +0x1b0
    virtual void vf55(int group_mask) = 0;  // [55] +0x1b8
    virtual void vf56() = 0;  // [56] +0x1c0
    virtual void vf57() = 0;  // [57] +0x1c8
    virtual void vf58(int costume, int arg, float blend) = 0;  // [58] +0x1d0
    virtual void vf59(const XG::Eva::EmVector& pos) = 0;  // [59] +0x1d8
    virtual void vf60(const XG::Eva::EmMatrix& rotation) = 0;  // [60] +0x1e0
    virtual void vf61(XG::Eva::EmVector& out) = 0;  // [61] +0x1e8
    virtual void vf62(XG::Eva::EmMatrix& out) = 0;  // [62] +0x1f0
    virtual void vf63(const XG::Eva::EmVector& local) = 0;  // [63] +0x1f8
    virtual int vf64(const char* node_name) = 0;  // [64] +0x200
    virtual int vf65(int slot) = 0;  // [65] +0x208
    virtual void vf66(XG::Eva::EmVector& out, int slot) = 0;  // [66] +0x210
    virtual void vf67(XG::Eva::EmVector& out, int node) = 0;  // [67] +0x218
    virtual void vf68(XG::Eva::EmQuat& out, int slot) = 0;  // [68] +0x220
    virtual void vf69(XG::Eva::EmQuat& out, int node) = 0;  // [69] +0x228
    virtual void vf70(XG::Eva::EmVector& out, int slot) = 0;  // [70] +0x230
    virtual void vf71(XG::Eva::EmVector& out, int node) = 0;  // [71] +0x238
    virtual void vf72(XG::Eva::EmMatrix& out, int slot) = 0;  // [72] +0x240
    virtual void vf73(XG::Eva::EmMatrix& out, int node) = 0;  // [73] +0x248
    virtual void vf74(XG::Eva::EmMatrix& out) = 0;  // [74] +0x250
    virtual void vf75(const XG::Eva::EmVector& value) = 0;  // [75] +0x258
    virtual XG::Eva::EmVector& vf76() = 0;  // [76] +0x260
    virtual void vf77(const XG::Eva::EmVector& value) = 0;  // [77] +0x268
    virtual void vf78() = 0;  // [78] +0x270
    virtual void vf79(const XG::Eva::EmVector& value) = 0;  // [79] +0x278
    virtual void vf80(int value) = 0;  // [80] +0x280
    virtual int vf81() = 0;  // [81] +0x288
    virtual XG::Eva::EmVector& vf82() = 0;  // [82] +0x290
    virtual void vf83(float speed) = 0;  // [83] +0x298
    virtual float vf84() = 0;  // [84] +0x2a0
    virtual float vf85() = 0;  // [85] +0x2a8
    virtual void vf86(int value) = 0;  // [86] +0x2b0
    virtual int vf87() = 0;  // [87] +0x2b8
    virtual void vf88(int a, int b) = 0;  // [88] +0x2c0
    virtual int vf89() = 0;  // [89] +0x2c8
    virtual int vf90() = 0;  // [90] +0x2d0
    virtual void vf91() = 0;  // [91] +0x2d8
    virtual void vf92(float a, float b, int enable, IChara* target, int bone,
                      XG::Eva::EmVector offset) = 0;  // [92] +0x2e0 (QuestNpcModel: look at)
    virtual void vf93() = 0;  // [93] +0x2e8
    virtual XG::Eva::EmVector& vf94() = 0;  // [94] +0x2f0
    virtual void vf95(const XG::Eva::EmQuat& value) = 0;  // [95] +0x2f8
    virtual XG::Eva::EmQuat& vf96() = 0;  // [96] +0x300
    virtual float vf97() = 0;  // [97] +0x308
    virtual float vf98() = 0;  // [98] +0x310
    virtual float vf99() = 0;  // [99] +0x318
    virtual void vf100(float value) = 0;  // [100] +0x320
    virtual float vf101() = 0;  // [101] +0x328
    virtual void vf102(int value) = 0;  // [102] +0x330
    virtual int vf103() = 0;  // [103] +0x338
    virtual CharaAnimation* vf104(short index) = 0;  // [104] +0x340
    virtual int vf105(short index) = 0;  // [105] +0x348
    virtual int vf106(short index) = 0;  // [106] +0x350
    virtual float vf107() = 0;  // [107] +0x358
    virtual void vf108() = 0;  // [108] +0x360
    virtual void vf109() = 0;  // [109] +0x368
    virtual void vf110(int slot, int group) = 0;  // [110] +0x370
    virtual void vf111(int index, int hidden) = 0;  // [111] +0x378
    virtual void* vf112() = 0;  // [112] +0x380
    virtual int vf113() = 0;  // [113] +0x388
    virtual void vf114(int index, void* arg) = 0;  // [114] +0x390
    virtual void vf115(int group, int id) = 0;  // [115] +0x398
    virtual void vf116() = 0;  // [116] +0x3a0
    virtual void vf117(int id) = 0;  // [117] +0x3a8
    virtual void vf118() = 0;  // [118] +0x3b0
    virtual void vf119(int value) = 0;  // [119] +0x3b8
    virtual void vf120(int value) = 0;  // [120] +0x3c0
    virtual int vf121() = 0;  // [121] +0x3c8
    virtual int vf122() = 0;  // [122] +0x3d0
    virtual void vf123() = 0;  // [123] +0x3d8
    virtual void vf124() = 0;  // [124] +0x3e0
    virtual CharaSub798* vf125(int index) = 0;  // [125] +0x3e8
    virtual void vf126(float value) = 0;  // [126] +0x3f0
    virtual void vf127(int index) = 0;  // [127] +0x3f8
    virtual CharaRange7a8* vf128(int index) = 0;  // [128] +0x400
    virtual float vf129(int index) = 0;  // [129] +0x408
    virtual void vf130(int a, int b) = 0;  // [130] +0x410 (vf118 passes 1, 0)
    virtual void vf131(int a, int b) = 0;  // [131] +0x418 (vf118 passes 1, 0)
    virtual void vf132() = 0;  // [132] +0x420
    virtual void vf133() = 0;  // [133] +0x428
    virtual void vf134() = 0;  // [134] +0x430
    virtual void vf135() = 0;  // [135] +0x438
    virtual int vf136(int which) = 0;  // [136] +0x440
    virtual void vf137() = 0;  // [137] +0x448
    virtual int vf138() = 0;  // [138] +0x450
    virtual void vf139(const XG::Eva::EmMatrix& world) = 0;  // [139] +0x458
    virtual XG::Eva::EmMatrix& vf140() = 0;  // [140] +0x460
    virtual void vf141() = 0;  // [141] +0x468
    virtual void vf142(unsigned int id, int material, int param, const float* values, int count) = 0;  // [142] +0x470
    virtual void vf143() = 0;  // [143] +0x478
    virtual void vf144() = 0;  // [144] +0x480
    virtual void vf145() = 0;  // [145] +0x488
    virtual void vf146() = 0;  // [146] +0x490
    virtual void vf147(const char* node_name, const CharaDataAttach* data, int index) = 0;  // [147] +0x498
    virtual void vf148() = 0;  // [148] +0x4a0
    virtual void vf149() = 0;  // [149] +0x4a8
    virtual void vf150(int value) = 0;  // [150] +0x4b0
    virtual void vf151() = 0;  // [151] +0x4b8
    virtual void vf152(const char* node_name) = 0;  // [152] +0x4c0
    virtual void vf153() = 0;  // [153] +0x4c8
    virtual void vf154(const char* node_name, const XG::Eva::EmVector& offset) = 0;  // [154] +0x4d0
    virtual unsigned int vf155() = 0;  // [155] +0x4d8
    virtual CharaPolyObj* vf156(int group, int index) = 0;  // [156] +0x4e0
    virtual void vf157() = 0;  // [157] +0x4e8
    virtual CharaPartModel* vf158(int group, int index) = 0;  // [158] +0x4f0
    virtual void vf159() = 0;  // [159] +0x4f8
    virtual void vf160(float value) = 0;  // [160] +0x500
    virtual void vf161(float value) = 0;  // [161] +0x508
    virtual short vf162() = 0;  // [162] +0x510
    virtual short vf163() = 0;  // [163] +0x518
    virtual XG::Eva::AnimationSequencer* vf164() = 0;  // [164] +0x520
    virtual void vf165() = 0;  // [165] +0x528
    virtual XG::Eva::Skeleton* vf166() = 0;  // [166] +0x530
    virtual XG::Eva::Skeleton* vf167() = 0;  // [167] +0x538
    virtual XG::DynToon::DynToonRUController* vf168(int index) = 0;  // [168] +0x540
    virtual void vf169() = 0;  // [169] +0x548
    virtual XG::Eva::EmVector vf170() = 0;  // [170] +0x550
    virtual void vf171(float value) = 0;  // [171] +0x558
    virtual void vf172() = 0;  // [172] +0x560
    virtual void vf173(int value) = 0;  // [173] +0x568
    virtual ~IChara() {}  // [174] +0x570
};

// Character resource (the constructor's owner argument).
struct CharaResourceParam;

// RTTI CharaResourceBase (vtable dat_140f9da88, 0x1a0 bytes): the character
// files a Chara is built from. GUESS: slot names.
struct CharaUnk30 {
    CharaUnk30();                                                  // sub_1402975b0
    virtual void Setup(const CharaResourceParam* param);           // [0] 0x140298300
    virtual void vf01();                                           // [1]
    virtual void SetFile(int slot, const char* path, int length);  // [2] 0x140298650
    virtual void Unload();                                         // [3] 0x140299490
    virtual void vf04();                                           // [4]
    virtual void Poll();                                           // [5] 0x140297ac0
    virtual ~CharaUnk30();                                         // [6] deleting 0x140297880

    void AddColorFade(void* const& engine);     // sub_14027abd0
    void RemoveColorFade(void* const& engine);  // sub_14027ad60
    void Release();                             // sub_140299840
    void* Func8090(int kind);                   // sub_140298090

    const CharaDataFile* m_data;                // +0x008
    unsigned char m_pad010[0x70];
    XG::Eva::Skeleton* m_skeletons[5];          // +0x080
    XG::Eva::Skeleton* m_unka8[4];              // +0x0a8
    int m_unkc8;                                // +0x0c8
    unsigned char m_pad0cc[0x04];
    int m_chara_code;                           // +0x0d0
    int m_unkd4;                                // +0x0d4 (vf28 passes it to slot 26)
    unsigned char m_pad0d8[0x24];
    int m_has_unka8;                            // +0x0fc
    unsigned char m_pad100[0x1c];
    int m_index;                                // +0x11c
    unsigned char m_pad120[0x40];
    int m_costume;                              // +0x160
    unsigned char m_pad164[0x08];
    int m_state16c;                             // +0x16c, 8 once loaded
    int m_instance_count;                       // +0x170
    unsigned char m_pad174[0x2c];
};

// Offset-addressed character data (owner +0x08). Zero offsets mean "absent".
struct CharaDataNodeOffset {
    float x, y, z;
    unsigned int name_offset;  // +0x0c
    const char* GetName() const { return name_offset ? reinterpret_cast<const char*>(this) + name_offset : nullptr; }
};

struct CharaDataAttach {
    unsigned char m_data[0x30];
    unsigned int name_offset;  // +0x30
    const char* GetName() const { return name_offset ? reinterpret_cast<const char*>(this) + name_offset : nullptr; }
};

template <class T>
struct CharaDataList {
    unsigned short unk0;
    unsigned short count;       // +0x02
    unsigned int items_offset;  // +0x04
    const T* Get(unsigned int i) const {
        if (i >= count) {
            return nullptr;
        }
        unsigned int offset = i * sizeof(T) + items_offset;
        return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};

struct CharaDataFile {
    unsigned char m_pad00[0x10];
    unsigned short body_shape_count;  // +0x10
    unsigned char m_pad12[0x0e];
    unsigned int body_shape_offset;   // +0x20
    unsigned char m_pad24[0x04];
    unsigned int attach_offset;       // +0x28
    signed char unk2c;                // +0x2c (vf32)
    unsigned char m_pad2d[0x03];
    float unk30;                      // +0x30
    float unk34;                      // +0x34
    unsigned char m_pad38[0x08];
    float unk40;                      // +0x40 (vf107)
};

// Element type of the +0x58 array (0x138 bytes, constructor 0x14028b4c0).
class CharaAnimation {
public:
    explicit CharaAnimation(void* resource);  // 0x14028b4c0
    virtual ~CharaAnimation() {}
    void Func8B690();  // sub_14028b690 (vf22)
    void FuncBA70(float rate);  // sub_14028ba70 (vf05)
    unsigned char m_pad008[0x20];
    int m_motion28;    // +0x028 motion id (QuestNpcModel compares it)
    unsigned char m_pad02c[0x14];
    float m_unk40;     // +0x040
    float m_blendRate44;  // +0x044 GUESS: name, set with the blend below
    unsigned char m_pad048[0x34];
    float m_blend7c;   // +0x07c GUESS: name, 0 to 1
    unsigned char m_pad080[0x4];
    float m_speed84;   // +0x084 (vf83/vf84; default 1.0f)
    unsigned char m_pad088[0x1c];
    unsigned char m_flagsa4;  // +0x0a4 (bit 0: vf05 forwards the rate; bit 2: finished)
    unsigned char m_pad0a5[0x8f];
    float m_unk134;    // +0x134 (vf85; default 1.0f)
};

// Element type of the +0x3c0 part array (0x1b0 bytes; the last four entries,
// +0x4b0, form a separate group). Members by address.
class CharaPolyObj {
public:
    CharaPolyObj();  // sub_14028bf00
    virtual ~CharaPolyObj() {}
    void FuncE700(XG::Eva::Skeleton* skeleton);          // sub_14028e700
    void FuncCB50(int value);                            // sub_14028cb50
    void FuncDBC0();                                     // sub_14028dbc0
    void FuncDA20();                                     // sub_14028da20
    void FuncDFC0(void* arg, CharaWorld778* world);      // sub_14028dfc0
    void FuncC440();                                     // sub_14028c440
    void FuncD9A0();                                     // sub_14028d9a0
    void FuncDD50();                                     // sub_14028dd50
    void FuncCC70(int node);                             // sub_14028cc70 (vf110)
    CharaPartModel* FuncD990();                          // sub_14028d990 (vf158; returns +0xe8)
    void FuncCB60();                                     // sub_14028cb60 (vf49)
    void FuncDFA0(void* arg, float value);               // sub_14028dfa0 (vf50)
    void FuncDDE0(float value);                          // sub_14028dde0 (vf51)
    void FuncE650(int value);                            // sub_14028e650 (vf52)
    void FuncE670(int value);                            // sub_14028e670 (vf54)
    void FuncDE00();                                     // sub_14028de00 (vf55)
    void FuncCB70(int cluster);                          // sub_14028cb70 (vf39)
    void FuncCBB0(int cluster);                          // sub_14028cbb0 (vf41)
    void FuncCBF0(int cluster, int fallback);            // sub_14028cbf0 (vf40)
    void FuncDF60(float ratio);                          // sub_14028df60 (vf42)
    void FuncDBD0();                                     // sub_14028dbd0 (vf43)
    void FuncE780();                                     // sub_14028e780 (vf118)
    unsigned char m_pad008[0x124];
    int m_unk12c;                                        // +0x12c (nonzero = active)
    unsigned char m_pad130[0x80];
};

struct CharaSub798 {
    ~CharaSub798();  // sub_1402901d0
    float Func0220();  // sub_140290220 (vf129)
};

// The +0x7a8 block as vf128 indexes it (0x14-byte elements; the constructor
// clears it as five pointers, so the real element type is unknown).
struct CharaRange7a8 {
    int m_data[5];
};

// What a part's +0xe8 points to (vf142 reads its skeleton).
struct CharaPartModel {
    void* m_unk0;
    XG::Eva::Skeleton* m_skeleton;  // +0x08
};

// Element of the ten-entry +0x370 array.
class CharaSub370 {
public:
    XG::Eva::Model* GetModel();  // sub_14029aee0 (vf111)
    float FuncC0C0(int index);   // sub_14029c0c0 (vf170)
    int FuncE010();              // sub_14029e010 (vf43; returns +0x104, GUESS: default cluster)
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;  // [4] +0x20 (vf28)
    virtual void vf05() = 0;
    virtual XG::DynToon::DynToonRUController* GetController() = 0;  // [6] +0x30
};

struct CharaBodyId {
    unsigned int raw;
    bool IsValid() const { return (raw & 0xffffff) != 0xffffff; }
};

// One 0xb0-byte body record of the physics world.
struct CharaWorldBody {
    unsigned char m_pad00[0x44];
    unsigned char m_flags44;  // bits 0-1 set while the body exists
    unsigned char m_pad45[0x2b];
    unsigned int m_id70;      // CharaBodyId of the live body
    unsigned char m_pad74[0x3c];
};

struct CharaWorld778 {
    void* AllocCommand(int kind);            // sub_1403030c0
    void Func86F0(CharaBodyId id, int arg);  // sub_1403086f0
    void Func8560(CharaBodyId id, int arg);  // sub_140308560
    void Func8870(CharaBodyId id, int arg);  // sub_140308870 (vf54/vf55)
    void Func8AD0(CharaBodyId id, const XG::Eva::EmVector* position);  // sub_140308ad0

    bool IsBodyValid(CharaBodyId id) const {
        unsigned int index = id.raw & 0xffffff;
        if (index == 0xffffff || index >= m_capacity28) {
            return false;
        }
        const CharaWorldBody& body = m_bodies20[index];
        return (body.m_flags44 & 3) && body.m_id70 == id.raw;
    }

    unsigned char m_pad000[0x20];
    CharaWorldBody* m_bodies20;      // +0x20
    unsigned int m_capacity28;       // +0x28
    unsigned char m_pad02c[0xa24];
    XG::Monitor m_monitor;  // +0xa50
};

// 0x60 bytes (the list head allocator asks for 0x70-byte nodes).
struct CharaListEntry570 {
    unsigned int unk0;
    CharaBodyId id;  // at node +0x14
    unsigned char m_pad08[0x4c];
    int m_unk54;     // at node +0x64 (vf55 passes it with the id)
    unsigned char m_pad58[0x08];
};

// Element of the +0x590 list (vf03: node +0x20 vector, +0x30/+0x34 floats).
struct CharaNodeBlend {
    int node;
    XG::Eva::EmVector value;
    float time;
    float rate;
};

// std::list<CharaNodeOffset> node: value at +0x10 (node index), +0x20 offset.
struct CharaNodeOffset {
    CharaNodeOffset(int node_, const XG::Eva::EmVector& offset_) : node(node_), offset(offset_) {}
    int node;
    XG::Eva::EmVector offset;
};

// A vector-like triple of pointers plus two ints (vf136 reads +0x18/+0x1c of
// the +0x738 instance; slot 137 writes +0x1c of the +0x7d8 one).
struct CharaSub738 {
    CharaSub738() : m_p0(nullptr), m_p1(nullptr), m_p2(nullptr), m_unk18(0), m_unk1c(0) {}
    ~CharaSub738();  // 0x1400577f0
    void* m_p0;
    void* m_p1;
    void* m_p2;
    int m_unk18;
    int m_unk1c;
};

// Load request passed to CharaUnk30 slot 0 (QuestNpcModel builds it on the
// stack). GUESS: names.
struct CharaResourceParam {
    CharaResourceParam(int chara, int costume)
        : m_chara00(chara), m_costume04(costume), m_unk08(0), m_unk0c(0x80), m_unk28(0), m_unk2c(0), m_unk30(0), m_unk34(-1), m_unk38(0),
          m_unk3c(-1) {}
    int m_chara00;
    int m_costume04;
    int m_unk08;
    int m_unk0c;
    std::vector<int> m_list10;
    int m_unk28;
    int m_unk2c;
    int m_unk30;
    int m_unk34;
    int m_unk38;
    int m_unk3c;
};

struct CharaSub758 {
    CharaSub758() : m_p0(nullptr), m_p1(nullptr), m_p2(nullptr), m_p3(nullptr) {}
    ~CharaSub758();  // sub_14027c9a0
    void* m_p0;
    void* m_p1;
    void* m_p2;
    void* m_p3;
};

// One queued material parameter (0x28 bytes; vf145 applies the list).
struct CharaMaterialParam {
    unsigned int slot;          // +0x00 model slot of the main skeleton
    int material;               // +0x04
    int param;                  // +0x08 EmShaderParamId
    std::vector<float> values;  // +0x10
};

// Start of a std::vector<CharaMaterialParam> (its capacity pointer is m_unk810).
struct CharaSub800 {
    CharaSub800() : m_begin(nullptr), m_end(nullptr) {}
    ~CharaSub800();  // sub_14027c8e0
    CharaMaterialParam* m_begin;
    CharaMaterialParam* m_end;
};

// Per-node matrix buffers (+0x658/+0x660); allocated without element construction.
struct CharaNodeMatrix {
    __m128 r[4];
};

struct CharaSub818 {
    CharaSub818();  // sub_14027c710
    int m_unk0;     // +0x000 (cleared by vf45)
    unsigned char m_data[0x1e0];
};

// Havok command record written after a 4-byte type tag (0x80000008).
struct CharaAttachCommand {
    CharaAttachCommand(CharaWorld778* world_, int index_, IHavokCommandCallbackFunctor* callback_,
                       const CharaDataAttach* data_)
        : world(world_), index(index_), callback(callback_), data(data_) {}
    CharaWorld778* world;
    int index;
    IHavokCommandCallbackFunctor* callback;
    const CharaDataAttach* data;
};
#pragma pack(push, 4)
struct CharaTaggedCommand {
    unsigned int tag;
    CharaAttachCommand body;
};
#pragma pack(pop)

// Global helpers the constructor consults (names are GUESSES).
struct CharaWorldOwner {
    unsigned char m_pad000[0x70];
    CharaWorld778* m_world;  // +0x70
};
extern std::vector<CharaWorldOwner*> g_chara_worlds;  // dat_141587a58

struct CharaCostumeEntry {
    unsigned char m_pad00[0x18];
    float unk18;  // +0x18
};
struct CharaCostumeTable {
    const CharaCostumeEntry* Find(int chara_code, int costume);  // sub_14085c850
};
struct CharaCostumeDb {
    CharaCostumeTable* GetTable();  // sub_14086a7d0
};
extern CharaCostumeDb* g_chara_costume_db;  // dat_141568308

struct CharaColorFadeDesc {
    int width;
    int height;
};

class Chara : public IChara {
public:
    Chara(CharaUnk30* owner, const XG::Eva::EmMatrix& world, int attach, int world_index);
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
    virtual int vf29();  // [29] +0xe8
    virtual int vf30();  // [30] +0xf0
    virtual int vf31();  // [31] +0xf8
    virtual int vf33();  // [33] +0x108
    virtual void vf36(int value);  // [36] +0x120
    virtual void vf37();  // [37] +0x128
    virtual XG::Eva::EmVector& vf76();  // [76] +0x260
    virtual void vf80(int value);  // [80] +0x280
    virtual int vf81();  // [81] +0x288
    virtual XG::Eva::EmVector& vf82();  // [82] +0x290
    virtual void vf86(int value);  // [86] +0x2b0
    virtual int vf87();  // [87] +0x2b8
    virtual void vf88(int a, int b);  // [88] +0x2c0
    virtual int vf89();  // [89] +0x2c8
    virtual int vf90();  // [90] +0x2d0
    virtual XG::Eva::EmVector& vf94();  // [94] +0x2f0
    virtual void vf95(const XG::Eva::EmQuat& value);  // [95] +0x2f8
    virtual XG::Eva::EmQuat& vf96();  // [96] +0x300
    virtual float vf97();  // [97] +0x308
    virtual float vf98();  // [98] +0x310
    virtual float vf99();  // [99] +0x318
    virtual void vf100(float value);  // [100] +0x320
    virtual float vf101();  // [101] +0x328
    virtual void vf102(int value);  // [102] +0x330
    virtual int vf103();  // [103] +0x338
    virtual void* vf112();  // [112] +0x380
    virtual int vf113();  // [113] +0x388
    virtual void vf119(int value);  // [119] +0x3b8
    virtual void vf120(int value);  // [120] +0x3c0
    virtual int vf121();  // [121] +0x3c8
    virtual int vf122();  // [122] +0x3d0
    virtual CharaSub798* vf125(int index);  // [125] +0x3e8
    virtual int vf138();  // [138] +0x450
    virtual XG::Eva::EmMatrix& vf140();  // [140] +0x460
    virtual unsigned int vf155();  // [155] +0x4d8
    virtual void vf160(float value);  // [160] +0x500
    virtual void vf161(float value);  // [161] +0x508
    virtual short vf162();  // [162] +0x510
    virtual short vf163();  // [163] +0x518
    virtual XG::Eva::AnimationSequencer* vf164();  // [164] +0x520
    virtual void vf171(float value);  // [171] +0x558
    virtual void vf173(int value);  // [173] +0x568
    virtual void vf58(int costume, int arg, float blend);  // [58] +0x1d0 apply_body_shape_log
    // #668 leaf slots
    virtual void vf22(short index);  // [22]
    virtual int vf32();  // [32]
    virtual void vf60(const XG::Eva::EmMatrix& rotation);  // [60]
    virtual int vf65(int slot);  // [65]
    virtual void vf68(XG::Eva::EmQuat& out, int slot);  // [68]
    virtual void vf70(XG::Eva::EmVector& out, int slot);  // [70]
    virtual void vf74(XG::Eva::EmMatrix& out);  // [74]
    virtual void vf75(const XG::Eva::EmVector& value);  // [75]
    virtual void vf77(const XG::Eva::EmVector& value);  // [77]
    virtual void vf79(const XG::Eva::EmVector& value);  // [79]
    virtual void vf83(float speed);  // [83]
    virtual float vf84();  // [84]
    virtual float vf85();  // [85]
    virtual CharaAnimation* vf104(short index);  // [104]
    virtual int vf105(short index);  // [105]
    virtual int vf106(short index);  // [106]
    virtual float vf107();  // [107]
    virtual void vf110(int slot, int group);  // [110]
    virtual void vf115(int group, int id);  // [115]
    virtual void vf126(float value);  // [126]
    virtual CharaRange7a8* vf128(int index);  // [128]
    virtual float vf129(int index);  // [129]
    virtual int vf136(int which);  // [136]
    virtual void vf139(const XG::Eva::EmMatrix& world);  // [139]
    virtual CharaPolyObj* vf156(int group, int index);  // [156]
    virtual CharaPartModel* vf158(int group, int index);  // [158]
    virtual XG::DynToon::DynToonRUController* vf168(int index);  // [168]
    virtual void vf72(XG::Eva::EmMatrix& out, int slot);  // [72]
    virtual void vf45();  // [45]
    virtual void vf137();  // [137]
    // #668 named members
    virtual void vf05(float rate);  // [5]
    virtual void vf06();  // [6]
    virtual void vf25(short index);  // [25]
    virtual void vf28();  // [28]
    virtual void vf34(CharaWorld778* world);  // [34]
    virtual void vf49(int group_mask);  // [49]
    virtual void vf50(void* arg, float value, int group_mask);  // [50]
    virtual void vf51(int group_mask, float value);  // [51]
    virtual void vf52(int value, int group_mask);  // [52]
    virtual void vf54(int value, int group_mask);  // [54]
    virtual void vf55(int group_mask);  // [55]
    virtual void vf63(const XG::Eva::EmVector& local);  // [63]
    virtual int vf64(const char* node_name);  // [64]
    virtual void vf111(int index, int hidden);  // [111]
    virtual void vf71(XG::Eva::EmVector& out, int node);  // [71]
    virtual void vf145();  // [145]
    virtual void vf147(const char* node_name, const CharaDataAttach* data, int index);  // [147]
    virtual void vf169();  // [169]
    virtual XG::Eva::EmVector vf170();  // [170]
    virtual void vf142(unsigned int id, int material, int param, const float* values, int count);  // [142]
    // #668 DynToon cluster members (#683 imports)
    virtual void vf39(int cluster);  // [39]
    virtual void vf40(int cluster, int fallback);  // [40]
    virtual void vf41(int cluster);  // [41]
    virtual void vf42(float ratio);  // [42]
    virtual void vf43();  // [43]
    virtual void vf24(short index, void* resource);  // [24]
    virtual void vf118();  // [118]
    virtual ~Chara();
    // Slots Chara overrides but that are not recovered yet; declared so that
    // the class is concrete for its creators (QuestNpcModel::CreateChara).
    void vf00() override;
    void vf02(float dt) override;
    void vf03(float dt) override;
    void vf04(float dt, int arg) override;
    void vf07() override;
    void vf08() override;
    void vf09(XG::Eva::EmDrawContext* ctx) override;
    void vf10() override;
    void vf11() override;
    void vf12() override;
    void vf13(XG::Eva::EmDrawContext* ctx) override;
    void vf14() override;
    void vf15() override;
    void vf16() override;
    void vf17() override;
    void vf18() override;
    void vf20() override;
    void vf21(int kind, int id, float blend, int flag) override;
    void vf23() override;
    void vf26(int value) override;
    void vf27() override;
    void vf44() override;
    void vf46() override;
    void vf47() override;
    void vf48() override;
    void vf53() override;
    void vf56() override;
    void vf57() override;
    void vf59(const XG::Eva::EmVector& pos) override;
    void vf62(XG::Eva::EmMatrix& out) override;
    void vf69(XG::Eva::EmQuat& out, int node) override;
    void vf73(XG::Eva::EmMatrix& out, int node) override;
    void vf78() override;
    void vf91() override;
    void vf92(float a, float b, int enable, IChara* target, int bone,                       XG::Eva::EmVector offset) override;
    void vf93() override;
    void vf108() override;
    void vf109() override;
    void vf123() override;
    void vf124() override;
    void vf130(int a, int b) override;
    void vf131(int a, int b) override;
    void vf132() override;
    void vf133() override;
    void vf134() override;
    void vf135() override;
    void vf141() override;
    void vf143() override;
    void vf144() override;
    void vf146() override;
    void vf148() override;
    void vf149() override;
    void vf150(int value) override;
    void vf151() override;
    void vf157() override;
    void vf159() override;
    void vf165() override;
    XG::Eva::Skeleton* vf167() override;
    void vf172() override;

private:
    void FuncHavok8A40(void* arg);  // sub_140288a40
    void Func99F0();                // sub_1402899f0
    void Func96B0();                // sub_1402896b0
    void Func9400(int index);       // sub_140289400 (vf118)
    void Func8930();                // sub_140288930 (vf118)
    void Func9AE0();                // sub_140289ae0 (vf118)
    void FuncAB50();                // sub_14028ab50 (vf118)
    void Func87D0();                // sub_1402887d0 (vf118)

    XG::Monitor m_monitor;                    // +0x008 (0x28B)
    CharaUnk30* m_unk30;                      // +0x030
    XG::Eva::Skeleton* m_skeleton;            // +0x038
    XG::Eva::Skeleton* m_unk40;               // +0x040 (secondary skeleton, vf06)
    XG::Eva::AnimationSequencer* m_obj48;     // +0x048
    XG::Eva::AnimationSequencer* m_obj50;     // +0x050
    CharaAnimation* m_arr58[0x63];            // +0x058..+0x370 (99 * 8 = 0x318)
    CharaSub370* m_arr370[10];                // +0x370
    CharaPolyObj* m_arr3c0[0x22];             // +0x3c0..+0x4d0 (34 * 8 = 0x110)
    int m_group_id4d0[4];                     // +0x4d0 (ids of m_arr3c0[30..33])
    int m_node_slot4e0[0x23];                 // +0x4e0 (node or socket index per slot)
    unsigned char m_pad56c[0x04];             // +0x56c
    std::list<CharaListEntry570> m_list570;   // +0x570 (0x10B)
    std::list<CharaNodeOffset> m_list580;     // +0x580 (0x10B)
    std::list<CharaNodeBlend> m_list590;      // +0x590 (0x10B)
    int m_unk5a0;                             // +0x5a0
    int m_unk5a4;                             // +0x5a4
    short m_anim_index5a8;                    // +0x5a8
    short m_unk5aa;                           // +0x5aa
    short m_sequencer_index5ac;               // +0x5ac
    int m_unk5b0;                             // +0x5b0
    int m_unk5b4;                             // +0x5b4
    unsigned int m_body_shape5b8;             // +0x5b8
    int m_unk5bc;                             // +0x5bc
    int m_unk5c0;                             // +0x5c0
    int m_unk5c4;                             // +0x5c4
    int m_unk5c8;                             // +0x5c8
    XG::Eva::EmMatrix m_world_matrix;         // +0x5d0
    XG::Eva::EmMatrix m_matrix610;            // +0x610
    int m_unk650;                             // +0x650
    CharaNodeMatrix* m_buf658;                // +0x658 (per skeleton node)
    CharaNodeMatrix* m_buf660;                // +0x660 (per skeleton node)
    XG::Eva::EmVector m_vec670[5];            // +0x670
    XG::Eva::EmVector m_vec6c0;               // +0x6c0
    XG::Eva::EmQuat m_quat6d0;                // +0x6d0
    XG::Eva::EmVector m_vec6e0;               // +0x6e0
    XG::Eva::EmVector m_vec6f0;               // +0x6f0
    XG::Eva::EmQuat m_quat700;                // +0x700
    void* m_unk710;                           // +0x710
    float m_unk718;                           // +0x718
    float m_unk71c;                           // +0x71c
    float m_unk720;                           // +0x720
    float m_unk724;                           // +0x724
    void* m_unk728;                           // +0x728
    int m_unk730;                             // +0x730
    int m_unk734;                             // +0x734
    CharaSub738 m_sub738;                     // +0x738 (0x20B)
    CharaSub758 m_sub758;                     // +0x758 (0x20B)
    CharaWorld778* m_world778;                // +0x778
    int m_unk780;                             // +0x780
    void* m_color_fade_engine;                // +0x788
    int m_unk790;                             // +0x790
    int m_unk794;                             // +0x794
    CharaSub798* m_arr798[2];                 // +0x798..+0x7a8
    void* m_unk7a8[5];                        // +0x7a8 (vf128 reads it as 2 * CharaRange7a8)
    float m_unk7d0;                           // +0x7d0
    CharaSub738 m_sub7d8;                     // +0x7d8 (0x20B)
    int m_attach7f8;                          // +0x7f8
    CharaSub800 m_sub800;                     // +0x800
    void* m_unk810;                           // +0x810
    CharaSub818 m_sub818;                     // +0x818
    float m_unk9fc;                           // +0x9fc
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
