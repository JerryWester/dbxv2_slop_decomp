#include "Game/FileLoaderAdapter.h"

#include <cstddef>

#include "XG/Heap.h"

namespace XG {
namespace Game {

static_assert(offsetof(FileLoaderAdapter, m_files) == 0x08, "FileLoaderAdapter file table offset");
static_assert(sizeof(FileLoaderAdapter) == 0x28, "FileLoaderAdapter size");

FileLoaderAdapter::FileLoaderAdapter(int count) : m_files(count) {}

void FileLoaderAdapter::Request(int index, const char* path, int enable) {
    Battle::SetCharacterFile(&m_files, index, path, enable, 0x80);
}

void FileLoaderAdapter::Execute() {
    Battle::RequestCharacterFiles(&m_files);
}

int FileLoaderAdapter::IsCompleted() {
    return Battle::AreCharacterFilesReady(&m_files);
}

const void* FileLoaderAdapter::GetData(int index) {
    return Battle::GetLoadedCharacterFile(&m_files, index);
}

void FileLoaderAdapter::ReleaseData(int index) {
    Battle::ResetCharacterFile(&m_files, index);
}

}  // namespace Game
}  // namespace XG
