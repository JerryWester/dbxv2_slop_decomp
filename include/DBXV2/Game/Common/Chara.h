#pragma once
#include <algorithm>
#include <list>
#include <unordered_map>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/CharaAttach.h"
#include "XG/Api.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Eva/EmMath.h"
#include "Eva/Skeleton.h"

namespace XG {

namespace DynToon {
class DynToonRUController;
}  // namespace DynToon

namespace Eva {

class IEmColorFadeEngine;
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
class Animation;
class EmMaterialContainer;
struct EAN_HEADER;
class EmDrawContext;
class EmCamera;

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
    // Really (world, argument, data) as in XG/HavokCommand.h; the map files that
    // use this template still give callbacks of the older reading.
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
struct CharaDataPart;
struct CharaDataPartSet;
struct CharaDataPartVariant;
struct CharaColor;
struct CharaResourceBase;
class ModelPartSet;
struct CharaModelSpec;
struct ToonFlags;
class AttachResource;
class CharaSub370;
class ModelPartResource;

// How slots 7 and 8 choose the detail level of the model. GUESS: names.
struct CharaLodParam {
    const XG::Eva::EmCamera* camera;  // +0x00
    float interval;                   // +0x08 seconds between two checks
    float distance[3];                // +0x0c where levels 1 to 3 begin (slot 7)
    int flags;                        // +0x18 load flags; bits 1-3 name the level (slot 8)
};

// Pure interface: 174 virtuals (all purecall in the IChara vtable 0x140f9b580)
// followed by the virtual destructor in slot 174. Unrecovered slots keep
// placeholder signatures.
class IChara {
public:
    virtual void vf00(CharaResourceBase* owner) = 0;  // [0] +0x0
    virtual void vf01(float dt, int arg) = 0;  // [1] +0x8
    virtual void vf02(float dt) = 0;  // [2] +0x10
    virtual void vf03(float dt) = 0;  // [3] +0x18
    virtual void vf04(float dt, int arg) = 0;  // [4] +0x20
    virtual void vf05(float rate) = 0;  // [5] +0x28
    virtual void vf06() = 0;  // [6] +0x30
    virtual int vf07(const CharaLodParam& param, float dt) = 0;  // [7] +0x38
    virtual int vf08(const CharaLodParam& param, float dt) = 0;  // [8] +0x40
    virtual void vf09(XG::Eva::EmDrawContext* ctx) = 0;  // [9] +0x48 (QuestNpcModel: draw)
    virtual void vf10(XG::Eva::EmDrawContext* ctx) = 0;  // [10] +0x50
    virtual void vf11(XG::Eva::EmDrawContext* ctx) = 0;  // [11] +0x58
    virtual void vf12(XG::Eva::EmDrawContext* ctx) = 0;  // [12] +0x60
    virtual void vf13(XG::Eva::EmDrawContext* ctx) = 0;  // [13] +0x68 (QuestNpcModel: draw shadow)
    virtual void vf14(XG::Eva::EmDrawContext* ctx) = 0;  // [14] +0x70
    virtual void vf15(XG::Eva::EmDrawContext* ctx) = 0;  // [15] +0x78
    virtual void vf16(XG::Eva::EmDrawContext* ctx) = 0;  // [16] +0x80
    virtual void vf17(XG::Eva::EmDrawContext* ctx) = 0;  // [17] +0x88
    virtual void vf18(XG::Eva::EmDrawContext* ctx) = 0;  // [18] +0x90
    virtual void vf19() = 0;  // [19] +0x98
    virtual void vf20(short index, const CharaAnimation::PlayParameter& play, int flag) = 0;  // [20] +0xa0
    virtual void vf21(short index, int id, float frame, int flag) = 0;  // [21] +0xa8 (QuestNpcModel: play motion)
    virtual void vf22(short index) = 0;  // [22] +0xb0
    virtual void vf23() = 0;  // [23] +0xb8
    virtual void vf24(short index, void* resource) = 0;  // [24] +0xc0
    virtual void vf25(short index) = 0;  // [25] +0xc8
    virtual void vf26(int value) = 0;  // [26] +0xd0
    virtual void vf27(int value, int a, int b) = 0;  // [27] +0xd8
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
    virtual void vf47(void* arg) = 0;  // [47] +0x178
    virtual void vf48(void* arg, int group_mask) = 0;  // [48] +0x180
    virtual void vf49(int group_mask) = 0;  // [49] +0x188
    virtual void vf50(void* arg, float value, int group_mask) = 0;  // [50] +0x190
    virtual void vf51(int group_mask, float value) = 0;  // [51] +0x198
    virtual void vf52(int value, int group_mask) = 0;  // [52] +0x1a0
    virtual void vf53(int value, int group_mask) = 0;  // [53] +0x1a8
    virtual void vf54(int value, int group_mask) = 0;  // [54] +0x1b0
    virtual void vf55(int group_mask) = 0;  // [55] +0x1b8
    virtual int vf56() = 0;  // [56] +0x1c0
    virtual void vf57(const char* name, const CharaColor* colors, int enable) = 0;  // [57] +0x1c8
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
    virtual void vf91(int index, float value, int flags) = 0;  // [91] +0x2d8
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
    virtual int vf108(const XG::Eva::EmCamera* camera, float scale, int fixed, int near_slot) = 0;  // [108] +0x360
    virtual void vf109(unsigned int index, CharaSub370* model) = 0;  // [109] +0x368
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
    virtual void vf123(int index, void* resource) = 0;  // [123] +0x3d8
    virtual void vf124(int index, int id, float a, int kind, float b, int c, float frame) = 0;  // [124] +0x3e0
    virtual CharaSub798* vf125(int index) = 0;  // [125] +0x3e8
    virtual void vf126(float value) = 0;  // [126] +0x3f0
    virtual void vf127(int index) = 0;  // [127] +0x3f8
    virtual CharaRange7a8* vf128(int index) = 0;  // [128] +0x400
    virtual float vf129(int index) = 0;  // [129] +0x408
    virtual void vf130(int enable, const char* filter) = 0;  // [130] +0x410 (vf118 passes 1, 0)
    virtual void vf131(int enable, const char* filter) = 0;  // [131] +0x418 (vf118 passes 1, 0)
    virtual void vf132(int color, int enable, const char* filter) = 0;  // [132] +0x420
    virtual void vf133(int type, const int* id) = 0;  // [133] +0x428
    virtual void vf134() = 0;  // [134] +0x430
    virtual void vf135(int value) = 0;  // [135] +0x438
    virtual int vf136(int which) = 0;  // [136] +0x440
    virtual void vf137() = 0;  // [137] +0x448
    virtual int vf138() = 0;  // [138] +0x450
    virtual void vf139(const XG::Eva::EmMatrix& world) = 0;  // [139] +0x458
    virtual XG::Eva::EmMatrix& vf140() = 0;  // [140] +0x460
    virtual void vf141() = 0;  // [141] +0x468
    virtual void vf142(unsigned int id, int material, int param, const float* values, int count) = 0;  // [142] +0x470
    virtual void vf143(unsigned int id, int material, int param, int count) = 0;  // [143] +0x478
    virtual void vf144() = 0;  // [144] +0x480
    virtual void vf145() = 0;  // [145] +0x488
    virtual void vf146(float dt, int flag) = 0;  // [146] +0x490
    virtual void vf147(const char* node_name, const CharaDataAttach* data, int index) = 0;  // [147] +0x498
    virtual void vf148(const char* node_name, int index) = 0;  // [148] +0x4a0
    virtual void vf149() = 0;  // [149] +0x4a8
    virtual void vf150(int value) = 0;  // [150] +0x4b0
    virtual void vf151(const char* node_name, const XG::Eva::EmVector& offset) = 0;  // [151] +0x4b8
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
    virtual int vf172() = 0;  // [172] +0x560
    virtual void vf173(int value) = 0;  // [173] +0x568
    virtual ~IChara() {}  // [174] +0x570
};

// Character resource (the constructor's owner argument).
struct CharaResourceParam;

// Load request passed to CharaResourceBase slot 0 (QuestNpcModel builds it on the
// stack). GUESS: names.
struct CharaResourceParam {
    CharaResourceParam(int chara = -1, int costume = 0, int flags = 0)
        : m_chara00(chara), m_costume04(costume), m_unk08(flags), m_unk0c(0x80), m_unk28(0), m_unk2c(0), m_unk30(0), m_unk34(-1), m_unk38(0),
          m_unk3c(-1) {}
    int m_chara00;
    int m_costume04;
    int m_unk08;                // quality of the models; 0x400: several Chara share the resource
    int m_unk0c;                // request flags of the files
    std::vector<int> m_list10;  // part sets to load
    int m_unk28;                // not 0: an avatar wears all parts of m_costume04
    int m_unk2c;                // not 0: loads part set 0x122 too
    int m_unk30;
    int m_unk34;
    int m_unk38;                // not 0: takes the sound banks of m_unk3c
    int m_unk3c;
};

// The character files a Chara is built from (named by the RTTI, vtable
// dat_140f9da88, 0x1a0 bytes). GUESS: slot names.
struct CharaResourceBase {
    CharaResourceBase();                                           // sub_1402975b0
    virtual void Setup(const CharaResourceParam* param);           // [0] 0x140298300
    virtual void vf01(int flags, int arg);                         // [1] loads the model of a detail level
    virtual void SetFile(int slot, const char* path, int length);  // [2] 0x140298650
    virtual void Unload();                                         // [3] 0x140299490
    virtual void vf04(int index);                                  // [4] resets one of slot 2's files
    virtual void Poll();                                           // [5] 0x140297ac0
    virtual ~CharaResourceBase();                                  // [6] deleting 0x140297880

