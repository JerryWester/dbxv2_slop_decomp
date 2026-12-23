#pragma once
// XG::Game::Common::PortraitManager: renders character portraits (menu and
// HUD faces) into cells of shared canvases. Each portrait type owns a range
// of the 128 units; a unit is one cell. Rendering a unit clears its colour
// and normal buffers, draws the figure through callbacks, runs an edge
// filter and copies the result into the unit's cell.
#include <bitset>
#include <utility>
#include <vector>
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}  // namespace Eva
namespace Game {
namespace Common {

class PortraitRenderingSetupParam;

// A point of a unit's quad. GUESS: the original type.
struct PortraitVertex {
    PortraitVertex() : x(0.0f), y(0.0f) {}
    float x;
    float y;
};

// What GetPortraitCanvasUV returns: the canvas and where the unit's cell is.
struct PortraitData {
    unsigned int canvas;   // 0x00
    PortraitVertex uv[4];  // 0x04
};

// One portrait type (a size and look of portrait). 0xe0 bytes. GUESS: every
// field name; the uses are from the code.
struct PortraitTypeParams {
    PortraitTypeParams()
        : color_canvas(0xffffffff),
          union_source_canvas(0xffffffff),
          normal_canvas(0xffffffff),
          edge_source_canvas(0xffffffff),
          depth_canvas(0xffffffff),
          division_x(0),
          division_y(0),
          unit_num(0),
          rotate(0),
          flip_y(0),
          flip_x(0),
          fit(0),
          fit_width(0.0f),
          fit_height(0.0f),
          use_scale(0),
          scale(1.0f),
          full_uv(0),
          use_uv_rect(0),
          uv_left(0.0f),
          uv_top(0.0f),
          uv_right(0.0f),
          uv_bottom(0.0f),
          use_edge_color(0),
          edge_unk(0.0f),
          edge_r(0.0f),
          edge_g(0.0f),
          edge_b(0.0f),
          edge_width_in_screen(0),
          use_dfd(0),
          dfd_unk0(0.0f),
          dfd_unk1(0.0f),
          dfd_unk2(0.0f),
          dfd_unk3(0.0f),
          use_union_technique(0),
          union_technique(0xc4),
          union_offset(0.0f),
          union_unk(0.0f),
          translate(Eva::EmMathConst::vZero),
          rotate_angle(Eva::EmMathConst::vZero),
          lerp(0.0f),
          canvases(nullptr) {}

    unsigned int color_canvas;         // 0x00 -1: the unit's own canvas
    unsigned int union_source_canvas;  // 0x04
    unsigned int normal_canvas;        // 0x08
    unsigned int edge_source_canvas;   // 0x0c
    unsigned int depth_canvas;         // 0x10
    unsigned int division_x;           // 0x14 cells per canvas
    unsigned int division_y;           // 0x18
    unsigned int unit_num;             // 0x1c
    int rotate;                        // 0x20 the cells are turned by 90 degrees
    int flip_y;                        // 0x24
    int flip_x;                        // 0x28
    int fit;                           // 0x2c shrink the cell to fit_width x fit_height pixels
    float fit_width;                   // 0x30
    float fit_height;                  // 0x34
    int use_scale;                     // 0x38
    float scale;                       // 0x3c
    int full_uv;                       // 0x40
    int use_uv_rect;                   // 0x44
    float uv_left;                     // 0x48
    float uv_top;                      // 0x4c
    float uv_right;                    // 0x50
    float uv_bottom;                   // 0x54
    int use_edge_color;                // 0x58
    float edge_unk;                    // 0x5c
    float edge_r;                      // 0x60
    float edge_g;                      // 0x64
    float edge_b;                      // 0x68
    int edge_width_in_screen;          // 0x6c
    int use_dfd;                       // 0x70
    float dfd_unk0;                    // 0x74
    float dfd_unk1;                    // 0x78
    float dfd_unk2;                    // 0x7c
    float dfd_unk3;                    // 0x80
    int use_union_technique;           // 0x84
    unsigned int union_technique;      // 0x88 a RenderTechniqueId
    float union_offset;                // 0x8c in pixels
    float union_unk;                   // 0x90
    Eva::EmVector translate;           // 0xa0 of the view
    Eva::EmVector rotate_angle;        // 0xb0 x, y, z in radians
    float lerp;                        // 0xc0 towards the setup's view_target
    int unkc4[3];                      // 0xc4 never set
    const std::vector<unsigned int>* canvases;  // 0xd0 only during Initialize
};

struct PortraitInitConfig {
    PortraitInitConfig() {}
    PortraitTypeParams types[16];  // 0x000
};

// The canvases PortraitManager asks the render pass to create. GUESS: names.
struct PortraitCanvasDesc {
    PortraitCanvasDesc() : base_id(0), unk104(0) {}
    struct Entry {
        Entry() : num(0), size_mode(0), width(0), height(0) {}
        unsigned int num;     // 0x00
        int size_mode;        // 0x04
        unsigned int width;   // 0x08
        unsigned int height;  // 0x0c
    };
    Entry entries[16];   // 0x000
    int base_id;         // 0x100
    int unk104;          // 0x104
};

// How one unit is rendered. 0x1a0 bytes. GUESS: field names. The callbacks
// take the opaque pointer stored before them. The light is two vectors and a
// matrix; get_light saves them before the portrait and set_light puts them back.
class PortraitRenderingSetupParam {
public:
    typedef void (*ParamCallback)(void* user, PortraitRenderingSetupParam& param);
    typedef void (*DrawCallback)(void* user, Eva::EmDrawContext* context);
    typedef void (*SetLightCallback)(void* user, const Eva::EmVector& a, const Eva::EmVector& b, Eva::EmMatrix& matrix);
    typedef void (*GetLightCallback)(void* user, Eva::EmVector& a, Eva::EmVector& b, Eva::EmMatrix& matrix);

