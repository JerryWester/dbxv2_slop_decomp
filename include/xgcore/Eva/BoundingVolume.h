#pragma once

#include "Eva/EmSprite.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

class XGCORE_API BoundingVolume : public NonCopyable<BoundingVolume> {
    BoundingVolume& operator=(const BoundingVolume&) = delete;  // not exported

public:
    enum ShapeType { SPHERE, BOX };
    enum ColorType { POSITIVE, NEUTRAL, NEGATIVE };

    static const unsigned int k_sphere_segment;

    BoundingVolume();
    virtual ~BoundingVolume();

    static void SetBoundingShape(ShapeType shape);
    static void SetColor(ColorType type, unsigned int color);
    static EmColor32 GetColor(ColorType type);

    void Compute(const EmVector& minimum, const EmVector& maximum);
    void Draw(EmDrawContext& context, int use_world, const EmMatrix& matrix, int status, EmPriorityPass pass);

private:
    void drawBounding(EmDrawContext& context);

    static ShapeType s_shape_type;
    static EmColor32 s_color_map[3];

    EmMatrix m_matrix;  // 0x10
    EmColor32 m_color;  // 0x50
    EmVector m_sphere;  // 0x60, xyz center, w radius
    EmVector m_min;     // 0x70, xyz minimum, w squared radius
    EmVector m_max;     // 0x80, xyz maximum, w diameter
};

}  // namespace Eva
}  // namespace XG
