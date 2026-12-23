#include <math.h>

#include "XG/Heap.h"
#include "XG/IkBone.h"
#include "XG/IkMath.h"
#include "XG/VectorTransform.h"
#include "Eva/Skeleton.h"

namespace XG {
// GUESS: hook name. The original call uses the folded three-byte empty body
// at 0x14001f580, also used by an unrelated state method with a different ABI.
void ObserveIkCast(const Eva::EmVector& start, const Eva::EmVector& end, int value);
// GUESS: helper name. This records the three-pointer/returned-output ABI of
// 0x14030b230; its standalone homogeneous transform remains outside this TU.
Eva::EmVector* TransformIkVector4(const Eva::EmVector& input, Eva::EmVector& output,
                                const Eva::EmMatrix& matrix);

static inline float SqrtScalar(float value) {
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
}

static inline Eva::EmVector TransformIkPoint(const Eva::EmVector& point,
                                          const Eva::EmMatrix& matrix) {
    Eva::EmVector result;
    result.v = _mm_add_ps(
        _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1]),
                              _mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0])),
                   _mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2])), matrix.r[3]);
    return result;
}

IkBoneArm::IkBoneArm() { m_kind = 1; }

float IkBone::vf01(void* context, unsigned int mode, unsigned int lower,
                   unsigned int upper, const Eva::Skeleton* skeleton,
                   const Eva::EmMatrix& matrix, unsigned int* hit, float weight) {
    Eva::EmVector target;
    BuildTarget(skeleton, matrix, target, weight);
    return ResolveHeight(context, mode, lower, upper, target, hit, nullptr, 0.0f);
}

void IkBone::vf02(void* context, unsigned int mode, unsigned int lower,
                  unsigned int upper, const Eva::Skeleton* skeleton,
                  const Eva::EmMatrix& matrix, Eva::EmVector& target,
                  unsigned int* hit, float weight) {
    BuildTarget(skeleton, matrix, target, weight);
    target.y = ResolveHeight(context, mode, lower, upper, target, hit, nullptr, 0.0f);
}

void IkBone::BuildTarget(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                         Eva::EmVector& target, float weight) {
    Eva::EmVector local = skeleton->GetNodeGlobalMatrix(m_end_node).Row(3);
    if (!(weight >= 0.0f)) {
        weight = m_weight;
    }
    Eva::EmVector world;
    switch (m_target_mode) {
    case 1:
        world = TransformIkPoint(local, matrix);
        target.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(m_target.v, world.v), _mm_set1_ps(weight)), world.v);
        break;
    case 2:
        target.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(m_target.v, local.v), _mm_set1_ps(weight)), local.v);
        target = TransformIkPoint(target, matrix);
        break;
    case 3:
        world = TransformIkPoint(local, matrix);
        target.v = _mm_add_ps(world.v, _mm_mul_ps(m_target.v, _mm_set1_ps(weight)));
        break;
    case 4:
        target.v = _mm_add_ps(local.v, _mm_mul_ps(m_target.v, _mm_set1_ps(weight)));
        target = TransformIkPoint(target, matrix);
        break;
    case 5:
        world = TransformIkPoint(local, matrix);
        target.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(m_target.v, world.v), _mm_set1_ps(weight)), world.v);
        FixTarget(skeleton, matrix, target);
        break;
    case 6:
        target.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(m_target.v, local.v), _mm_set1_ps(weight)), local.v);
        target = TransformIkPoint(target, matrix);
        FixTarget(skeleton, matrix, target);
        break;
    case 7:
        world = TransformIkPoint(local, matrix);
        target.v = _mm_add_ps(world.v, _mm_mul_ps(m_target.v, _mm_set1_ps(weight)));
        FixTarget(skeleton, matrix, target);
        break;
    case 8:
        target.v = _mm_add_ps(local.v, _mm_mul_ps(m_target.v, _mm_set1_ps(weight)));
        target = TransformIkPoint(target, matrix);
        FixTarget(skeleton, matrix, target);
        break;
    default:
        target = TransformIkPoint(local, matrix);
        break;
    }
}