    PortraitRenderingSetupParam();

    unsigned int unk00;                 // 0x000
    unsigned int unk04;                 // 0x004
    Eva::EmVector unk10;                // 0x010
    Eva::EmVector unk20;                // 0x020
    Eva::EmVector unk30;                // 0x030
    unsigned int type;                  // 0x040 set while rendering
    Eva::EmMatrix view;                 // 0x050
    Eva::EmMatrix view_target;          // 0x090
    Eva::EmMatrix projection;           // 0x0d0
    float edge_unk;                     // 0x110
    float edge_r;                       // 0x114 added to the type's edge colour
    float edge_g;                       // 0x118
    Eva::EmVector translate;            // 0x120
    float lerp;                         // 0x130
    int keep_dfd;                       // 0x134
    void* prepare_user;                 // 0x138
    ParamCallback prepare;              // 0x140
    void* finish_user;                  // 0x148
    ParamCallback finish;               // 0x150
    void* draw_color_user;              // 0x158
    DrawCallback draw_color;            // 0x160
    void* draw_normal_user;             // 0x168
    DrawCallback draw_normal;           // 0x170
    void* set_light_user;               // 0x178
    SetLightCallback set_light;         // 0x180
    void* get_light_user;               // 0x188
    GetLightCallback get_light;         // 0x190
};

// One cell. 0x220 bytes. GUESS: names.
struct PortraitUnit {
    PortraitUnit() : used(0), rendered(0), canvas(0xffffffff), type(0xffffffff), setup(0) {}

    int Render(Eva::EmDrawContext* context);  // GUESS: name

    int used;                           // 0x000
    int rendered;                       // 0x004
    unsigned int canvas;                // 0x008
    PortraitVertex source[4];           // 0x00c the part of the colour canvas the figure is drawn in
    PortraitVertex screen[4];           // 0x02c the cell, 0 to 1 over the canvas
    PortraitVertex uv[4];               // 0x04c
    unsigned int type;                  // 0x06c
    PortraitRenderingSetupParam param;  // 0x070
    int setup;                          // 0x210
};

// Only a virtual destructor; keeps PortraitManager's members at fixed offsets. GUESS.
class PortraitManagerLayoutFixer {
public:
    virtual ~PortraitManagerLayoutFixer() {}
};

class RENDERPASS_API PortraitManager : public Singleton<PortraitManager>, public PortraitManagerLayoutFixer {
    friend struct PortraitUnit;

public:
    static const unsigned int PORTRAIT_UNIT_HANDLE_INVALID = 0xffffffff;
    static const unsigned int PORTRAIT_UNIT_NUM = 128;
    static const unsigned int PORTRAIT_TYPE_NUM = 16;

    PortraitManager();
    virtual ~PortraitManager();

    void Initialize(const PortraitInitConfig& config);
    void Finalize();
    int IsInitialized() const { return m_initialized; }
    void OnLostDevice();
    void OnResetDevice();
    void MakePortraitCanvasDesc(std::vector<std::pair<int, Eva::EmCanvasDesc> >& descs, const PortraitCanvasDesc& desc);

