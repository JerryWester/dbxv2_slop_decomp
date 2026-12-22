#pragma once
// XG::MapFileEva: a map file read through the Eva file system.
#include <string>

#include "Eva/IEmFile.h"
#include "XG/MapFile.h"

namespace XG {

// GUESS: member and helper names.
class MapFileEva : public MapFile {
public:
    // A nonzero `flag` adds 0x1000 to the load flags.
    MapFileEva(const char* path, int flag);
    virtual ~MapFileEva() { MapFileEva::vf02(); }
    virtual MapFile* vf01(const char* path) override;
    virtual void vf02() override {
        MapFileEva::vf03();
        m_path = std::string();
    }
    virtual void vf03() override {
        if (m_file) {
            m_file->Uninstantiate();
            m_file = nullptr;
        }
    }
    virtual const void* vf04() override;  // 0x14019b350, folded; not read
    virtual const void* vf05() override;  // 0x14019b350
    virtual int vf06() override;
    virtual const char* vf07() override;
    virtual int vf08() override;
    virtual int vf09() override;
    virtual int vf10() override;

private:
    Eva::IEmFile* m_file;  // +0x08
    std::string m_path;    // +0x10
};

static_assert(sizeof(MapFileEva) == 0x30, "MapFileEva size");

}  // namespace XG