void IkBone::FixTarget(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                       Eva::EmVector& target) {
    Eva::EmVector base;
    TransformIkVector4(skeleton->GetNodeGlobalMatrix(m_root_node).Row(3), base, matrix);
    Eva::EmVector delta;
    delta.v = _mm_sub_ps(target.v, base.v);
    float vertical = delta.y;
    Eva::EmVector end;
    Eva::EmVector* transformed =
        TransformIkVector4(skeleton->GetNodeGlobalMatrix(m_end_node).Row(3), end, matrix);
    Eva::EmVector span;
    span.v = _mm_sub_ps(transformed->v, base.v);
    float length_squared = (span.y * span.y + span.x * span.x) + span.z * span.z;
    float length = SqrtScalar(length_squared);
    if (vertical >= length) {
        target = base;
        target.y = base.y + length;
    } else if (!(vertical > -length)) {
        target = base;
        target.y = base.y - length;
    } else {
        float horizontal = SqrtScalar(delta.z * delta.z + delta.x * delta.x);
        delta.y = 0.0f;
        float radius = SqrtScalar(length_squared - vertical * vertical);
        // This square-root magnitude is nonnegative. The original branch
        // skips normalization for both zero and unordered (NaN) values.
        if (horizontal > 0.0f) {
            delta.v = _mm_mul_ps(delta.v, _mm_set1_ps(1.0f / horizontal));
        }
        target.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(radius), delta.v), base.v);
        target.y += vertical;
    }
}

float IkBone::ResolveHeight(void* context, unsigned int mode, unsigned int lower,
                            unsigned int upper, const Eva::EmVector& target,
                            unsigned int* hit, const Eva::EmVector* second,
                            float second_offset) {
    *hit = 0;
    float height = target.y;
    if (!(lower | upper)) {
        return height;
    }
    if (m_cached) {
        return m_height;
    }

    Eva::EmVector reference = target;
    Eva::EmVector start = target;
    Eva::EmVector end = target;
    float baseline = target.y - m_offset;
    reference.y = baseline;
    start.y = baseline + m_cast_up;
    end.y = baseline;
    if (upper) {
        end.y -= m_cast_down;
    }
    float best_delta = -9.0f;
    int flags = CastRay(context, start, end,
                        (baseline - start.y) / (end.y - start.y), mode, reference);
    float candidate = reference.y + m_offset;
    if (flags) {
        ObserveIkCast(start, end, -1);
        if (!lower && candidate > target.y) {
            flags = 0;
        } else {
            best_delta = candidate - target.y;
            height = candidate;
        }
    }

    if (second) {
        reference = *second;
        start = *second;
        end = *second;
        baseline = second->y - second_offset;
        reference.y = baseline;
        start.y = baseline + m_cast_up;
        end.y = baseline;
        if (upper) {
            end.y -= m_cast_down;
        }
        if (CastRay(context, start, end,
                    (baseline - start.y) / (end.y - start.y), mode, reference)) {
            if (lower || !(reference.y > second->y)) {
                float delta = reference.y + second_offset - second->y;
                flags |= 2;
                if (delta > best_delta) {
                    height = delta + target.y;
                }
            }
        }
    }

    *hit = flags != 0;
    if (flags && !(height > target.y)) {
        float delta = height - m_height;
        if (delta > m_step_limit) {
            height = m_step_limit + m_height;
        } else if (!(delta >= -m_step_limit)) {
            height = m_height - m_step_limit;
        }
    }
    m_height = height;
    m_cached = 1;
    return height;
}

