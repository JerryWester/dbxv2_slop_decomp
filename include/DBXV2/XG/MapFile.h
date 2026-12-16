#pragma once

namespace XG {

// Minimal abstract interface from RTTI: destructor followed by ten pure slots.
// StageFile supplies the slot-1 path/factory caller view and the inline base
// lifetime boundary. Slots 2..10 have opaque placeholder prototypes; their
// original arguments, results, constness and names remain unrecovered.
// This declaration does not establish the original object size or ownership.
class MapFile {
public:
    virtual ~MapFile() {}
    virtual MapFile* vf01(const char* path) = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
};

}  // namespace XG