    unsigned int CreatePortraitUnit(unsigned int type);
    void ReleasePortraitUnit(unsigned int id);
    int SetupPortraitRendering(unsigned int id, const PortraitRenderingSetupParam& param);
    void ClearPortraitRendering(unsigned int id);
    int RenderPortrait(Eva::EmDrawContext* context, unsigned int id);
    int IsPortraitRendered(unsigned int id) const {
        MonitorLock lock(m_monitor);
        const PortraitUnit* unit = findPortraitUnit(*this, id);
        if (unit) {
            if (unit->rendered) return 1;
            if (!unit->used) return 1;
        }
        return 0;
    }
    int IsAllPortraitRendered() const;
    int SetPortraitTexture(Eva::EmDrawContext* context, unsigned int slot, unsigned int id);
    unsigned int GetPortraitCanvas(unsigned int id) const;
    PortraitData GetPortraitCanvasUV(unsigned int id) const;

protected:
    // The units a type owns, [begin, end). GUESS: names.
    struct TypeState {
        TypeState() : num(0), begin(0), end(0) {}
        unsigned int num;            // 0x00
        unsigned int begin;          // 0x04
        unsigned int end;            // 0x08
        std::bitset<128> allocated;  // 0x10
    };

    const PortraitUnit* getUnit(unsigned int id) const {
        if (!m_initialized || id >= PORTRAIT_UNIT_NUM) return nullptr;
        return &m_units[id];
    }
    PortraitUnit* getUnit(unsigned int id) { return const_cast<PortraitUnit*>(static_cast<const PortraitManager*>(this)->getUnit(id)); }
    // The same lookup written the other way round; the public functions use
    // this one (the compiled bound checks differ). GUESS: a separate helper.
    friend const PortraitUnit* findPortraitUnit(const PortraitManager& manager, unsigned int id);
    friend PortraitUnit* findPortraitUnit(PortraitManager& manager, unsigned int id);

    unsigned int allocUnit(unsigned int type);
    void freeUnit(unsigned int id);
    int acquirePortraitRenderLock(unsigned int id);
    int isPortraitRenderLockAcquired(unsigned int id) const;
    void releasePortraitRenderLock(unsigned int id);

    void setupPortraitTypeState(const PortraitTypeParams& params, unsigned int type) {
        TypeState& state = m_types[type];
        if (type == 0) {
            state.begin = 0;
            state.end = params.unit_num;
        } else {
            state.begin = m_types[type - 1].end;
            state.end = state.begin + params.unit_num;
        }
        state.num = params.unit_num;
        state.allocated.reset();
    }
    void setupPortraitUnitCanvas(const PortraitTypeParams& params, unsigned int type);
    void setupPortraitUnitUVs(const PortraitTypeParams& params, unsigned int type);

    int clearColorBufferForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);
    int clearNormalBufferForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);
    int renderFigureColorForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);
    int renderFigureNormalForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);
    int renderEdgeFilterForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);
    int renderUnionTextureForPortrait(Eva::EmDrawContext* context, PortraitUnit& unit);

    int m_initialized;                        // 0x00010
    PortraitInitConfig m_config;              // 0x00020
    PortraitCanvasDesc m_canvas_desc;         // 0x00e20
    PortraitUnit m_units[PORTRAIT_UNIT_NUM];  // 0x00f30
    TypeState m_types[PORTRAIT_TYPE_NUM];     // 0x11f30
    unsigned int m_render_lock;               // 0x12130 the unit being set up and rendered
    unsigned int m_sampler;                   // 0x12134
    unsigned int m_sampler_union;             // 0x12138
    int m_unk1213c;                           // 0x1213c never used
    mutable Monitor m_monitor;                // 0x12140

private:
    PortraitManager(const PortraitManager&);
    PortraitManager& operator=(const PortraitManager&);
};

inline const PortraitUnit* findPortraitUnit(const PortraitManager& manager, unsigned int id) {
    if (!manager.m_initialized || id > PortraitManager::PORTRAIT_UNIT_NUM - 1) return nullptr;
    return &manager.m_units[id];
}
inline PortraitUnit* findPortraitUnit(PortraitManager& manager, unsigned int id) {
    if (!manager.m_initialized || id > PortraitManager::PORTRAIT_UNIT_NUM - 1) return nullptr;
    return &manager.m_units[id];
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