int IkBone::Solve(const Eva::EmMatrix& root, const Eva::EmMatrix& middle, const Eva::EmMatrix& end,
                  const Eva::EmVector& target, Eva::EmMatrix* new_root, Eva::EmMatrix* new_middle,
                  Eva::EmMatrix* new_end) {
    const Eva::EmVector root_position = root.Row(3);
    const Eva::EmVector middle_position = middle.Row(3);
    const Eva::EmVector upper = middle_position - root_position;
    const Eva::EmVector lower = end.Row(3) - middle_position;
    const float upper_squared = LengthSquared(upper);
    const float lower_squared = LengthSquared(lower);
    const float way_squared = LengthSquared(target - root_position);
    const float upper_length = sqrtf(upper_squared);
    const float way_length = sqrtf(way_squared);

    // The axis of the joint; the kept one is used while the bones are nearly straight.
    Eva::EmVector axis = Cross(-upper, lower);
    const float axis_squared = LengthSquared(axis);
    if (axis_squared == 0.0f) return 0;
    if (LengthSquared(m_axis) != 0.0f && axis_squared / (lower_squared * upper_squared) < 4.000000444648322e-06f) {
        axis = TransformNormal(m_axis, root);
    } else {
        const Eva::EmMatrix inverse = Inverse(root);
        m_axis = TransformNormal(axis, inverse);
    }

    Eva::EmVector new_middle_position;
    Eva::EmVector new_end_position;
    const float reach = sqrtf(lower_squared) + upper_length;
    if (reach < way_length) {
        // Too far away: both bones point at the target.
        Eva::EmVector way = target - root_position;
        Normalize(way);
        const Eva::EmVector a = Scale(way, upper_length) + root_position;
        const Eva::EmVector b = Scale(way, reach) + root_position;
        new_middle_position.x = a.x;
        new_middle_position.y = a.y;
        new_middle_position.z = a.z;
        new_end_position.x = b.x;
        new_end_position.y = b.y;
        new_end_position.z = b.z;
    } else {
        Eva::EmVector way = target - root_position;
        Normalize(way);
        const float along = (way_squared + upper_squared - lower_squared) * (0.5f / way_length);
        Eva::EmVector side = Cross(axis, way);
        Normalize(side);
        const float square = upper_squared - along * along;
        const Eva::EmVector a =
            Scale(way, along) + Scale(side, sqrtf(square > 0.0f ? square : 0.0f)) + root_position;
        new_middle_position.x = a.x;
        new_middle_position.y = a.y;
        new_middle_position.z = a.z;
        new_end_position.x = target.x;
        new_end_position.y = target.y;
        new_end_position.z = target.z;
    }
    new_middle_position.w = 1.0f;
    new_end_position.w = 1.0f;

    Eva::EmMatrix rotation;
    Eva::EmVector half = upper + (new_middle_position - root_position);
    Normalize(half);
    Eva::EmQuat quat = HalfWayRotation(upper, half);
    Game::Battle::MatrixFromQuat(&rotation, &quat);
    _mm_storeu_ps(new_root->m[0], MultiplyRow(Packed(root.Row(0)), rotation));
    _mm_storeu_ps(new_root->m[1], MultiplyRow(Packed(root.Row(1)), rotation));
    _mm_storeu_ps(new_root->m[2], MultiplyRow(Packed(root.Row(2)), rotation));
    new_root->Row(3) = root_position;

    half = lower + (new_end_position - new_middle_position);
    Normalize(half);
    quat = HalfWayRotation(lower, half);
    Game::Battle::MatrixFromQuat(&rotation, &quat);
    _mm_storeu_ps(new_middle->m[0], MultiplyRow(Packed(middle.Row(0)), rotation));
    _mm_storeu_ps(new_middle->m[1], MultiplyRow(Packed(middle.Row(1)), rotation));
    _mm_storeu_ps(new_middle->m[2], MultiplyRow(Packed(middle.Row(2)), rotation));
    new_middle->Row(3) = new_middle_position;

    *new_end = end;
    new_end->Row(3) = new_end_position;
    return 1;
}

int IkBone::ApplyTarget(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, const Eva::EmVector& target) {
    const Eva::EmMatrix local_root = skeleton->GetNodeGlobalMatrix(m_root_node);
    const Eva::EmMatrix local_middle = skeleton->GetNodeGlobalMatrix(m_middle_node);
    const Eva::EmMatrix& local_end = skeleton->GetNodeGlobalMatrix(m_end_node);
    Eva::EmMatrix root = PostMultiplied(local_root, matrix);
    Eva::EmMatrix middle = PostMultiplied(local_middle, matrix);
    Eva::EmMatrix end = PostMultiplied(local_end, matrix);

    int result = 0;
    if (Solve(root, middle, end, target, &root, &middle, &end)) {
        const Eva::EmMatrix inverse = Inverse(matrix);
        SetNodeMatrix(skeleton, m_root_node, Multiply(root, inverse), m_middle_node);
        SetNodeMatrix(skeleton, m_middle_node, Multiply(middle, inverse), m_end_node);
        SetNodeMatrix(skeleton, m_end_node, Multiply(end, inverse), -1);
        result = 1;
    }
    m_cached = 0;
    return result;
}

void IkBone::SetNodeMatrix(Eva::Skeleton* skeleton, int node, const Eva::EmMatrix& matrix, int skip) {
    const Eva::EmMatrix copy = matrix;
    skeleton->GetNodeGlobalMatrices()[node] = copy;
    const Eva::Node* nodes = skeleton->GetNodes();
    // The children of a node have higher numbers; the end of the list has not.
    for (int child = nodes[node].child; child > node; child = nodes[child].sibling) {
        if (child == skip) continue;
        const Eva::Transform& transform = skeleton->GetNodeLocalTransforms()[child];
        Eva::EmMatrix local;
        Game::Battle::MatrixFromQuat(&local, reinterpret_cast<const Eva::EmQuat*>(&transform.rotate));
        ScaleAxes(local, transform.scale.x, transform.scale.y, transform.scale.z);
        local.Row(3) = transform.translate;
        local = PostMultiplied(local, matrix);
        SetNodeMatrix(skeleton, child, local, skip);
    }
}

void IkBone::InitializeHeight(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, float weight) {
    Eva::EmVector target = Eva::EmMathConst::vZero;
    BuildTarget(skeleton, matrix, target, weight);
    m_height = target.y;
}

}  // namespace XG
