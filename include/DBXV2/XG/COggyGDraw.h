#pragma once
#include <string.h>

namespace XG {

// GUESS: names. What the drawing code of the movies uses and may use. The arrays
// have one entry per kind of memory pool or per size class; their meaning is not known.
struct OggyGDrawStats {
    struct Limit {
        int used;
        int used_handles;
        int max_handles;
        int unknown0c;
    };
    struct Group {
        int first[7];
        int second[7];
    };

    int unknown00[2];
    Limit limits[3];   // +0x08
    Group groups[3];   // +0x38
};
static_assert(sizeof(OggyGDrawStats) == 0xe0, "last array of GetStats");

// The interface between the movies and the code that draws them. RTTI: XG::OggyGDraw,
// all slots but the destructor are pure. GUESS: method names.
class OggyGDraw {
public:
    virtual void Create() = 0;
    virtual void Destroy() = 0;
    virtual void* GetFunctions() = 0;
    virtual void vf03() = 0;
    // Without a color or depth view the ones of the window are taken.
    virtual void SetTarget(void* color_view, void* depth_view, int x, int y) = 0;
    virtual void ResetTarget() = 0;
    virtual void* GetColorView() = 0;
    virtual void* GetDepthView() = 0;
    virtual int GetX() = 0;
    virtual int GetY() = 0;
    virtual int IsTargetChanged(void* color_view, void* depth_view, int x, int y) = 0;
    virtual void vf11() = 0;  // after the drawing of a movie
    virtual void vf12() = 0;  // before the drawing of the next movie of a frame
    virtual void vf13() = 0;  // at the end of a frame
    virtual void vf14() = 0;
    virtual void vf15() = 0;  // before a device reset
    virtual int vf16() = 0;   // after a device reset
    virtual void GetStats(OggyGDrawStats* stats) = 0;
    virtual void SetTileOrigin(int x, int y) = 0;
    virtual void ResetTileOrigin() = 0;
    virtual ~OggyGDraw() {}
};

// Draws the movies with Direct3D 11. RTTI: XG::COggyGDraw, vtable 0x141104d28.
class COggyGDraw : public OggyGDraw {
public:
    COggyGDraw() : m_functions(nullptr) { memset(&m_target, 0, sizeof(m_target)); }

    void Create() override;                         // 0x140792420
    void Destroy() override;                        // 0x140792170
    void* GetFunctions() override;                  // folded: 0x140098f00
    void vf03() override;                           // folded: 0x14001f580
    void SetTarget(void* color_view, void* depth_view, int x, int y) override;  // 0x140792050
    void ResetTarget() override;                    // 0x140792120
    void* GetColorView() override;                  // folded: 0x140361260
    void* GetDepthView() override;                  // folded: 0x140022660
    int GetX() override;                            // folded: 0x1400433d0
    int GetY() override;                            // folded: 0x1400431e0
    int IsTargetChanged(void* color_view, void* depth_view, int x, int y) override;  // 0x140792530
    void vf11() override;                           // 0x140792140
    void vf12() override;                           // 0x140792150
    void vf13() override;                           // 0x140792160
    void vf14() override;                           // folded: 0x14001f580
    void vf15() override;                           // 0x140792650
    int vf16() override;                            // 0x140792630
    void GetStats(OggyGDrawStats* stats) override;  // 0x140792210
    void SetTileOrigin(int x, int y) override;      // 0x140792680
    void ResetTileOrigin() override;                // 0x140792660
    ~COggyGDraw() override { Destroy(); }           // ??_G 0x140791ed0

private:
    struct Target {
        int x;
        int y;
        void* color_view;
        void* depth_view;
    };

    void* m_functions;  // +0x08 what the movie library calls to draw
    Target m_target;    // +0x10
};
static_assert(sizeof(COggyGDraw) == 0x28, "allocation in sub_140791f90");

void sub_140791f90();        // creates the renderer
void sub_140792020();        // deletes it
OggyGDraw* sub_1407921b0();  // the renderer

}  // namespace XG
