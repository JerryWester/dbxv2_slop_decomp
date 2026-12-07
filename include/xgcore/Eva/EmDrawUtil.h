#pragma once
#include <vector>
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

// Vertex layout of a debug draw. GUESS names; each picks a technique and a
// vertex declaration (EmDrawUtil::SetShader, SetVertexDeclaration).
enum EmDUtilVertexType {
    EMDU_VERTEX_P = 0,
    EMDU_VERTEX_PC = 1,    // position, colour (16 bytes)
    EMDU_VERTEX_PT = 2,    // position, uv (20 bytes)
    EMDU_VERTEX_PCT = 3,   // position, colour, uv (24 bytes)
};

// A position, colour vertex (EMDU_VERTEX_PC, 16 bytes). GUESS: field names.
struct EmDUtilVertexPC {
    float x, y, z;       // 0x00
    unsigned int color;  // 0x0c
};

// A position, colour, uv vertex (EMDU_VERTEX_PCT, 24 bytes). GUESS: field names.
struct EmDUtilVertexPCU0 {
    float x, y, z;       // 0x00
    unsigned int color;  // 0x0c
    float u, v;          // 0x10
};

// A screen rectangle (or a uv rectangle).
struct EmRectFloat {
    EmRectFloat() {}
    EmRectFloat(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}
    float left;
    float top;
    float right;
    float bottom;
};

// Corner colours of a rectangle, clockwise from the top left.
struct EmRectColor {
    EmRectColor() {}
    EmRectColor(unsigned int lt, unsigned int rt, unsigned int rb, unsigned int lb)
        : left_top(lt), right_top(rt), right_bottom(rb), left_bottom(lb) {}
    unsigned int left_top;
    unsigned int right_top;
    unsigned int right_bottom;
    unsigned int left_bottom;
};

// One vertex declaration (input layout).
class EmVsDecl {
public:
    unsigned char m_unk00[8];
    GE::InputLayout* m_layout;  // 0x08
    unsigned char m_unk10[0x18];
    unsigned int m_format;      // 0x28  EMG_MESH_GROUP::vertex_format
    int m_type;                 // 0x2c  GUESS: index of its vertex element list
};

// One element of an instanced vertex declaration. GUESS: names.
struct EmInstancedVertexElement {
    unsigned int usage;  // 0x00
    unsigned int index;  // 0x04
    bool instanced;      // 0x08
};

// GUESS: names. A vertex declaration to build with per-instance streams.
class EmInstancedVertexDeclDesign {
public:
    std::vector<EmInstancedVertexElement> elements;  // 0x00
    int unk18;                                        // 0x18
};

class XGCORE_API EmVsDeclContainer {
public:
    static EmVsDeclContainer* GetInstance();
    EmResult BuildInstancedVertexDeclarations(const std::vector<EmInstancedVertexDeclDesign>& designs);
    void DestroyInstancedVertexDeclarations();
    void ApplyVertexDeclaration(EmDrawContext* context, int index, int stream);  // GUESS: param names

    unsigned char m_unk00[0x10];
    EmPtrArray<EmVsDecl> m_decls;  // 0x10
};

// Immediate debug drawing (lines, grids, boxes, rings, 2D rectangles).
// DrawX sets the shader, vertex declaration and matrix, then calls DrawXBase.
class XGCORE_API EmDrawUtil {
public:
    static void SetScreenSize(EmDrawContext* context, unsigned int width, unsigned int height);
    static void GetScreenSize(EmDrawContext* context, unsigned int& width, unsigned int& height);
    static void SetShader(EmDrawContext* context, EmDUtilVertexType type);
    static void SetVertexDeclaration(EmDrawContext* context, EmDUtilVertexType type);
    static void ApplyMatrix(EmDrawContext* context, int use_world, const EmMatrix* matrix);
    static void ApplyMatrix2D(EmDrawContext* context);