    // For the materials of all part sets.
    int AddColorFade(XG::Eva::IEmColorFadeEngine* const& engine);     // 0x14027abd0
    int RemoveColorFade(XG::Eva::IEmColorFadeEngine* const& engine);  // 0x14027ad60
    void Release();                             // sub_140299840
    void* Func8090(int kind);                   // sub_140298090
    void* Func8140();                           // 0x140298140 the animations of the lips
    ModelPartSet* Func8150(int index);          // sub_140298150
    int Func7910(int index, CharaSub370** models);  // sub_140297910 (vf26)
    int Func79E0(int index, CharaSub370** models, int a, int b);  // sub_1402979e0 (vf27)
    const CharaModelSpec* FindModelSpec();      // 0x1402980b0 the row of the character in char_model_spec.cms
    const void* GetAmkFile();                   // 0x1402980f0
    int GetSoundBank(int plain);                // 0x140298240
    int GetVoiceBank(int plain);                // 0x1402982a0
    void LoadLipAnimation(int chara);           // 0x1402986b0
    void LoadAmkFile();                         // 0x140298b20
    void LoadSoundBank(int bank);               // 0x140298d30, below 0: the one of the fighter
    void LoadVoiceBank(int bank);               // 0x140298f90, only declared
    void ReleaseSoundBanks();                   // 0x140299770

