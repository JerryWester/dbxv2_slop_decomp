#pragma once
// Shared PostFx Yebis state and state-manager types.
// Only proven fields and offsets are declared here (evidence: Scene::GetLightShaftSourcePosition
// 0x18003aff0, SetFullScreenBlur 0x18003e150, SetLightShaftSourcePosition 0x18003e4e0,
// getPostFxState 0x18003f7e0, updatePostFxState 0x18003f830).
#include <cstring>

#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "XG/Monitor.h"

namespace XG {
namespace PostFx {

// GUESS: name. One element the pass hands to YEBIS each frame (0x38 bytes).
struct PostFxData_Yebis {
    struct Color {
        explicit Color(float value) {
            for (int i = 0; i < 4; ++i) v[i] = value;
        }
        float v[4];
    };
    PostFxData_Yebis()
        : unk00(nullptr), unk08(0), unk0c(1.0f), unk10(1.0f), unk20(1.0f), unk24(1.0f), unk28(0.0f),
          unk2c(0.0f), unk30(0.0f), unk34(1.0f) {}
    void* unk00;
    int unk08;
    float unk0c;
    Color unk10;
    float unk20, unk24;
    float unk28, unk2c, unk30, unk34;
};
static_assert(sizeof(PostFxData_Yebis) == 0x38, "PostFxData_Yebis");

// GUESS: name. The elements of one frame.
struct PostFxDataList_Yebis {
    PostFxDataList_Yebis() : data(nullptr), num(0) {}
    PostFxData_Yebis* data;
    int num;
};

// Collects the elements of a frame. GUESS: the names of the functions.
class IPostFxDataCtrlr_Yebis {
public:
    virtual ~IPostFxDataCtrlr_Yebis() {}
    virtual void SetCapacity(int num) = 0;                          // [1]
    virtual int GetCapacity() = 0;                                  // [2]
    virtual int Add(const PostFxData_Yebis& data) = 0;              // [3] whether it was added
    virtual int AddArray(const PostFxData_Yebis* data, int num) = 0;  // [4] the number added
    virtual void Set(const PostFxData_Yebis* data, int num) = 0;    // [5]
    virtual void Clear() = 0;                                       // [6]
    virtual void Swap(PostFxDataList_Yebis* out) = 0;               // [7] hands out the frame, starts the next
};

// Keeps the elements of three frames in turn.
class PostFxDataCtrlr_Yebis : public IPostFxDataCtrlr_Yebis {
public:
    enum { BUFFER_NUM = 3, DEFAULT_CAPACITY = 0x40 };

    PostFxDataCtrlr_Yebis();
    virtual ~PostFxDataCtrlr_Yebis();
    virtual void SetCapacity(int num) override;
    virtual int GetCapacity() override;
    virtual int Add(const PostFxData_Yebis& data) override;
    virtual int AddArray(const PostFxData_Yebis* data, int num) override;
    virtual void Set(const PostFxData_Yebis* data, int num) override;
    virtual void Clear() override;
    virtual void Swap(PostFxDataList_Yebis* out) override;

private:
    int append(const PostFxData_Yebis* data, int num);
    int resize(int index, int num, int discard);
    static int clamp(int value, int limit) { return value < 0 ? 0 : (value <= limit ? value : limit); }
    void setMax(int max) { m_max = max < 0 ? 0 : (m_capacity[m_index] < max ? m_capacity[m_index] : max); }
    void setNum(int num) { m_num = clamp(num, m_max); }

