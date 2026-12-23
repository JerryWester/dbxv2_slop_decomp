#pragma once
#include <unordered_map>
#include <vector>
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class Skeleton;
}  // namespace Eva

namespace Game {
namespace Common {

// What a pass draws a model with. GUESS: all names of this file.
struct ModelDrawParam {
    // Where the model was in the previous frame.
    struct Previous {
        Eva::EmMatrix world;          // +0x00
        const Eva::EmMatrix* global;  // +0x40 a matrix per node, null: the current ones
        const Eva::EmMatrix* skin;    // +0x48
    };
    typedef std::vector<std::unordered_map<int, int>> MaterialGroups;  // per model: material -> bits of the passes

    ModelDrawParam(Eva::EmDrawContext* context_, const Eva::EmMatrix& world_, const Eva::EmMatrix& previous_,
                   const Eva::EmMatrix* global, const Eva::EmMatrix* skin, const MaterialGroups* groups_, int pass_)
        : context(context_), world(world_) {
        previous.world = previous_;
        previous.global = global;
        previous.skin = skin;
        groups = groups_;
        pass = pass_;
    }

    Eva::EmDrawContext* context;   // +0x00
    Eva::EmMatrix world;           // +0x10
    Previous previous;             // +0x50
    const MaterialGroups* groups;  // +0xa0
    int pass;                      // +0xa8 bit of the pass that is drawn, 0: everything
};
struct ModelShadowParam {
    ModelShadowParam(Eva::EmDrawContext* context_, const Eva::EmMatrix& world_) : context(context_), world(world_) {}

    Eva::EmDrawContext* context;  // +0x00
    Eva::EmMatrix world;          // +0x10
};

// Both answer 0 when a model is refused.
int DrawModel(Eva::Skeleton* skeleton, const ModelDrawParam& param);          // 0x14027a830
int DrawModelShadow(Eva::Skeleton* skeleton, const ModelShadowParam& param);  // 0x14027b100

}  // namespace Common
}  // namespace Game
}  // namespace XG