    enum State {
        STATE_EMPTY = 0,
        STATE_LOAD = 1,           // the first files
        STATE_CHANGE_LOD = 2,     // the skeleton of another level of detail
        STATE_WAIT = 3,           // the models, motions and sounds
        STATE_CHANGE_WAIT = 4,
        STATE_SKELETON = 5,
        STATE_CHANGE_SKELETON = 6,
        STATE_CHANGE_FINISH = 7,  // releases the models of the old level
        STATE_LOADED = 8,
        STATE_UNLOAD_LATER = 9,   // once the last Chara is gone
    };

private:
    struct PartLoad;
    struct AttachLoad;

    void ChangePartQuality();        // both expanded in Poll
    void ChangeAvatarPartQuality();
    int IsLoaded();                  // 0x140299860
    int CreateSkeletons();           // 0x1402999b0
    int CreateAvatarParts();         // 0x140299ac0
    int CreateParts();               // 0x14029a120
    void FindAttachments(std::vector<AttachLoad>* out, ModelPartSet* set, int quality, int request);  // 0x14029a4d0
    void GetAvatarPart(PartLoad* out, unsigned int part, int quality, int request);                   // 0x14029a700

public:
    const CharaDataFile* m_data;                // +0x008
    Battle::CharacterFileTable m_files;         // +0x010
    std::unordered_map<int, ModelPartSet*> m_part_sets;  // +0x030 by number, owned
    ModelPartSet* m_extra_parts;                // +0x070 part set 0x122, GUESS: what m_unk40 of Chara moves
    XG::Eva::Skeleton* m_default_skeleton;      // +0x078 when no level is wanted
    XG::Eva::Skeleton* m_skeletons[4];          // +0x080 one per level of detail
    XG::Eva::Skeleton* m_default_unka0;         // +0x0a0
    XG::Eva::Skeleton* m_unka8[4];              // +0x0a8
    int m_unkc8;                                // +0x0c8 number of the fighter, -1: none; avatars: the entry
    unsigned char m_pad0cc[0x04];
    CharaResourceParam m_param;                 // +0x0d0 of Setup
    // Older names of two members of m_param that MainSystem.cpp still uses.
    __declspec(property(get = GetCharaCode)) int m_chara_code;
    __declspec(property(get = GetCostume)) int m_unkd4;
    int GetCharaCode() const { return m_param.m_chara00; }
    int GetCostume() const { return m_param.m_costume04; }
    int m_quality;                              // +0x110 flags of the models
    int m_request;                              // +0x114
    int m_wanted_lod;                           // +0x118
    int m_index;                                // +0x11c level of detail of the models
    short m_colors120[0x20];                    // +0x120 color of each set (vf131), -1: none
    int m_costume;                              // +0x160
    int m_sound_bank;                           // +0x164 -1: none
    int m_voice_bank;                           // +0x168 -1: none
    int m_state16c;                             // +0x16c State, 8 once loaded
    int m_instance_count;                       // +0x170
    XG::Monitor m_monitor;                      // +0x178
};
// The name of this class before its RTTI name was known. MainSystem.cpp,
// Mob.cpp and QuestNpcModel.cpp still use it.
typedef CharaResourceBase CharaUnk30;

// Offset-addressed character data (owner +0x08). Zero offsets mean "absent".
struct CharaDataNodeOffset {
    float x, y, z;
    unsigned int name_offset;  // +0x0c
    const char* GetName() const { return name_offset ? reinterpret_cast<const char*>(this) + name_offset : nullptr; }
};

// A body of the physics world that hangs on a node.
struct CharaDataAttach {
    enum Shape { SHAPE_BOX = 0, SHAPE_SPHERE = 1, SHAPE_CYLINDER = 2, SHAPE_CAPSULE = 3 };

    int unk00;            // to the body info, +0x10; GUESS: collision filter
    short shape;          // +0x04
    unsigned char m_pad06[0x06];
    float offset[3];      // +0x0c from the node
    float rotation[3];    // +0x18 radians; turns about x first, then y, then z
    float size[3];        // +0x24 the edges of a box; else the radius and the height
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

// The colors of a toon material (0x50 bytes).
struct CharaColor {
    CharaColor() {
        lines[0].Set(0.0f, 0.0f, 0.0f, 1.0f);
        lines[1].Set(0.0f, 0.0f, 0.0f, 1.0f);
        lines[2].Set(0.0f, 0.0f, 0.0f, 1.0f);
        lines[3].Set(0.0f, 0.0f, 0.0f, 1.0f);
        unk40.v = _mm_setzero_ps();
    }
    XG::Eva::EmColor lines[4];  // +0x00 one per toon line
    XG::Eva::EmTuple unk40;     // +0x40
};

// The colors a group of materials can have.
struct CharaColorSet {
    unsigned int name_offset;    // +0x00
    unsigned char m_pad04[0x06];
    unsigned short count;        // +0x0a
    unsigned int colors_offset;  // +0x0c