    Monitor m_monitor;                       // 0x08
    PostFxData_Yebis* m_buffers[BUFFER_NUM];  // 0x30
    int m_capacity[BUFFER_NUM];              // 0x48
    int m_index;                             // 0x54
    int m_max;                               // 0x58
    int m_num;                               // 0x5c
};
static_assert(sizeof(PostFxDataCtrlr_Yebis) == 0x60, "PostFxDataCtrlr_Yebis");

// Vtable at 0x1805a59b0 (slots 1,5,6,7 empty ret; slots 2,3,4 return 0).
class PostFxNullDataCtrlr_Yebis : public IPostFxDataCtrlr_Yebis {
public:
    virtual void SetCapacity(int num) override;
    virtual int GetCapacity() override;
    virtual int Add(const PostFxData_Yebis& data) override;
    virtual int AddArray(const PostFxData_Yebis* data, int num) override;
    virtual void Set(const PostFxData_Yebis* data, int num) override;
    virtual void Clear() override;
    virtual void Swap(PostFxDataList_Yebis* out) override;
};
static_assert(sizeof(PostFxNullDataCtrlr_Yebis) == 0x08, "PostFxNullDataCtrlr_Yebis");

struct __declspec(align(16)) PostFxColorFilterState_Yebis {
    PostFxColorFilterState_Yebis()
        : enable(0.0f),
          f04(1.0f), f08(1.0f), f0c(1.0f),
          f10(1.0f), f14(1.0f), f18(1.0f), f1c(1.0f),
          f20(0.0f), f24(0.0f), f28(0.0f), color_temp(6500.0f),
          f30(1.0f),
          f40(1.0f), f44(1.0f), f48(1.0f), f4c(0.0f) {}
    float enable;  // a float: the game stores it in one vector with the next three (Pe::Runtime 0x14079d300)
    float f04, f08, f0c;
    float f10, f14, f18, f1c;
    float f20, f24, f28, color_temp;
    float f30, f34, f38, f3c;
    float f40, f44, f48, f4c;
};
static_assert(sizeof(PostFxColorFilterState_Yebis) == 0x50, "PostFxColorFilterState_Yebis");

struct PostFxState_Yebis {
    // GUESS: the values are those of the constructor 0x1800381e0; only the
    // named fields have known readers. Matches 0x1401524a0 in DBXV2 as well; with
    // the body visible cl orders the code of the callers as the game does.
    PostFxState_Yebis()
        : u14(3.0f), u18(0.0f), u1c(1.0f), u20(1), unk24_enable(1), depth_factor_range_near(6.1f), u2c(1.4f), depth_factor_mode(-1),
          u34(-1), velocity_scale(1.0f), u3c(1.0f), u40(0.15f), u44(-1), u48(0),
          u60(0.0f), u64(1.0f), u68(32.0f), u6c(0.18f), u70(0.0f), u74(1.0f), u78(1.0f), u7c(1.0f),
          u80(1.0f), u84(1.0f), u88(1.0f), u8c(1.0f), u90(0.0f), u94(0.0f), u98(0.0f), u9c(6500.0f), ua0(1.0f), uc0(1.0f), uc4(1.0f), uc8(0.2f), ucc(0.8f), ud0(0.4f),
          uf0(0), u110(1.0f), u114(1.0f), u118(0.25f), u11c(1.0f),
          u120(1.0f), u124(1.0f), u128(0.0f), u12c(0.0f), u140(0), u144(1.0f), u148(1.0f), u14c(1.0f), u150(0.0f),
          u154(0.5f), u158(0.5f), u15c(0.0f), full_screen_blur_strength(0.0f), unk164(1.0f) {
        std::memset(enables, 0, sizeof(enables));
        u0a = 1;
        u00 = 1;
        _mm_storeu_ps(&u50.x, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        ub0.Set(1.0f, 1.0f, 1.0f, 0.0f);
        _mm_storeu_ps(&light_shaft_source_pos.x, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        u100.Set(1.0f, 1.0f, 1.0f, 1.0f);
        u130.Set(1.0f, 1.0f, 1.0f, 1.0f);
    }

    enum { ENABLE_NUM = 0x13 };
    // DBXV2 compares the flags in one loop (PhotoFilter, 0x1407abae0).
    union {
        bool enables[ENABLE_NUM];
        struct {
            unsigned char u00;
            unsigned char u01;
            unsigned char u02;                      // 0x02 (UsesOptimizedDepthFactor, calcDepthFactorRangeNear)
            unsigned char u03;                      // 0x03 (UsesVelocity, UsesOptimizedDepthFactor, calcDepthFactorRangeNear)
            unsigned char u04;                      // 0x04 (calcDepthFactorRangeNear)
            unsigned char u05, u06, u07, u08, u09, u0a, u0b, u0c;
            unsigned char feedback_enable;        // 0x0d (updateYebisPfxState 0x180070960)
            unsigned char u0e;                      // 0x0e (calcDepthFactorRangeNear)
            unsigned char u0f;                      // 0x0f (calcDepthFactorRangeNear)
            unsigned char u10, u11;
            bool full_screen_blur_enable;           // 0x12 (SetFullScreenBlur 0x18003e150)
        };
    };
    float u14, u18, u1c;
    int u20;
    unsigned char unk24_enable;             // 0x24 (updateYebisPfxState 0x180070960)
    float depth_factor_range_near;          // 0x28 (calcDepthFactorRangeNear)
    float u2c;
    int depth_factor_mode;                  // 0x30 (calcDepthFactorRangeNear)
    int u34;
    float velocity_scale;                   // 0x38 (SetVelocityMapShaderConstant)
    float u3c;
    float u40;
    int u44;
    int u48;                                // compared as an integer in DBXV2 (0x1407abae0)
    Eva::EmVector u50;
    float u60, u64, u68, u6c;
    // 0x70..0xc0 have the layout and values of PostFxColorFilterState_Yebis.
    float u70, u74, u78, u7c;
    float u80, u84, u88, u8c;
    float u90, u94, u98, u9c;
    float ua0;
    Eva::EmColor ub0;
    float uc0, uc4, uc8, ucc, ud0;
    Eva::EmVector light_shaft_source_pos;   // 0xe0 (Get/SetLightShaftSourcePosition 0x18003aff0/0x18003e4e0)
    unsigned char uf0;
    Eva::EmColor u100;
    float u110, u114, u118, u11c, u120, u124, u128, u12c;
    Eva::EmColor u130;
    unsigned char u140;
    float u144, u148, u14c, u150, u154, u158, u15c;
    float full_screen_blur_strength;        // 0x160 (SetFullScreenBlur 0x18003e150)
    float unk164;                           // 0x164 (Initialize 0x18006bcd0)
};
static_assert(sizeof(PostFxState_Yebis) == 0x170, "PostFxState_Yebis");

template <class State, class ICtrlr, class Ctrlr>
class PostFxStateMgr {
public:
    PostFxStateMgr(unsigned int screen_num) : m_states(nullptr), m_ctrlr(nullptr), m_screen_num(screen_num) {
        m_ctrlr = XG_NEW Ctrlr();
        if (!m_states) {
            m_states = XG_NEW State[m_screen_num];
        }
    }
    ~PostFxStateMgr() {
        if (m_states) {
            delete[] m_states;
            m_states = nullptr;
        }
        if (m_ctrlr) {
            delete m_ctrlr;
            m_ctrlr = nullptr;
        }
    }
    void GetState(State& out, unsigned int screen);           // inferred: 0x18001e340
    void UpdateState(const State& state, unsigned int screen);  // inferred: 0x180020d10

    State* m_states;            // 0x00 (finalizeImmediate 0x18006e350)
    ICtrlr* m_ctrlr;            // 0x08 (finalizeImmediate 0x18006e350, updateYebisPfxState 0x180070960)
    unsigned int m_screen_num;  // 0x10 (SetLightShaftSourcePosition 0x18003e4e0)
};

template <class State, class ICtrlr, class Ctrlr>
void PostFxStateMgr<State, ICtrlr, Ctrlr>::GetState(State& out, unsigned int screen) {
    if (m_states && screen < m_screen_num) out = m_states[screen];
}

template <class State, class ICtrlr, class Ctrlr>
void PostFxStateMgr<State, ICtrlr, Ctrlr>::UpdateState(const State& state, unsigned int screen) {
    if (m_states && screen < m_screen_num) m_states[screen] = state;
}

}  // namespace PostFx
}  // namespace XG
