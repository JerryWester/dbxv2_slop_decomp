#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/TextDrawResource.h"

namespace XG {
namespace Game {
namespace Common {
namespace Message {

class CTextDrawResource : public TextDrawResource {
public:
    // Inline construction order and path type are recovered from the shared
    // factory. The original constructor's unexported signature is unknown.
    explicit CTextDrawResource(const char* path)
        : m_files(1),
          m_fileIndex(Battle::AppendCharacterFile(&m_files, path, 0, 0x80)),
          m_requested(0) {}

    virtual ~CTextDrawResource() {
        Battle::ReleaseCharacterFiles(&m_files);
        m_requested = 0;
    }
    virtual void Request() override;
    virtual int IsLoading() override;
    virtual int IsReady() override;
    virtual void Release() override;

    // Inlined reads observed in the text-array initializer.
    const void* GetData() const {
        return Battle::GetLoadedCharacterFile(&m_files, m_fileIndex);
    }
    unsigned int GetSize() const {
        return Battle::GetLoadedCharacterFileSize(&m_files, m_fileIndex);
    }

private:
    Battle::CharacterFileTable m_files;  // +0x08..+0x28
    int m_fileIndex;                    // +0x28, AppendCharacterFile result
    int m_requested;                    // +0x2c
};

static_assert(sizeof(CTextDrawResource) == 0x30, "CTextDrawResource allocation");

// Shared registration observed in the separately scoped creation/factory sites.
extern CTextDrawResource* g_141582dc0;

// The factory ignores its incoming receiver; its original owner is unknown.
CTextDrawResource* GetSharedTextDrawResource();
// Behaviour-derived name; its original enclosing owner is unknown.
void ReloadSharedTextDrawResource();
void DestroySharedTextDrawResource();

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
