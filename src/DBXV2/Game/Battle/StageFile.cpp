#include "XG/Heap.h"
#include "Game/Battle/StageFile.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG { namespace Game { namespace Battle {

static_assert(sizeof(StageFile) == 0x10, "StageFile minimum source view");

inline StageFile::StageFile(const char* path)
    : m_file(Common::RequestFile(path, 1, 128)) {}

StageFile::~StageFile() {
    Common::ReleaseFile(m_file);
}

MapFile* StageFile::vf01(const char* path) {
    return new StageFile(path);
}

}}}  // namespace XG::Game::Battle
