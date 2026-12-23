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
    // Required ABI prefix of the associated record, not a recovered original
    // class name or complete extent. The application helper indexes a signed
    // four-byte node list at +0x08 and uses target/weight at +0x60/+0x70.
    struct Auxiliary {
        // GUESS: name and constness; declaration for original 0x14030df80.
        // Its full application algorithm remains outside this character TU.
        bool ApplyTarget(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                          const Eva::EmVector& target, float weight);

        int node;
        unsigned char unknown04[4];
        std::vector<int> nodes;        // +0x08, compatible SDK cleanup verified
        unsigned char unknown20[0x40];
        Eva::EmVector target;          // +0x60
        float weight;                 // +0x70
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
