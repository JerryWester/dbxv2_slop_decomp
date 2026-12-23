#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG {
class OggyLibrary;
namespace Game { namespace Common {
// Shared movie library other movies import from (RTTI, vtable 0x140fa6108).
// GUESS: method and member names.
class OggyLibraryBase {
public:
    OggyLibraryBase();                                                             // 0x1402c70c0
    virtual ~OggyLibraryBase();                                                    // ??_G 0x1402c7370
    virtual void vf01();                                                           // 0x1402c7d90, calls Release
    virtual void Release();                                                        // 0x1402c7c50
    void SetFiles(const char* movie, const char* textures, int flags, int resolve);  // 0x1402c80d0
    void RequestFiles();                                                           // 0x1402c84b0
    int IsLoaded();                                                                // 0x1402c7de0
    // Creates the library from the loaded files and lets go of these.
    void Register(const char* import_name);                                        // 0x1402c7440
private:
    void ReleaseFiles();                                                           // 0x1402c8250

    Battle::CharacterFileTable m_files08;    // movie and textures
    OggyLibrary* m_library28;
    std::string m_name30;                    // path of the third file, none when empty
    unsigned int m_flags50;                  // its load flags
    Battle::CharacterFileHandle* m_file58;   // its request
};
static_assert(sizeof(OggyLibraryBase) == 0x60, "observed allocation");
}}}
