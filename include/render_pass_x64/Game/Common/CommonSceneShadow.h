#pragma once
// XG::Game::Common::CommonSceneShadow: fits the shadow map's view and
// projection to the camera frustum and the scene bounds (optionally with
// LiSPSM), and culls casters against the light frustum.
#include <vector>
#include "XG/Api.h"
#include "XG/NonCopyable.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmCamera;
class EmObject;
class Skeleton;
union EMG_BOUNDING;
}
namespace Game {
namespace Common {

// An EmColor with a constructor. Retail sets these colours in member order, one float at a time. xgcore
// initializes EmColor with braces, so EmColor itself stays an aggregate.
struct SceneColor : Eva::EmColor {
    SceneColor(float r_, float g_, float b_, float a_) { Set(r_, g_, b_, a_); }
};

// GUESS: name. A point of the lists the shadow bounds are clipped with. Four
// plain floats: retail copies them unaligned, unlike EmVector. The clearing
// constructor is why vector copies them in a loop and not with memmove.
struct ShadowPoint {
    ShadowPoint() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    void Set(float x_, float y_, float z_, float w_) {
        x = x_;
        y = y_;
        z = z_;
        w = w_;
    }

    float x, y, z, w;
};

// GUESS: names of the fields no setter covers.
struct ShadowParam {
    // Defaults as expanded in DBXV2 (LoadQuest 0x140562f40).
    ShadowParam()
        : unk00(0.25f, 0.25f, 0.25f, 0.0f), unk10(0.5f, 0.5f, 0.5f, 0.0f),
          perspective(1), lispsm(0), moving_aabb(0),
          shadow_far(35.0f), shadow_near(2.0f), shadow_fade(1.0f), shadow_height(0.0f), shadow_height_offset(1.0f),
          unk40(0.9f), unk44(0.01f), unk48(1.0f), ortho_proj_scale(20.0f),
          adjust_near_clip_coeff(0.0f), adjust_near_clip_threshold(0.85f),
          scene_aabb_min(10000.0f, 10000.0f, 10000.0f, 1.0f), scene_aabb_max(-10000.0f, -10000.0f, -10000.0f, 1.0f) {
        scene_aabb_enable = 0;
        force_scene_min_y = 0;
        scene_min_y = -10000.0f;
        aabb_floor_height = -10000.0f;
        aabb_ceiling_height = 10000.0f;
    }

    SceneColor unk00;                    // 0x00, GUESS: two shadow colours
    SceneColor unk10;                    // 0x10
    int perspective;                     // 0x20
    int lispsm;                          // 0x24
    int moving_aabb;                     // 0x28
    float shadow_far;                    // 0x2c
    float shadow_near;                   // 0x30
    float shadow_fade;                   // 0x34
    float shadow_height;                 // 0x38
    float shadow_height_offset;          // 0x3c
    float unk40;                         // 0x40
    float unk44;                         // 0x44
    float unk48;                         // 0x48
    float ortho_proj_scale;              // 0x4c
    float adjust_near_clip_coeff;        // 0x50
    float adjust_near_clip_threshold;    // 0x54
    int scene_aabb_enable;               // 0x58
    int unk5c;
    Eva::EmVector scene_aabb_min;        // 0x60
    Eva::EmVector scene_aabb_max;        // 0x70
    int force_scene_min_y;               // 0x80
    float scene_min_y;                   // 0x84
    float aabb_floor_height;             // 0x88
    float aabb_ceiling_height;           // 0x8c
};


class RENDERPASS_API CommonSceneShadow : public NonCopyable<CommonSceneShadow> {
public:
    CommonSceneShadow();
    ~CommonSceneShadow();

    void setShadowParameter(const ShadowParam& param);
    void setPerspective(int enable) { m_perspective = enable; }
    void setOrthoProjScale(float scale) { m_ortho_proj_scale = scale; }
    void setLiSPSM(int enable) { m_lispsm = enable; }
    void setMovingAABB(int enable) { m_moving_aabb = enable; }
    void setShadowFar(float near_, float far_, float fade) {
        m_shadow_near = near_;
        m_shadow_far_param = far_;
        m_shadow_fade = fade;
        m_shadow_far = far_;
    }
    void setShadowHeight(float height, float offset) {
        m_shadow_height = height;
        m_shadow_height_offset = offset;
    }
    void setAdjustNearClipCoeff(float coeff) { m_adjust_near_clip_coeff = coeff; }
    void setAdjustNearClipThreshold(float threshold) { m_adjust_near_clip_threshold = threshold; }
    void setSceneAABB(int enable, const Eva::EmVector& min, const Eva::EmVector& max) {
        m_scene_aabb_enable = enable;
        m_scene_aabb_min = min;
        m_scene_aabb_max = max;
    }
    void setForce_sceneMin_Y(int enable, float y) {
        m_force_scene_min_y = enable;
        m_scene_min_y = y;
    }
    void setAABBFloorHeight(float height) { m_aabb_floor_height = height; }
    void setAABBCeilingHeight(float height) { m_aabb_ceiling_height = height; }

