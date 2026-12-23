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
void CreateFileSystem();               // 0x1402dc940
void DestroyFileSystem();              // 0x1402dc9c0
int FileExists(const char* path);      // 0x1402dca90
int HasFileSystem();

}  // namespace Common
}  // namespace Game
}  // namespace XG
