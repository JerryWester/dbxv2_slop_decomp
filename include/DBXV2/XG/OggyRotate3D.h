#pragma once
#include "Eva/EmMath.h"

namespace XG {
struct Color;
struct OggyRect;
class OggyPlayer;
namespace Eva {
class EmCanvas;
class EmDrawContext;
}

// Turns a movie around an axis in space (RTTI name, vtable 0x141104a58).
// Game::Common::OggyBase holds one as its OggyView80. GUESS: the names of the
// members and methods; positions are in pixels of the movie, angles in radians.
class OggyRotate3D {
public:
    OggyRotate3D();           // 0x140790770
    virtual ~OggyRotate3D();  // 0x140790800, deleting 0x140790810

    // Makes the matrix for a movie of this size, unless nothing has changed.
    void Update(unsigned int width, unsigned int height);  // 0x140790850
    void Update(OggyPlayer* player);                       // 0x140790d50
    void SetEye(float x, float y);                         // 0x140791680
    void SetFov(float fov);                                // 0x1407916a0
    void SetAngle(float angle);                            // 0x1407916c0
    void SetAxis(float x, float y, float z);               // 0x1407916e0
    void SetCenter(float x, float y);                      // 0x140791790
    void SetPosition(float x, float y);                    // 0x1407917b0
    const Eva::EmMatrix& GetMatrix() const { return m_matrix; }

private:
    float m_position_x;      // +0x10, cl aligns the members after the table
    float m_position_y;
    float m_center_x;        // +0x18, the axis goes through it
    float m_center_y;
    Eva::EmVector m_axis;    // +0x20 as it was set
    Eva::EmVector m_normal;  // +0x30 its direction
    float m_angle;           // +0x40
    float m_eye_x;           // +0x44
    float m_eye_y;
    float m_fov;             // +0x4c vertical
    int m_changed;           // +0x50
    unsigned int m_width;    // +0x54 what the matrix was made for
    unsigned int m_height;
    int m_screen_width;      // +0x5c
    int m_screen_height;
    Eva::EmMatrix m_matrix;  // +0x70 transposed for the shader
};
static_assert(sizeof(OggyRotate3D) == 0xb0, "OggyRotate3D size");

// GUESS: the names of the functions from here on. The rectangle is in pixels of
// the movie; as for every clip, width and height are its right and bottom edge.
// Fills the part of the canvas that belongs to the rectangle.
void ClearOggyCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                     Color color);  // 0x140790da0
// Draws the movie into the canvas.
void DrawOggyToCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas,
                      const OggyRect* rect);  // 0x1407915b0
// Draws the canvas, turned, on the screen.
void DrawOggyCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                    OggyRotate3D* rotate);  // 0x140791120
// All three.
void DrawOggyRotated(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                     Color color, OggyRotate3D* rotate);  // 0x1407914b0

}  // namespace XG