    const char* GetName() const { return name_offset ? reinterpret_cast<const char*>(this) + name_offset : nullptr; }
    const CharaColor* GetColor(unsigned int i) const {
        if (i >= count) {
            return nullptr;
        }
        unsigned int offset = i * sizeof(CharaColor) + colors_offset;
        return offset ? reinterpret_cast<const CharaColor*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};

// The part sets of another body part that a part can be worn with.
struct CharaDataPartLink {
    unsigned short part;       // +0x00 the other body part
    unsigned short set_count;  // +0x02
    unsigned int sets_offset;  // +0x04

    int GetSet(unsigned int i) const {
        if (i >= set_count) {
            return -1;
        }
        unsigned int offset = i * 4 + sets_offset;
        return *(offset ? reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + offset) : nullptr);
    }
};

// An accessory of a part (0x48 bytes).
struct CharaDataPartVariant {
    enum {
        FLAG_ALWAYS = 1 << 2,  // GUESS: an avatar shows it on parts of other sets too
    };

    unsigned char m_pad00[0x18];
    unsigned int flags;         // +0x18
    unsigned char m_pad1c[0x26];
    unsigned short link_count;  // +0x42
    unsigned int links_offset;  // +0x44

    const CharaDataPartLink* GetLink(unsigned int i) const {
        if (i >= link_count) {
            return nullptr;
        }
        unsigned int offset = i * 8 + links_offset;
        return offset ? reinterpret_cast<const CharaDataPartLink*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};
static_assert(sizeof(CharaDataPartVariant) == 0x48, "file format");

// A part of a part set: its model, the colors its materials take and what it
// can be worn with.
struct CharaDataPart {
    const CharaDataPartVariant* GetVariant(unsigned int i) const {
        if (i >= variant_count) {
            return nullptr;
        }
        unsigned int offset = i * 0x48 + variants_offset;
        return offset ? reinterpret_cast<const CharaDataPartVariant*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    const CharaDataPartLink* GetLink(unsigned int i) const {
        if (i >= link_count) {
            return nullptr;
        }
        unsigned int offset = i * 8 + links_offset;
        return offset ? reinterpret_cast<const CharaDataPartLink*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    short model;                 // +0x00 negative: none
    unsigned char m_pad02[0x10];
    unsigned short color_count;  // +0x12
    unsigned int colors_offset;  // +0x14 pairs of color set and color
    unsigned int flags;          // +0x18
    unsigned char m_pad1c[0x2e];
    unsigned short variant_count;  // +0x4a
    unsigned int variants_offset;  // +0x4c
    unsigned char m_pad50[0x02];
    unsigned short link_count;   // +0x52
    unsigned int links_offset;   // +0x54

    short GetColorSet(unsigned int i) const {
        if (i >= color_count) {
            return -1;
        }
        return *At(i * 4 + colors_offset);
    }
    short GetColor(unsigned int i) const {
        if (i >= color_count) {
            return -1;
        }
        return *At(i * 4 + 2 + colors_offset);
    }

private:
    const short* At(unsigned int offset) const {
        return offset ? reinterpret_cast<const short*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};

struct CharaDataPartSet {
    unsigned char m_pad00[0x14];
    unsigned short part_count;       // +0x14
    unsigned short variant_count;    // +0x16
    unsigned int part_offset;        // +0x18
    unsigned int variants_offset;    // +0x1c accessories of no part

    const CharaDataPartVariant* GetVariant(unsigned int i) const {
        if (i >= variant_count) {
            return nullptr;
        }
        unsigned int offset = i * 0x48 + variants_offset;
        return offset ? reinterpret_cast<const CharaDataPartVariant*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    const CharaDataPart* GetPart(unsigned int i) const {
        if (i >= part_count) {
            return nullptr;
        }
        const unsigned int* table =
            part_offset ? reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + part_offset) : nullptr;
        unsigned int offset = table[i];
        return offset ? reinterpret_cast<const CharaDataPart*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};

struct CharaDataFile {
    template <class T>
    const T* At(unsigned int offset) const {
        return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    const CharaDataPartSet* GetPartSet(unsigned int i) const {
        if (part_set_offset == 0 || i >= part_set_count) {
            return nullptr;
        }
        const unsigned int* table =
            part_set_offset ? reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + part_set_offset) : nullptr;
        unsigned int offset = table[i];
        return offset ? reinterpret_cast<const CharaDataPartSet*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    const CharaColorSet* GetColorSet(unsigned int i) const {
        if (i >= color_set_count) {
            return nullptr;
        }
        return At<CharaColorSet>(At<unsigned int>(color_set_offset)[i]);
    }

    const CharaDataList<CharaDataNodeOffset>* GetBodyShape(unsigned int i) const {
        if (i >= body_shape_count) {
            return nullptr;
        }
        return At<CharaDataList<CharaDataNodeOffset>>(At<unsigned int>(body_shape_offset)[i]);
    }

    unsigned char m_pad00[0x0c];
    unsigned short part_set_count;    // +0x0c
    unsigned short color_set_count;   // +0x0e
    unsigned short body_shape_count;  // +0x10
    unsigned char m_pad12[0x06];
    unsigned int part_set_offset;     // +0x18
    unsigned int color_set_offset;    // +0x1c
    unsigned int body_shape_offset;   // +0x20
    unsigned char m_pad24[0x04];
    unsigned int attach_offset;       // +0x28
    signed char unk2c;                // +0x2c (vf32)
    signed char unk2d;                // +0x2d (Menu::CharacterPart compares both)
    unsigned char m_pad2e[0x02];
    float unk30;                      // +0x30
    float unk34;                      // +0x34
    float unk38;                      // +0x38
    unsigned char m_pad3c[0x04];
    float unk40;                      // +0x40 (vf107)
    float unk44;                      // +0x44 (vf108)
};

// A file with the lip movements of the lines a character speaks. GUESS: names.
struct CharaLipKey {
    short frame;              // from here on, counted from 1
    signed char mouth;        // +0x02, 0 to 5, 0: closed
    signed char expression;   // +0x03
};

struct CharaLipFile;

struct CharaLipLine {
    const CharaLipKey* sub_1402c5490(const CharaLipFile* file) const;  // the keys of the line

    int frame_num;  // +0x00
    int key_num;    // +0x04
    unsigned char m_unk08[0x04];
    unsigned int keys;  // +0x0c offset in the file, 0 for none
};
static_assert(sizeof(CharaLipLine) == 0x10, "0x1402903b0 indexes them");

struct CharaLipFile {
    const CharaLipLine* sub_1402c5470() const;  // the lines

    unsigned char m_unk00[0x14];
    int line_num;  // +0x14
    unsigned int lines;  // +0x18 offset
};

// Moves the lips of a character: plays one line of a CharaLipFile and blends
// from one shape of the face to the next. The animation of a shape is
// mouth + 6 * expression. BattleEventMob_LipAnimation and _LipEndFacial use
// it. GUESS: names of the fields.
struct CharaSub798 {
    enum {
        MOUTH_NUM = 6,
        FLAG_KEEP = 1,  // the last shape stays after the end of the line
    };

    CharaSub798(void* animations, void* resource);  // 0x140290110, an EAN_HEADER and a CharaLipFile
    ~CharaSub798();                                 // 0x1402901d0
    float Func0220();                               // 0x140290220 (vf129), the frame of the line, 0 without one
    int Func0230();                                 // 0x140290230 (vf02), whether a line plays
    void Func0240(XG::Eva::AnimationSequencer* sequencer);  // 0x140290240 (vf124), starts from this pose
    void Func0280(float frame);                     // 0x140290280 (vf124), goes to a frame of the line
    void Func0290(int id);                          // 0x140290290 (vf124), starts a line, stops with a negative one
    // The animation that is shown after the end of the line, and how fast it
    // comes; 0.15 when not positive.
    void Func02E0(int animation, float speed);      // 0x1402902e0 (LipEndFacial)
    void Func0340(float value);                     // 0x140290340 (vf124), speed of a blend, 0 to 1; 0.4 for 0
    void Func0370(float value);                     // 0x140290370 (vf124), the same for a closed mouth; 0.15 for 0
    void Func03A0(int kind);                        // 0x1402903a0 (vf124), the mouth to show instead of a closed one
    void Func03B0(float dt);                        // 0x1402903b0 (vf02), in seconds
    int Func0720(unsigned short id);                // 0x140290720, length of a line in frames
    // The key that holds at a frame. Looks from the key hint on, or
    // everywhere for -1.
    int FindKey(const CharaLipLine* line, float frame, int hint);  // 0x140290760
    XG::Eva::AnimationSequencer* GetSequencer();    // 0x140098f00 (returns +0x08)

    void Reset();
    int GetExpression(int id, float frame);
    int GetMouth(int id, float frame);

    int m_unk00;                                    // +0x00, FLAG_KEEP
    XG::Eva::AnimationSequencer* m_current08;
    XG::Eva::AnimationSequencer* m_previous10;      // the pose the blend starts from
    float m_blend18;                                // 0 to 1
    int m_unk1c;                                    // 2, not read here
    const CharaLipFile* m_file20;
    signed char m_lastExpression28;
    signed char m_expression29;
    signed char m_lastMouth2a;
    signed char m_mouth2b;
    int m_unk2c;                                    // -1, like the next three not read here
    float m_unk30;
    int m_unk34;
    float m_unk38;
    int m_shape3c;                                  // shown without a line: mouth + 6 * expression
    int m_line40;                                   // -1: none
    float m_frame44;
    float m_speed48;                                // of a blend, per 1/30 second
    int m_isOver4c;                                 // the line has ended, the last shape still blends
    int m_closedMouth50;
    float m_closedSpeed54;
    int m_endAnimation58;                           // -1: none
    float m_endSpeed5c;
};
static_assert(sizeof(CharaSub798) == 0x60, "Chara::vf123 allocation size");

// The +0x7a8 block as vf128 indexes it (0x14-byte elements; the constructor
// clears it as five pointers, so the real element type is unknown).
struct CharaRange7a8 {
    int id;      // +0x00
    float unk04;
    int kind;    // +0x08
    float unk0c;
    int unk10;
};

// A body of the physics world that belongs to a part.
struct CharaBodyId {
    unsigned int raw;
    bool IsValid() const { return (raw & 0xffffff) != 0xffffff; }
};

// What a part's +0xe8 points to (vf142 reads its skeleton).
struct CharaPartModel {
    void* m_unk0;
    XG::Eva::Skeleton* m_skeleton;  // +0x08
};

// 12 bytes a model hands to its slot 7 (vf133).
// What Scene draws a model into (vf133 to vf135). GUESS: name.
struct CharaSubBufferLink {
    unsigned char m_pad00[0x08];
    int m_unk08;
    int m_id0c;  // index of the sub buffer, -1: none
};

// Element of the ten-entry +0x370 array.
class CharaSub370 {
public:
    XG::Eva::Model* GetModel();  // sub_14029aee0 (vf111)
    XG::Eva::Skeleton* GetSkeleton();  // sub_14029aee0 too (vf47: an accessory has a skeleton there)
    float FuncC0C0(int index);   // sub_14029c0c0 (vf170)
    XG::Eva::AnimationSequencer* GetSequencer();  // sub_14029df60 (returns +0x78)
    const ToonFlags& FuncDF70();              // sub_14029df70 (vf133)
    CharaSubBufferLink* FuncDFB0(int kind);        // sub_14029dfb0 (vf133)
    void FuncE370();                               // sub_14029e370 (vf134)
    void FuncC000(std::list<CharaSub370*>* out);   // sub_14029c000 (vf47)
    void FuncE0E0(XG::Eva::Model* model, void* arg);  // sub_14029e0e0 (vf47)
    int FuncAE80();                                // sub_14029ae80 (returns +0x21c)
    int FuncE060();                                // sub_14029e060 (vf04)
    int FuncDFA0();                                // sub_14029dfa0 (vf04)
    int FuncDF90();                                // sub_14029df90 (returns +0x108): bits of the parts it covers
    int FuncE000();                                // sub_14029e000 (returns +0x10c): bits of the parts it hides
    int FuncC0D0();                                // sub_14029c0d0: flags of the file
    int FuncE010();              // sub_14029e010 (vf43; returns +0x104, GUESS: default cluster)
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;  // [4] +0x20 (vf28)
    virtual void vf05() = 0;
    virtual XG::DynToon::DynToonRUController* GetController() = 0;  // [6] +0x30
    virtual void vf07(const ToonFlags* info) = 0;  // [7] +0x38 (vf133)

    unsigned char m_pad008[0x210];
    int m_part_set218;  // +0x218 index of its part set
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
    // Where a body is, how it is turned and how fast it goes there.
    void Func8B70(CharaBodyId id, const XG::Eva::EmMatrix* rotation);  // sub_140308b70 (vf146)
    void Func88B0(CharaBodyId id, const XG::Eva::EmVector* linear, const XG::Eva::EmVector* angular);  // sub_1403088b0 (vf146)
    void Func82D0(CharaBodyId id, const XG::Eva::EmVector* position, const XG::Eva::EmQuat* rotation,
                  float time);               // sub_1403082d0 (vf146)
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
    CharaListEntry570(int node_, CharaBodyId id_, const __m128 (&rows)[4], int index_, int unk54_) : node(node_), id(id_) {
        for (int i = 0; i < 4; ++i) {
            offset.r[i] = rows[i];
        }
        index = index_;
        m_unk54 = unk54_;
    }

    int node;                  // node of the skeleton it hangs on
    CharaBodyId id;            // at node +0x14
    unsigned char m_pad08[0x08];
    XG::Eva::EmMatrix offset;  // at node +0x20 relative to the node
    int index;                 // at node +0x60 the attachment (vf148)
    int m_unk54;               // at node +0x64 (vf55 passes it with the id)
    unsigned char m_pad58[0x08];
};

// Element of the +0x590 list (vf03: node +0x20 vector, +0x30/+0x34 floats).
struct CharaNodeBlend {
    CharaNodeBlend(int node_, const XG::Eva::EmVector& value_, float rate_) : node(node_), value(value_), time(0.0f), rate(rate_) {}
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
    CharaSub738() : m_unk18(0), m_unk1c(0) {}
    // Whether the list holds a value. GUESS: name.
    bool Has(int value) const { return m_list.end() != std::find(m_list.begin(), m_list.end(), value); }

    std::vector<int> m_list;
    int m_unk18;
    int m_unk1c;
};

// How the materials of the models are drawn, and two values of the root.
struct CharaSub758 {
    typedef std::unordered_map<int, int> MaterialGroups;  // material -> Group bits

    // The passes that draw a material.
    enum Group {
        GROUP_DEPTH = 0x01,
        GROUP_DEPTH_AFRO = 0x02,
        GROUP_COLOR = 0x04,
        GROUP_SUB_COLOR = 0x08,
        GROUP_SUB_DEPTH = 0x10,
        GROUP_SUB_DEPTH_AFRO = 0x20,
    };

    CharaSub758() : m_unk18(0), m_unk1c(0.0f) {}

    std::vector<MaterialGroups> m_groups;  // one per body part
    int m_unk18;    // +0x18 set when an animation starts (vf20)
    float m_unk1c;  // +0x1c height of the root when the animation started (vf20)
};

// One queued material parameter (0x28 bytes; vf145 applies the list).
struct CharaMaterialParam {
    CharaMaterialParam(unsigned int slot_, int material_, int param_, int count, const float* values_)
        : slot(slot_), material(material_), param(param_), values(count) {
        for (int i = 0; i < count; ++i) {
            values[i] = values_[i];
        }
    }
    unsigned int slot;          // +0x00 model slot of the main skeleton
    int material;               // +0x04
    int param;                  // +0x08 EmShaderParamId
    std::vector<float> values;  // +0x10
};

// Per-node matrix buffers (+0x658/+0x660); allocated without element construction.
struct CharaNodeMatrix {
    __m128 r[4];
};

struct CharaSub818 {
    CharaSub818();  // sub_14027c710
    // The toon clusters a model had.
    struct Clusters {
        int main;
        int blend;
        float ratio;
    };
    int m_unk0;           // +0x000 whether the clusters are saved (cleared by vf45)
    Clusters bodies[10];  // +0x004
    Clusters parts[30];   // +0x07c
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
// The battle system as vf02 sees it: which animations hold the other ones
// back, by character. GUESS: names.
struct CharaBattleSystem {
    struct Entry {
        unsigned char m_pad000[0x58];
        int hold[9];                    // +0x058 animations 12 to 20
        unsigned char m_pad104[0x7c];
        int hold2[28];                  // +0x0f8 animations 66 to 93
        unsigned char m_pad168[0x88];
    };
    unsigned char m_pad00[0xe0];
    Entry entries[1];
};
extern CharaBattleSystem* g_chara_battle_system;  // dat_1415681c0
struct CharaSystem81E0 {
    int Func3140();  // 0x140043140 (GUESS: whether a cutscene plays)
};
extern CharaSystem81E0* g_chara_system_81e0;  // dat_1415681e0
extern CharaCostumeDb* g_chara_costume_db;  // dat_141568308

struct CharaColorFadeDesc {
    int width;
    int height;
};

class Chara : public IChara {
public:
    Chara(CharaResourceBase* owner, const XG::Eva::EmMatrix& world, int attach, int world_index);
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
    void vf00(CharaResourceBase* owner) override;
    void vf02(float dt) override;
    void vf03(float dt) override;
    void vf04(float dt, int arg) override;
    int vf07(const CharaLodParam& param, float dt) override;
    int vf08(const CharaLodParam& param, float dt) override;
    void vf09(XG::Eva::EmDrawContext* ctx) override;
    void vf10(XG::Eva::EmDrawContext* ctx) override;
    void vf11(XG::Eva::EmDrawContext* ctx) override;
    void vf12(XG::Eva::EmDrawContext* ctx) override;
    void vf13(XG::Eva::EmDrawContext* ctx) override;
    void vf14(XG::Eva::EmDrawContext* ctx) override;
    void vf15(XG::Eva::EmDrawContext* ctx) override;
    void vf16(XG::Eva::EmDrawContext* ctx) override;
    void vf17(XG::Eva::EmDrawContext* ctx) override;
    void vf18(XG::Eva::EmDrawContext* ctx) override;
    void vf20(short index, const CharaAnimation::PlayParameter& play, int flag) override;
    void vf21(short index, int id, float frame, int flag) override;
    void vf23() override;
    void vf26(int value) override;
    void vf27(int value, int a, int b) override;
    void vf44() override;
    void vf46() override;
    void vf47(void* arg) override;
    void vf48(void* arg, int group_mask) override;
    void vf53(int value, int group_mask) override;
    int vf56() override;
    void vf57(const char* name, const CharaColor* colors, int enable) override;
    void vf59(const XG::Eva::EmVector& pos) override;
    void vf62(XG::Eva::EmMatrix& out) override;
    void vf69(XG::Eva::EmQuat& out, int node) override;
    void vf73(XG::Eva::EmMatrix& out, int node) override;
    void vf78() override;
    void vf91(int index, float value, int flags) override;
    void vf92(float a, float b, int enable, IChara* target, int bone,                       XG::Eva::EmVector offset) override;
    void vf93() override;
    int vf108(const XG::Eva::EmCamera* camera, float scale, int fixed, int near_slot) override;
    void vf109(unsigned int index, CharaSub370* model) override;
    void vf123(int index, void* resource) override;
    void vf124(int index, int id, float a, int kind, float b, int c, float frame) override;
    void vf130(int enable, const char* filter) override;
    void vf131(int enable, const char* filter) override;
    void vf132(int color, int enable, const char* filter) override;
    void vf133(int type, const int* id) override;
    void vf134() override;
    void vf135(int value) override;
    void vf141() override;
    void vf143(unsigned int id, int material, int param, int count) override;
    void vf144() override;
    void vf146(float dt, int flag) override;
    void vf148(const char* node_name, int index) override;
    void vf149() override;
    void vf150(int value) override;
    void vf151(const char* node_name, const XG::Eva::EmVector& offset) override;
    void vf157() override;
    void vf159() override;
    void vf165() override;
    XG::Eva::Skeleton* vf167() override;
    int vf172() override;

private:
    // Whether the current animation plays and has been updated since its start.
    __forceinline int IsAnimationPlaying() const {
        short index = m_anim_index5a8;
        if (index < 0 || static_cast<unsigned int>(index) >= 0x63) {
            return 0;
        }
        const CharaAnimation* anim = m_arr58[index];
        if (anim == nullptr) {
            return 0;
        }
        return !(anim->m_flagsa4 & CharaAnimation::FLAG_STARTED) && (anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING);
    }

    void OnCreateAttachBody(CharaWorld778* world, int index, const CharaDataAttach* data);  // 0x140288a40 (GUESS: name)
    void CalcNodeMatrices();                // sub_140288230 (vf03)
    void CalcPelvisOffset();                // sub_140288340 (vf03)
    void ApplyLight(XG::Eva::EmDrawContext* ctx, const XG::Eva::EmMatrix& world);  // sub_140289850 (vf09)
    void CalcRootOffset();                // sub_14028b040 (vf03)
    void UpdateEyes();                // sub_14028b290 (vf03)
    int LookWithBody(float a, float b, int enable, const XG::Eva::EmVector* target);  // sub_1402868b0 (vf92)
    int LookWithHead(float a, float b, int enable, const XG::Eva::EmVector* target);  // sub_1402874e0 (vf92)
    void RefreshPartMaterials(int index);       // sub_140289560 (vf109)
    void SetSubBufferFlags(ToonFlags* info, int type);  // sub_1402895e0 (vf133)
    // The model of a body part. GUESS: name.
    CharaSub370* GetBody(int index) const {
        if (index < 10) {
            return m_arr370[index];
        }
        return nullptr;
    }
    // What an animation shows now. GUESS: name.
    XG::Eva::AnimationSequencer* GetSequencer(short index) {
        CharaAnimation* anim = vf104(index);
        return anim != nullptr ? anim->GetCurrent() : nullptr;
    }
    void SyncAnimation(int body, int index);
    void SyncAnimations();
    // The scale a node is moved to. GUESS: name.
    XG::Eva::EmVector GetNodeScale(const int& node, const XG::Eva::Transform& transform) const {
        for (const CharaNodeOffset& entry : m_list580) {
            if (node == entry.node) {
                return entry.offset;
            }
        }
        return transform.scale;
    }
    void LoadSkeleton();
    void AddBodyPitch(XG::Eva::EmMatrix* out, int flags);  // sub_140286c90
    void AddBodyYaw(XG::Eva::EmMatrix* out, int flags);    // sub_140286ec0
    void CalcHeadAngles(XG::Eva::EmVector* out, const XG::Eva::EmVector* direction);  // sub_140287b00
    void CalcBodyHeight();                                 // sub_140287300
    int IsCompatiblePart(int part, int by, int variant);   // sub_140288610
    void FindGripNodes();                // sub_1402899f0
    void FindStainTechniques();                // sub_1402896b0
    void CreateParts(int index);       // sub_140289400 (vf118)
    void RegisterModels();                // sub_140288930 (vf118)
    void UpdateHiddenMaterials();                // sub_140289ae0 (vf118)
    void BuildMaterialGroups();                // sub_14028ab50 (vf118)
    void UpdateToonFlags();                // sub_1402887d0 (vf118)

    XG::Monitor m_monitor;                    // +0x008 (0x28B)
    CharaResourceBase* m_unk30;               // +0x030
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
    float m_head_yaw710;                      // +0x710 how far the head is turned aside
    float m_body_yaw714;                      // +0x714
    float m_unk718;                           // +0x718
    float m_unk71c;                           // +0x71c
    float m_unk720;                           // +0x720
    float m_unk724;                           // +0x724
    float m_root_height728;                   // +0x728
    float m_body_height72c;                   // +0x72c
    int m_unk730;                             // +0x730
    int m_unk734;                             // +0x734
    CharaSub738 m_sub738;                     // +0x738 (0x20B)
    CharaSub758 m_sub758;                     // +0x758 (0x20B)
    CharaWorld778* m_world778;                // +0x778
    float m_unk780;                           // +0x780 time to the next check of the detail level
    void* m_color_fade_engine;                // +0x788
    int m_unk790;                             // +0x790
    int m_unk794;                             // +0x794
    CharaSub798* m_arr798[2];                 // +0x798..+0x7a8
    CharaRange7a8 m_range7a8[2];              // +0x7a8
    float m_unk7d0;                           // +0x7d0
    CharaSub738 m_sub7d8;                     // +0x7d8 (0x20B)
    int m_attach7f8;                          // +0x7f8
    std::vector<CharaMaterialParam> m_material_params;  // +0x800 (vf145)
    CharaSub818 m_sub818;                     // +0x818
    float m_unk9fc;                           // +0x9fc
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
