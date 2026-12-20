#include "Game/Common/Message/CTextDrawResource.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Message {

inline CTextDrawResource::~CTextDrawResource() {
    Battle::ReleaseCharacterFiles(&m_files);
    m_requested = 0;
}

CTextDrawResource* GetSharedTextDrawResource() {
    if (!g_141582dc0)
        g_141582dc0 = XG_NEW CTextDrawResource("data/system/iggy/systext.iggy");
    return g_141582dc0;
}

void CTextDrawResource::Request() {
    Release();
    Battle::RequestCharacterFiles(&m_files);
    m_requested = 1;
}

int CTextDrawResource::IsLoading() {
    if (m_requested && !Battle::AreCharacterFilesReady(&m_files))
        return 1;
    return 0;
}

int CTextDrawResource::IsReady() {
    if (m_requested && Battle::AreCharacterFilesReady(&m_files))
        return 1;
    return 0;
}

void CTextDrawResource::Release() {
    Battle::ReleaseCharacterFiles(&m_files);
    m_requested = 0;
}

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