    static void DrawAxes(EmDrawContext* context, const EmMatrix& matrix, float length);
    static void DrawAxesBase(EmDrawContext* context, float length);
    static void DrawGrid(EmDrawContext* context, const EmMatrix& matrix, unsigned int count, float step,
                         unsigned int color, unsigned int axis_color);
    static void DrawGridBase(EmDrawContext* context, unsigned int count, float step, unsigned int color,
                             unsigned int axis_color);
    static void DrawPlaneGrid(EmDrawContext* context, const EmVector& axis_a, const EmVector& axis_b,
                              const EmVector& center, int count_a, int count_b, unsigned int color);
    static void DrawPlaneGridBase(EmDrawContext* context, const EmVector& axis_a, const EmVector& axis_b,
                                  const EmVector& center, int count_a, int count_b, unsigned int color);
    static void DrawBox(EmDrawContext* context, const EmVector& center, float sx, float sy, float sz,
                        unsigned int color);
    static void DrawBoxBase(EmDrawContext* context, const EmVector& center, float sx, float sy, float sz,
                            unsigned int color);
    static void DrawCube(EmDrawContext* context, const EmMatrix& matrix, unsigned int color);
    static void DrawCube(EmDrawContext* context, const EmVector& position, const EmVector& scale,
                         unsigned int color);
    static void DrawCubeBase(EmDrawContext* context, const EmMatrix& matrix, unsigned int color);
    static void DrawLine(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                         unsigned int color_b);
    static void DrawLineBase(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                             unsigned int color_b);
    static void DrawPyramid(EmDrawContext* context, const EmVector& base, const EmVector& dir, float size,
                            unsigned int color);
    static void DrawPyramidBase(EmDrawContext* context, const EmVector& base, const EmVector& dir, float size,
                                unsigned int color);
    static void DrawRay(EmDrawContext* context, const EmVector& origin, const EmVector& dir, int normalize,
                        unsigned int color);
    static void DrawRayBase(EmDrawContext* context, const EmVector& origin, const EmVector& dir, int normalize,
                            unsigned int color);
    static void DrawRing(EmDrawContext* context, const EmVector& center, const EmVector& axis_a,
                         const EmVector& axis_b, unsigned int color, unsigned int division);
    static void DrawRingBase(EmDrawContext* context, const EmVector& center, const EmVector& axis_a,
                             const EmVector& axis_b, unsigned int color, unsigned int division);
    static void DrawSphere(EmDrawContext* context, const EmVector& center, float radius, unsigned int color,
                           unsigned int division);
    static void DrawSphereBase(EmDrawContext* context, const EmVector& center, float radius, unsigned int color,
                               unsigned int division);
    static void DrawCone(EmDrawContext* context, const EmVector& base, const EmVector& dir, float base_radius,
                         float top_radius, unsigned int color);
    static void DrawConeBase(EmDrawContext* context, const EmVector& base, const EmVector& dir, float base_radius,
                             float top_radius, unsigned int color);
    static void DrawCone(EmDrawContext* context, const EmMatrix& matrix, float base_radius, float top_radius,
                         unsigned int color);
    static void DrawTriangle(EmDrawContext* context, const EmVector& a, const EmVector& b, const EmVector& c,
                             unsigned int color);
    static void DrawTriangleBase(EmDrawContext* context, const EmVector& a, const EmVector& b, const EmVector& c,
                                 unsigned int color);
    static void DrawBone(EmDrawContext* context, const EmVector& head, const EmVector& tail, unsigned int color);
    static void DrawBoneBase(EmDrawContext* context, const EmVector& head, const EmVector& tail,
                             unsigned int color);
    static void DrawBone(EmDrawContext* context, const EmMatrix& matrix, float length, unsigned int color);

    static void DrawLine2D(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                           unsigned int color_b, float z);
    static void DrawLine2DBase(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                               unsigned int color_b, float z);
    static void DrawRect2D(EmDrawContext* context, const EmRectFloat& rect, unsigned int color, float z);
    static void DrawRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color, float z);
    static void DrawRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color, float z);
    static void DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, unsigned int color, float z);
    static void DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color, float z);
    static void DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color,
                                   float z);
    static void DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv, float z);
    static void DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv, float z);
    static void DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv,
                               const EmRectColor& color, float z);
    static void DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv,
                                   const EmRectColor& color, float z);
    static void DrawFullScreenRect2D(EmDrawContext* context, unsigned int color, float z);
    static void DrawFullScreenRect2D(EmDrawContext* context, const EmRectColor& color, float z);
    static void DrawFullScreenRect2D(EmDrawContext* context, const EmRectFloat& uv, float z);
    static void DrawFullScreenRect2D(EmDrawContext* context, const EmRectFloat& uv, const EmRectColor& color,
                                     float z);
};

}  // namespace Eva
}  // namespace XG
