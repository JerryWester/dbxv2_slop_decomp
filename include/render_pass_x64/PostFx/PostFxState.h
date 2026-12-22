#pragma once
// Shared PostFx Yebis state and state-manager types.
// Only proven fields and offsets are declared here (evidence: Scene::GetLightShaftSourcePosition
// 0x18003aff0, SetFullScreenBlur 0x18003e150, SetLightShaftSourcePosition 0x18003e4e0,
// getPostFxState 0x18003f7e0, updatePostFxState 0x18003f830).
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

struct PostFxState_Yebis {
    PostFxState_Yebis();  // inferred: 0x1800381e0

    // Scalar padding fields (avoid char arrays which trigger /GS security cookies).
    unsigned char u00;
    unsigned char u01;
    unsigned char u02;                      // 0x02 (UsesOptimizedDepthFactor, calcDepthFactorRangeNear)
    unsigned char u03;                      // 0x03 (UsesVelocity, UsesOptimizedDepthFactor, calcDepthFactorRangeNear)
    unsigned char u04;                      // 0x04 (calcDepthFactorRangeNear)
    unsigned char u05, u06, u07;
    unsigned int u08;
    unsigned char u0c;
    unsigned char feedback_enable;          // 0x0d (updateYebisPfxState 0x180070960)
    unsigned char u0e;                      // 0x0e (calcDepthFactorRangeNear)
    unsigned char u0f;                      // 0x0f (calcDepthFactorRangeNear)
    unsigned short u10;
    bool full_screen_blur_enable;           // 0x12 (SetFullScreenBlur 0x18003e150)
    unsigned char u13;
    unsigned int u14;
    unsigned long long u18;
    unsigned int u20;
    unsigned char unk24_enable;             // 0x24 (updateYebisPfxState 0x180070960)
    unsigned char u25, u26, u27;
    float depth_factor_range_near;          // 0x28 (calcDepthFactorRangeNear)
    unsigned int u2c;
    int depth_factor_mode;                  // 0x30 (calcDepthFactorRangeNear)
    unsigned int u34;
    float velocity_scale;                   // 0x38 (SetVelocityMapShaderConstant)
    unsigned int u3c;
    Eva::EmVector v40, v50, v60, v70, v80, v90, va0, vb0, vc0, vd0;
    Eva::EmVector light_shaft_source_pos;   // 0xe0 (Get/SetLightShaftSourcePosition 0x18003aff0/0x18003e4e0)
    Eva::EmVector vf0, v100, v110, v120, v130, v140, v150;
    float full_screen_blur_strength;        // 0x160 (SetFullScreenBlur 0x18003e150)
    float unk164;                           // 0x164 (Initialize 0x18006bcd0)
    unsigned int u168, u16c;
};
static_assert(sizeof(PostFxState_Yebis) == 0x170, "PostFxState_Yebis");

struct __declspec(align(16)) PostFxColorFilterState_Yebis {
    PostFxColorFilterState_Yebis()
        : enable(0),
          f04(1.0f), f08(1.0f), f0c(1.0f),
          f10(1.0f), f14(1.0f), f18(1.0f), f1c(1.0f),
          f20(0.0f), f24(0.0f), f28(0.0f), color_temp(6500.0f),
          f30(1.0f),
          f40(1.0f), f44(1.0f), f48(1.0f), f4c(0.0f) {}
    unsigned int enable;
    float f04, f08, f0c;
    float f10, f14, f18, f1c;
    float f20, f24, f28, color_temp;
    float f30, f34, f38, f3c;
    float f40, f44, f48, f4c;
};
static_assert(sizeof(PostFxColorFilterState_Yebis) == 0x50, "PostFxColorFilterState_Yebis");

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
            XG::HeapFree(m_states);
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
