#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Eva { class Skeleton; }

namespace Game { namespace Common { class CharaIkBody; } }

class IkBoneLayoutFixer {
public:
    virtual ~IkBoneLayoutFixer() {}
};

// GUESS: field/method names and opaque query-context type. RTTI establishes
// the base and the two virtual slots; actual arm/leg construction establishes
// the common initialized prefix. Padding/unknown storage is not an API recovery.
class IkBone : public IkBoneLayoutFixer {
public:
    IkBone() {
        m_kind = m_root_node = m_middle_node = m_end_node = -1;
        m_offset = 0.0f;
        m_height = 0.0f;
        m_cached = 0;
        m_cast_up = 0.5f;
        m_cast_down = 0.5f;
        m_step_limit = 0.2f;
        m_axis = Eva::EmMathConst::vX;
        m_target_mode = 0;
        m_target = Eva::EmMathConst::vZero;
        m_weight = 1.0f;
    }

    virtual float vf01(void* context, unsigned int mode, unsigned int lower,
                       unsigned int upper, const Eva::Skeleton* skeleton,
                       const Eva::EmMatrix& matrix, unsigned int* hit, float weight);
    virtual void vf02(void* context, unsigned int mode, unsigned int lower,
                      unsigned int upper, const Eva::Skeleton* skeleton,
                      const Eva::EmMatrix& matrix, Eva::EmVector& target,
                      unsigned int* hit, float weight);

    // GUESS: how far the ray of the end goes up and down; expanded.
    void SetCast(float up, float down) {
        m_cast_down = down;
        m_cast_up = up;
    }

private:
    void InitializeHeight(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, float weight);  // 0x14030d4e0
    void BuildTarget(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                     Eva::EmVector& target, float weight);
    inline void MakeRay(const Eva::EmVector& point, unsigned int below, Eva::EmVector& start,
                        Eva::EmVector& end) const;
    float ResolveHeight(void* context, unsigned int mode, unsigned int lower,
                        unsigned int upper, const Eva::EmVector& target,
                        unsigned int* hit, const Eva::EmVector* second, float second_offset);
    void FixTarget(const Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                   Eva::EmVector& target);
    // The game query adapter requires external Havok declaration contracts.
    // Its body remains unresolved; this declaration records the observed call ABI.
    int CastRay(void* context, const Eva::EmVector& start, const Eva::EmVector& end,
                float fraction, unsigned int mode, Eva::EmVector& hit);
    // Finds where the two bones have to be so that the end reaches the target. The first three are the
    // matrices of the root, the middle and the end, the last three the results. 0 if there is no axis to
    // turn around. GUESS: name.
    int Solve(const Eva::EmMatrix& root, const Eva::EmMatrix& middle, const Eva::EmMatrix& end,
              const Eva::EmVector& target, Eva::EmMatrix* new_root, Eva::EmMatrix* new_middle,
              Eva::EmMatrix* new_end);  // 0x14030b410
    // GUESS: name. Sets the global matrix of a node and brings everything below it along,
    // but for the child `skip` and what is below that; -1 skips nothing.
    void SetNodeMatrix(Eva::Skeleton* skeleton, int node, const Eva::EmMatrix& matrix, int skip);  // 0x14030d520
    // GUESS: name. 1 if the nodes were moved.
    int ApplyTarget(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, const Eva::EmVector& target);  // 0x14030bf60

    int m_kind;                       // +0x08
    int m_root_node;                  // +0x0c
    int m_middle_node;                // +0x10
    int m_end_node;                   // +0x14
    float m_offset;                   // +0x18
    float m_cast_up;                  // +0x1c
    float m_cast_down;                // +0x20
    float m_step_limit;               // +0x24
    float m_height;                   // +0x28
    unsigned int m_cached;            // +0x2c
    Eva::EmVector m_axis;             // +0x30
    unsigned char m_unknown40[0x10];
    int m_target_mode;                // +0x50
    Eva::EmVector m_target;           // +0x60
    float m_weight;                   // +0x70

    friend class IkBoneArm;
    friend class IkBoneLeg;
    // The character's observed construction/update/query paths directly use
    // this prefix. Original source access declarations are not recovered.
    friend class IkCharacter;
    friend class Game::Common::CharaIkBody;
};

class IkBoneArm : public IkBone {
public:
    IkBoneArm();
};

// RTTI and construction establish this leg specialization. Field names are
// inferred from the two-node height-query behavior reviewed in #391.
class IkBoneLeg : public IkBone {
public:
    IkBoneLeg();
    float vf01(void* context, unsigned int mode, unsigned int lower,
               unsigned int upper, const Eva::Skeleton* skeleton,
               const Eva::EmMatrix& matrix, unsigned int* hit, float weight) override;
    void vf02(void* context, unsigned int mode, unsigned int lower,
              unsigned int upper, const Eva::Skeleton* skeleton,
              const Eva::EmMatrix& matrix, Eva::EmVector& target,
              unsigned int* hit, float weight) override;
private:
    int m_auxiliary_node;             // +0x80
    float m_auxiliary_offset;         // +0x84, captured before callbacks
    friend class IkCharacter;
    friend class Game::Common::CharaIkBody;
};
}  // namespace XG
