#pragma once
// XG::MapFileEva: a map file read through the Eva file system.
#include <string>

#include "XG/Heap.h"
#include "Eva/IEmFile.h"
#include "Eva/IEmFileSystem.h"
#include "XG/MapFile.h"

namespace XG {

// GUESS: member and helper names.
class MapFileEva : public MapFile {
public:
    // A nonzero `flag` adds 0x1000 to the load flags.
    MapFileEva(const char* path, int flag) {
        unsigned int flags = flag ? 0x5001 : 0x4001;
        m_file = Eva::IEmFileSystem::GetInstance()->Load(path, flags);
        if (m_file) m_path = path;
    }
    virtual ~MapFileEva() { MapFileEva::vf02(); }
    virtual MapFile* vf01(const char* path) override {
        return new (nullptr, -1, nullptr) MapFileEva(path, 0);
    }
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
    virtual int vf06() override {
        if (!m_file) return 0;
        return m_file->GetSize();
    }
    virtual const char* vf07() override {
        if (!m_file) return m_path.c_str();
        return m_file->GetName();
    }
    virtual int vf08() override {
        if (!m_file) return 0;
        return m_file->GetStatus();
    }
    virtual int vf09() override {
        if (!m_file) return 0;
        return m_file->GetError();
    }
    virtual int vf10() override {
        if (!m_file) {
            const char* path = m_path.c_str();
            m_file = Eva::IEmFileSystem::GetInstance()->Load(path, 0x4001);
            if (m_file) m_path = std::string();
            return 0;
        }
        return m_file->IsComplete() ? 1 : 0;
    }

private:
    Eva::IEmFile* m_file;  // +0x08
    std::string m_path;    // +0x10
};

static_assert(sizeof(MapFileEva) == 0x30, "MapFileEva size");

}  // namespace XG
