#pragma once
#include <list>
#include <string>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Common/Chara.h"

namespace XG {

class SecondaryAction;
class SecondaryBody;
class SecondaryConstraint;
struct SecondaryActionParam;
struct SecondaryConstraintParam;

namespace Game {
namespace Common {

struct ScdChunk;

// The same object as SecondaryBody, for units that include Chara.h only.
struct CharaPartBody {
    void GetVelocity(float* out);  // 0x140359a90 (three floats; GUESS: name)
    unsigned char m_pad000[0x168];
    CharaBodyId m_id;  // +0x168
};

// The physics model of a CharaAttach: moves parts of the model by bodies of the
// physics world, joints between them and forces. Chara.h knows only its first
// fields (CharaPartModel); FpfOperator.cpp names the same object FpfAttachment.
// GUESS: names. Functions with `deferred` act at once or by the command queue of
// the physics world.
struct CharaAttachPhysics : CharaPartModel {
    // Makes empty places for as many parts of each kind.
    CharaAttachPhysics(CharaWorld778* world, Eva::Skeleton* skeleton, int body_num, int constraint_num,
                       int action_num);  // 0x14034fba0
    ~CharaAttachPhysics();               // 0x14034fd30
    // Makes the body of a node, or makes the one it has anew.
    SecondaryBody* AddBody(int node, const void* shape, const void* param, int deferred);  // 0x140350070
    // Joins the bodies of two nodes; null when one has none.
    SecondaryConstraint* AddConstraint(int node_a, int node_b, const SecondaryConstraintParam* param,
                                       int deferred);  // 0x140350490
    void Start(int deferred);                          // 0x140350590
    CharaPartBody* GetBody(int index);                 // 0x140350670
    // The matrix of a node in the world, without the scale of the model.
    void GetWorldMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* node) const;  // 0x1403506b0
    // Makes all parts from a file ("#SCD"). Returns 0 if it is none.
    int Setup(const void* data, float scale, int deferred);  // 0x1403544f0
    void ClearActions(int deferred);                         // 0x1403547d0
    void ClearBodies(int deferred);                          // 0x140354860, the joints and forces as well
    void ClearConstraints(int deferred);                     // 0x140354950
    void Stop(int deferred);                                 // 0x1403549e0
    // Brings the bodies along with the model: `rate` is the number of updates per second.
    void Update(float rate, int deferred);                   // 0x1403553c0
    // Takes the nodes from the bodies that move freely, within the limits of each body. With
    // `follow` a body keeps its place to the body of the parent node, wherever that node is.
    // Returns whether a node was set.
    int UpdateNodes(int follow);                             // 0x140355c80
    int UpdateNodes(Eva::Skeleton* skeleton, int follow);    // 0x140355c90
    // Puts the bodies where the nodes are.
    void MoveToNodes(int deferred);                          // 0x140357600

    // The readers of one kind of chunk each, see ScdFile.h; those of version 1 have
    // a 1_ in their name. They return 0 if a node or kind does not exist.
    int ReadBody0(const ScdChunk* chunk, int swap, int deferred);  // 0x140353c90
    int ReadBody1(const ScdChunk* chunk, int swap, int deferred);  // 0x1403540c0
    int ReadBody1_0(const ScdChunk* chunk, int swap, int deferred);  // 0x140350a70
    int ReadBody1_1(const ScdChunk* chunk, int swap, int deferred);  // 0x140350ec0
    int ReadBody1_2(const ScdChunk* chunk, int swap, int deferred);  // 0x1403512b0
    int ReadBody1_3(const ScdChunk* chunk, int swap, int deferred);  // 0x1403516f0
    int ReadBody1_4(const ScdChunk* chunk, int swap, int deferred);  // 0x140351b30
    int ReadBody1_5(const ScdChunk* chunk, int swap, int deferred);  // 0x140351f90
    int ReadJoint0(const ScdChunk* chunk, int swap, int deferred);  // 0x1403523a0
    int ReadJoint1(const ScdChunk* chunk, int swap, int deferred);  // 0x140352c30
    int ReadJoint2(const ScdChunk* chunk, int swap, int deferred);  // 0x140353450
    int ReadForce0(const ScdChunk* chunk, int swap, int deferred);  // 0x140350750

    // Carries the bodies along with a model that jumped, without giving them speed. While a blend
    // runs, they go on to their places by the nodes.
    void Carry(int deferred);  // 0x140354e20
    // Sets the matrix of a node and of the nodes below it that have no body. The bodies before
    // `first` belong to other branches.
    void SetNodeMatrix(Eva::Skeleton* skeleton, int node, const Eva::EmMatrix* matrix, int first);  // 0x140354bc0
    // The index of the body of a node, or -1; not in the binary on its own.
    int FindBodyIndex(int node, int first);

    // Joins the bodies of two nodes by a force; not in the binary on its own.
    SecondaryAction* AddAction(int node_a, int node_b, const SecondaryActionParam* param, int deferred);

    int GetBodyNum() const { return static_cast<int>(m_bodies.size()); }
    // Blends the bodies back to their places within `frames`.
    void SetBlend(float frames) {
        m_rate114 = frames;
        m_rate110 = frames;
        m_rate_changed = 1;
    }

    std::string m_name;       // +0x010
    Eva::EmMatrix m_matrix;   // +0x030, of the model in the world
    float m_scale;            // +0x070
    float m_inverse_scale;    // +0x074
    // Of the model at the last update.
    Eva::EmVector m_last_position;  // +0x080
    Eva::EmQuat m_last_rotation;    // +0x090
    Eva::EmVector m_last_velocity;  // +0x0a0, per second
    Eva::EmQuat m_last_turn;        // +0x0b0, the turn of one update times the rate / 60
    Eva::EmMatrix m_last_matrix;    // +0x0c0
    float m_max_drag_speed;         // +0x100, from the file: a faster model gives no more drag
    float m_inertia;                // +0x104, from the file: share of the model's change of speed for the bodies
    int m_carry;                    // +0x108, never let the bodies feel how the model moves
    int m_rate_changed;             // +0x10c, a blend back to the nodes runs (names used by XG/MapObjectModel)
    float m_rate110;                // +0x110, updates of the whole blend
    float m_rate114;                // +0x114, updates left
    std::list<SecondaryBody*> m_bodies;               // +0x118, sorted by node
    std::vector<SecondaryConstraint*> m_constraints;  // +0x128
    std::vector<SecondaryAction*> m_actions;          // +0x140
};
static_assert(sizeof(CharaAttachPhysics) == 0x160, "allocation size");

// What CharaAttach uses of the physics world beyond Chara.h.
struct CharaAttachWorld : CharaWorld778 {
    void Func89A0(CharaBodyId id, const Eva::EmVector* velocity);  // 0x1403089a0

    // The value Func8870 sets: +0x6c of the body record.
    int GetBodyValue(CharaBodyId id) const {
        return *reinterpret_cast<const int*>(&m_bodies20[id.raw & 0xffffff].m_pad45[0x27]);
    }
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