    void calcBegin(const Eva::EmCamera* camera, const Eva::EmVector& light_dir);
    void calcEnd();
    // Tests a caster; one in reach widens the fitted box.
    int addObject(Eva::Skeleton* skeleton, const Eva::EmMatrix& world, float radius, float height);
    int addObject(Eva::EmObject* object, float radius, float height);
    int addObject(Eva::EMG_BOUNDING* bounding, float height);
    int addObject(Eva::EmVector& position, float radius, float height);
    int isAvailable() const;
    int isCullingShadowEnable() const;
    int isCullingShadow(const Eva::EmVector& position, const float& radius) const;

    float getShadowFar() const { return m_shadow_far; }
    const Eva::EmMatrix& getViewMatrix() const { return m_view; }
    const Eva::EmMatrix& getProjectionMatrix() const { return m_projection; }
    const Eva::EmVector& getFrustumCenter() const { return m_frustum_center; }
    const float getFrustumRadius() const { return m_frustum_radius; }

protected:
    void calcFrustumConvex(Eva::EmVector* points, Eva::EmVector* convex, int& count);

private:
    float m_shadow_far_param;               // 0x000
    float m_shadow_near;                    // 0x004
    float m_shadow_fade;                    // 0x008
    float m_shadow_far;                     // 0x00c
    float m_shadow_height;                  // 0x010
    float m_shadow_height_offset;           // 0x014
    int m_perspective;                      // 0x018
    float m_ortho_proj_scale;               // 0x01c
    int m_lispsm;                           // 0x020
    int m_moving_aabb;                      // 0x024
    float m_sin_gamma;                      // 0x028 sine of the angle between view and light
    float m_adjust_near_clip_coeff;         // 0x02c
    float m_adjust_near_clip_threshold;     // 0x030
    float m_adjust_near_clip;               // 0x034
    int m_unk38[2];                         // 0x038
    Eva::EmMatrix m_light_view;             // 0x040
    Eva::EmVector m_light_dir;              // 0x080
    Eva::EmMatrix m_view;                   // 0x090
    Eva::EmMatrix m_projection;             // 0x0d0
    Eva::EmVector m_frustum_center;         // 0x110
    float m_frustum_radius;                 // 0x120
    Eva::EmVector m_light_center;           // 0x130 culling sphere centre
    Eva::EmVector m_planes[6];              // 0x140 light frustum planes (xyz normal, w distance)
    Eva::EmVector m_bounds_min;             // 0x1a0 bounds of the lit points in light space
    Eva::EmVector m_bounds_max;             // 0x1b0
    Eva::EmVector m_corners[8];             // 0x1c0 corners of those bounds in world space
    int m_unk240;                           // 0x240
    char m_unk244[0xac];                    // 0x244
    int m_unk2f0;                           // 0x2f0
    int m_unk2f4;                           // 0x2f4
    float m_aabb_floor_height;              // 0x2f8
    float m_aabb_ceiling_height;            // 0x2fc
    Eva::EmVector m_scene_aabb_min;         // 0x300
    Eva::EmVector m_scene_aabb_max;         // 0x310
    int m_scene_aabb_enable;                // 0x320
    int m_force_scene_min_y;                // 0x324
    float m_scene_min_y;                    // 0x328
    int m_unk32c;                           // 0x32c
    Eva::EmVector m_camera_position;        // 0x330
    Eva::EmVector m_camera_dir;             // 0x340
    float m_near_z;                         // 0x350 depth of the end planes of the used camera frustum
    float m_far_z;                          // 0x354
    std::vector<std::vector<ShadowPoint> > m_polygons;  // 0x358 the lit body, face by face
    std::vector<ShadowPoint> m_points;      // 0x370 points the shadow map has to hold
    Eva::EmVector m_light_up;               // 0x390
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
