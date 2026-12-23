#pragma once

#include "XG/MapFile.h"

namespace XG { namespace Game { namespace Battle {

class CharacterFileHandle;

// Minimum 16-byte source view from the owned factory and destruction paths.
// Slots 2..10 are declaration-only overrides. The results of slots 4..10 follow
// XG::MapFile, where MapFileEva and Lobby::CMapFile show them.
// The shared/folded physical targets are not implementations owned here.
class StageFile : public MapFile {
public:
    virtual ~StageFile();
    virtual MapFile* vf01(const char* path) override;
    virtual void vf02() override;
    virtual void vf03() override;
    virtual const void* vf04() override;
    virtual const void* vf05() override;
    virtual int vf06() override;
    virtual const char* vf07() override;
    virtual int vf08() override;
    virtual int vf09() override;
    virtual int vf10() override;

private:
    // Source construction helper for the factory; no separate native VA.
    explicit StageFile(const char* path);
    CharacterFileHandle* m_file;
};

}}}  // namespace XG::Game::Battle
