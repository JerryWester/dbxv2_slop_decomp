#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "GE/Resource.h"
#include <array>
#include <string>
#include <unordered_map>
#undef interface  // a macro of the Windows headers, a member name below

namespace XG {
namespace Eva {
class EmTextureContainer;
}
namespace Game { namespace Menu {
// How often a picture with the same name was loaded: each new one gets the
// next number, so that the movies see it as another texture. GUESS: names.
struct FesTextureRecord {
    FesTextureRecord() : text(L""), count(0) {}
    std::wstring text;
    int count;  // +0x20
};
static_assert(sizeof(FesTextureRecord) == 0x28, "stride of the vector");

// GUESS: original nominal identity is unknown. This shared menu texture state
// was first exposed through FesGeneralReception. The required 0xa0-byte view
// covers the reviewed methods, not a complete original allocation/API claim.
class FesReceptionState {
public:
    FesReceptionState();   // 0x14068c720
    ~FesReceptionState();  // 0x14068c7d0

    // `kind` picks up to two files; it is also the number of the texture set of
    // the movies that gets their pictures.
    void RequestTextures(int kind, int first, int second);  // 0x14068f040
    void RequestTextures(int kind, int id);                 // 0x14068ef60, kinds 12, 13 and 34
    // Makes the textures and gives them to the movies under their names.
    void Register(int kind, const wchar_t* format);  // 0x14068e650
    void AddTextures(int kind);                      // 0x14068c960, those that came later
    void ReplaceFigure(int kind);                    // 0x14068d1c0
    Eva::EmTextureContainer* GetTextures(int kind, unsigned int index);  // 0x14068d490
    void Release();                                                      // 0x14068cee0
    // The name under which a movie finds a picture; `name_kind` is the number
    // of its file, not `kind`. The use of the other arguments depends on it.
    void GetTextureName(std::wstring* name, int name_kind, int id, const wchar_t* text, int number,
                        const wchar_t* format);  // 0x14068d560

private:
    Battle::CharacterFileTable m_files00;
    int m_registered20;
    int m_texture_set24;
    int m_kind28;
    Eva::EmTextureContainer* m_textures30[2];
    std::vector<FesTextureRecord> m_records40;
    int m_count58;  // pictures of the last file
    // Observed node key is four bytes, followed by two resource pointers.
    // Key meaning and original hash/equality types remain unknown; listed
    // methods only initialize, iterate and clear this working container view.
    std::unordered_map<int, std::array<GE::Resource*, 2>> m_resources60;
};
}}}  // namespace XG::Game::Menu
