#pragma once
#include "Eva/EmMath.h"
#include <vector>

namespace XG {
namespace Eva { class Skeleton; }
class IkBone;
namespace Game { namespace Common { class CharaIkBody; } }

// GUESS: names and the opaque context type. RTTI identifies this as a root
// class with five virtual slots. The required prefix is observed through +0xaf;
// the complete object extent and associated-record API remain unreviewed.
class IkCharacter {
public:
    IkCharacter();
    virtual ~IkCharacter();
    virtual float vf01(void* context, const Eva::EmMatrix& matrix,
                       unsigned int mode, unsigned int mask, float elapsed);
    virtual void vf02(void* context, const Eva::EmMatrix& matrix,
                      unsigned int mode, unsigned int mask, float elapsed);
    virtual void vf03(const Eva::EmMatrix& matrix, float elapsed);
    virtual float vf04(void* context, const Eva::EmMatrix& matrix,
                       unsigned int mode, unsigned int mask);

    // GUESS: names. The index form assumes slot == -1 or 0..15; it does not
    // reject other negative slot values or validate the end-node index.
    int AddBone(int slot, int kind, int root, int middle, int end, int auxiliary);
    int AddBone(int slot, int kind, const char* root, const char* middle,
                const char* end, const char* auxiliary);

    // GUESS: names.
    IkBone* GetBone(int slot);  // 0x14030ded0, null for a slot that does not exist
    void InitializeHeights(const Eva::EmMatrix& matrix, float weight);  // 0x14030def0
    void SetTargetMode(int slot, int mode);  // 0x14030df60, not 0: the bone is moved without a mask

private:
    // Turns a chain of nodes, such as a neck and a head, so that an axis of one
    // node points at a target. No RTTI. GUESS: all names.
    struct Auxiliary {
        // 0 if there is nothing to do. The nodes share the turn, each one takes
        // `weight` / number of nodes of it.
        int ApplyTarget(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                        const Eva::EmVector& target, float weight);  // 0x14030df80
        // Sets the global matrix of a node and brings everything below it along,
        // but for the child `skip`; that one is only written to `skipped`.
        void SetNodeMatrix(Eva::Skeleton* skeleton, int node, const Eva::EmMatrix& matrix, int skip,
                           Eva::EmMatrix* skipped);  // 0x14030e920

        int node;                      // the one that looks at the target
        unsigned char unknown04[4];
        std::vector<int> nodes;        // +0x08 the chain, from the top down
        Eva::EmVector axis;            // +0x20 of the node, points at the target
        Eva::EmVector up;              // +0x30 the two axes the limits belong to
        Eva::EmVector side;            // +0x40
        float side_limit;              // +0x50 angles; below 0: no limits
        float up_limit;                // +0x54
        unsigned char unknown58[8];
        Eva::EmVector target;          // +0x60
        float weight;                  // +0x70
    };

    void ClearBones();
    void ClearAuxiliary();
    Eva::Skeleton* m_skeleton;          // +0x08
    float m_max_offset;                // +0x10, initialized to 1.0
    IkBone* m_bones[16];               // +0x18, owned
    std::vector<Auxiliary*> m_auxiliary; // +0x98, owns records and their node lists

    friend class Game::Common::CharaIkBody;
};
}  // namespace XG
