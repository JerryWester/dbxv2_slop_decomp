#include "Game/SystemResourceManager.h"
#include "Game/Common/FileSystemAccess.h"

int sub_1402b9ac0();  // version of the game (GUESS)

namespace XG { namespace Game {

SystemResourceManager::SystemResourceManager() : m_files(FILE_COUNT, nullptr) {
}

inline SystemResourceManager::~SystemResourceManager() {
    Release();
}

void SystemResourceManager::Release() {
    for (int i = 0; i < GetFileCount(); ++i) {
        // Files 27 to 32 are skipped below version 8 (GUESS: meaning of the number).
        if (i >= 27 && i <= 32 && sub_1402b9ac0() < 8) continue;
        Common::IFileHandle* file = m_files.at(i);
        if (file != nullptr) Common::ReleaseFile(reinterpret_cast<Battle::CharacterFileHandle*>(file));
    }
    m_files.assign(FILE_COUNT, nullptr);
}

const void* SystemResourceManager::GetFile3() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(3);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile1() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(1);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetCostumeTable() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(4);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile7() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(7);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile5() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(5);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile8(int kind) const {
    if (GetFileCount() > 0) {
        const void* data = GetData(kind == 12 ? 9 : 8);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetSkillCameraTable() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(2);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile33() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(33);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile34() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(34);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetCharaFile(int kind) const {
    if (GetFileCount() <= 0) return nullptr;
    const void* data = nullptr;
    switch (kind) {
    case 0: data = GetData(11); break;
    case 1: data = GetData(12); break;
    case 2: data = GetData(13); break;
    case 3: data = GetData(14); break;
    case 4: data = GetData(15); break;
    case 5: data = GetData(16); break;
    case 6: data = GetData(17); break;
    case 7: data = GetData(18); break;
    case 8: data = GetData(19); break;
    case 9: data = GetData(20); break;
    case 10: data = GetData(21); break;
    case 11: data = GetData(22); break;
    case 12: data = GetData(23); break;
    case 13: data = GetData(24); break;
    }
    return data;
}

const void* SystemResourceManager::GetFile25() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(25);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile26() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(26);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetLargeCharaTable() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(10);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetBodyActionTable() const {
    if (GetFileCount() > 0) {
        const void* data = GetData(6);
        if (data != nullptr) return data;
    }
    return nullptr;
}

const void* SystemResourceManager::GetFile27(int kind) const {
    if (GetFileCount() <= 0) return nullptr;
    const void* data = nullptr;
    switch (kind) {
    case 0: data = GetData(27); break;
    case 1: data = GetData(28); break;
    case 2: data = GetData(29); break;
    case 3: data = GetData(30); break;
    case 4: data = GetData(31); break;
    case 5: data = GetData(32); break;
    }
    return data;
}

}}  // namespace XG::Game
