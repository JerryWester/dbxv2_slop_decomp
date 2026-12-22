#pragma once

namespace XG {

// Minimal abstract interface from RTTI: destructor followed by ten pure slots.
// StageFile supplies the slot-1 path/factory caller view and the inline base
// lifetime boundary. The results of slots 2, 3 and 6..10 are known from
// MapFileEva, those of slots 4 and 5 from Lobby::CMapFile. Original names,
// constness and arguments remain unrecovered.
// This declaration does not establish the original object size or ownership.
class MapFile {
public:
    virtual ~MapFile() {}
    virtual MapFile* vf01(const char* path) = 0;
    virtual void vf02() = 0;         // closes the file and forgets its path
    virtual void vf03() = 0;         // closes the file
    virtual const void* vf04() = 0;  // the loaded data
    virtual const void* vf05() = 0;  // the same
    virtual int vf06() = 0;          // 0 without a file; GUESS: size
    virtual const char* vf07() = 0;  // the path without a file
    virtual int vf08() = 0;          // status
    virtual int vf09() = 0;          // error
    virtual int vf10() = 0;          // whether loading is complete; requests a closed file again
};

}  // namespace XG
