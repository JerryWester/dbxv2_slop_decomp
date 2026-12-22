#pragma once

namespace XG { namespace Game { namespace Common {
// Shared movie library other movies import from. GUESS: method names; only the
// calls observed in the menu lists are declared and the storage is opaque.
class OggyLibraryBase {
public:
    OggyLibraryBase();                                                             // 0x1402c70c0
    virtual ~OggyLibraryBase();
    void SetFiles(const char* movie, const char* textures, int flags, int resolve);  // 0x1402c80d0
    void RequestFiles();                                                           // 0x1402c84b0
    int IsLoaded();                                                                // 0x1402c7de0
    void Register(const char* import_name);                                        // 0x1402c7440
private:
    void* m_unknown08[11];
};
static_assert(sizeof(OggyLibraryBase) == 0x60, "observed allocation");
}}}
