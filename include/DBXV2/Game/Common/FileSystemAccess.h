#pragma once

namespace XG {
namespace Game {

namespace Battle {
class CharacterFileHandle;
}

namespace Common {

class IFileSystem;
extern IFileSystem* g_fileSystem;

Battle::CharacterFileHandle* RequestFile(const char* path, unsigned int loadFlags, unsigned int requestFlags);
Battle::CharacterFileHandle* OpenFileImmediate(const char* path);
void ReleaseFile(Battle::CharacterFileHandle* handle);
IFileSystem* GetFileSystem();
int HasFileSystem();

}  // namespace Common
}  // namespace Game
}  // namespace XG
