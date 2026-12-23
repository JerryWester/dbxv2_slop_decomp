#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "GE/Resource.h"
#include <array>
#include <string>
#include <unordered_map>
#undef interface  // a macro of the Windows headers, a member name below

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Only these owned references' release dispatch is observed;
// this is a borrowed interface prefix, not a complete middleware definition.
struct FesTextureHandlePrefix {
    struct Interface { void (*release)(FesTextureHandlePrefix* self); };
    const Interface* interface;
};

// Observed vector stride is 0x28; its external element cleanup destroys the
// leading wide string. The remaining eight bytes and original type are unknown.
struct FesTextureRecord {
    ~FesTextureRecord();
    std::wstring text;
    unsigned char opaque20[8];
};

// GUESS: original nominal identity is unknown. This shared menu texture state
// was first exposed through FesGeneralReception. The required 0xa0-byte view
// covers the reviewed methods, not a complete original allocation/API claim.
class FesReceptionState {
public:
    FesReceptionState();
    ~FesReceptionState();
    void RequestTextures(int kind, int first, int second);

private:
    Battle::CharacterFileTable m_files00;
    int m_registered20;
    int m_service_id24;
    int m_kind28;
    FesTextureHandlePrefix* m_handles30[2];
    std::vector<FesTextureRecord> m_records40;
    int m_value58;
    // Observed node key is four bytes, followed by two resource pointers.
    // Key meaning and original hash/equality types remain unknown; listed
    // methods only initialize, iterate and clear this working container view.
    std::unordered_map<int, std::array<GE::Resource*, 2>> m_resources60;
};
}}}  // namespace XG::Game::Menu
