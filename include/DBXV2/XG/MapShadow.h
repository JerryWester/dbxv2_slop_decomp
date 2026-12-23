#pragma once
// XG::MapShadow: the light camera that draws the shadow map of a stage. It fits
// a light-space perspective (or an orthographic projection) to the part of the
// camera frustum that receives shadows, and rejects casters outside it.
// Names of members are GUESSES. The virtual functions have the names of the
// sibling class XG::Game::Common::CommonSceneShadow of render_pass_x64:
// the template Game::Common::CustomMapShadow calls both classes in one form.
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmCamera;
class EmObject;
class Skeleton;
union EMG_BOUNDING;
}

class MapShadowLayoutFixer {
public:
    virtual ~MapShadowLayoutFixer() {}
};

class MapShadow : public MapShadowLayoutFixer {
public:
    MapShadow();
    virtual ~MapShadow();                                                                       // 0
    virtual void calcBegin(const Eva::EmCamera* camera, const Eva::EmVector& light_dir);        // 1
    // Tests every part of a caster; a caster in reach widens the fitted box. The
    // compiler puts overloads into the table in reverse order.
    virtual int addObject(Eva::EmVector& position, float radius, float height);           // 5
    virtual int addObject(Eva::EMG_BOUNDING*, float) { return 1; }  // 4
    virtual int addObject(Eva::EmObject* object, float radius, float height);             // 3
    virtual int addObject(Eva::Skeleton* skeleton, const Eva::EmMatrix& world, float radius, float height);  // 2
    virtual int isCullingShadowEnable() const { return 0; }  // 6
    virtual int isCullingShadow(const Eva::EmVector& position, const float& radius) const;      // 7
    virtual void calcEnd();                                                                     // 8
    virtual const Eva::EmMatrix& getViewMatrix() const { return m_view; }                       // 9
    virtual const Eva::EmMatrix& getProjectionMatrix() const;                                   // 10
    virtual const Eva::EmVector& getFrustumCenter() const;                                      // 11
    virtual float getFrustumRadius() const;                                                     // 12

    void setShadowFar(float near_, float far_) {
        m_shadow_near = near_;
        m_shadow_far_param = far_;
        m_shadow_far = far_;
    }
    void setPerspective(int enable) { m_perspective = enable; }
    void setOrthoProjScale(float scale) { m_ortho_proj_scale = scale; }
    void setAdjustNearClipCoeff(float coeff) { m_adjust_near_clip_coeff = coeff; }
    void setAdjustNearClipThreshold(float threshold) { m_adjust_near_clip_threshold = threshold; }

protected:
    // The convex outline of the eight frustum corners on the xz plane of the light.
    void calcFrustumConvex(const Eva::EmVector* points, Eva::EmVector* convex, int& count);

private:
    float m_shadow_far_param;             // 0x008
    float m_shadow_near;                  // 0x00c
    float m_shadow_far;                   // 0x010
    int m_perspective;                    // 0x014
    float m_ortho_proj_scale;             // 0x018
    float m_sin_gamma;                    // 0x01c  angle between view and light
    float m_adjust_near_clip_coeff;       // 0x020
    float m_adjust_near_clip_threshold;   // 0x024
    float m_adjust_near_clip;             // 0x028
    int m_unk2c;
    Eva::EmMatrix m_light_view;           // 0x030
    Eva::EmVector m_light_dir;            // 0x070
    Eva::EmMatrix m_view;                 // 0x080
    Eva::EmMatrix m_projection;           // 0x0c0
    Eva::EmVector m_frustum_center;       // 0x100  in light space
    float m_frustum_radius;               // 0x110
    Eva::EmVector m_light_center;         // 0x120  in world space
    Eva::EmVector m_receiver_min;         // 0x130  bounds of the camera frustum
    Eva::EmVector m_receiver_max;         // 0x140
    int m_convex_count;                   // 0x150
    Eva::EmVector m_convex[8];            // 0x160  w: length of the edge that ends here
    Eva::EmVector m_caster_min;           // 0x1e0  bounds of the accepted casters
    Eva::EmVector m_caster_max;           // 0x1f0
    float m_near_z;                       // 0x200  depth of the frustum's end planes
    float m_far_z;                        // 0x204
};

static_assert(sizeof(MapShadow) == 0x210, "MapShadow size");

}  // namespace XG
