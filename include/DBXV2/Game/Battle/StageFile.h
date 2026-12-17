#pragma once

#include "XG/MapFile.h"

namespace XG { namespace Game { namespace Battle {

class CharacterFileHandle;

// Minimum 16-byte source view from the owned factory and destruction paths.
// Slots 2..10 are declaration-only overrides with unrecovered prototypes;
// their shared/folded physical targets are not implementations owned here.
class StageFile : public MapFile {
public:
    virtual ~StageFile();
    virtual MapFile* vf01(const char* path) override;
    virtual void vf02() override;
    virtual void vf03() override;
    virtual void vf04() override;
    virtual void vf05() override;
    virtual void vf06() override;
    virtual void vf07() override;
    virtual void vf08() override;
    virtual void vf09() override;
    virtual void vf10() override;

private:
    // Source construction helper for the factory; no separate native VA.
    explicit StageFile(const char* path);
    CharacterFileHandle* m_file;
};

}}}  // namespace XG::Game::Battle
