#include "XG/Heap.h"
#include "Game/Quest/ArchiveFlow.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Quest/ArchiveFlowScript.h"

namespace XG {
namespace Game {
namespace Quest {

int IsPartner(int chara);  // 0x1404c1840

ArchiveFlow::ArchiveFlow() : m_script00(nullptr), m_files08(nullptr), m_isReady10(0) {
    Release();
    m_script00 = new (nullptr, -1, nullptr) ArchiveFlowScript();
    m_files08 = new (nullptr, -1, nullptr) Battle::CharacterFileTable(1);
}

ArchiveFlow::~ArchiveFlow() {
    Release();
}

void ArchiveFlow::Finish() {
    if (m_files08 != nullptr && Battle::AreCharacterFilesReady(m_files08)) {
        if (m_files08 != nullptr && m_script00 != nullptr) {
            m_script00->SetData(const_cast<void*>(Battle::GetLoadedCharacterFile(m_files08, 0)), "AFS");
            m_isReady10 = 1;
        }
    }
}

void ArchiveFlow::Release() {
    if (m_script00 != nullptr) {
        delete m_script00;
        m_script00 = nullptr;
    }
    if (m_files08 != nullptr) {
        Battle::ResetCharacterFile(m_files08, 0);
        Battle::ReleaseCharacterFiles(m_files08);
        delete m_files08;
        m_files08 = nullptr;
    }
    m_isReady10 = 0;
}

int ArchiveFlow::GetColumn(int chara, int id) {
    switch (GetValue(chara, id)) {
    case 0:
    case 4:
    case 8:
        return 0;
    case 1:
    case 5:
    case 9:
        return 1;
    case 2:
    case 6:
    case 10:
        return 2;
    case 3:
    case 7:
    case 11:
        return 3;
    }
    return -1;
}

int ArchiveFlow::GetValue(int chara, int id) {
    if (m_isReady10 && m_script00 != nullptr) {
        const ArchiveFlowScriptRecord* record = m_script00->FindRecord(id);
        if (record != nullptr) {
            if (!IsPartner(chara)) {
                if (chara < 0 || chara == 0x3f) {
                    return record->m_others04;
                }
                return -1;
            }
            return record->m_partners08[chara];
        }
    }
    return -1;
}

int ArchiveFlow::GetRow(int chara, int id) {
    switch (GetValue(chara, id)) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 0;
    case 4:
    case 5:
    case 6:
    case 7:
        return 1;
    case 8:
    case 9:
    case 10:
    case 11:
        return 2;
    }
    return -1;
}

void ArchiveFlow::Reset() {
    Release();
    m_script00 = new (nullptr, -1, nullptr) ArchiveFlowScript();
    m_files08 = new (nullptr, -1, nullptr) Battle::CharacterFileTable(1);
}

int ArchiveFlow::IsLoaded() {
    return m_files08 != nullptr ? Battle::AreCharacterFilesReady(m_files08) : 0;
}

void ArchiveFlow::Request() {
    if (m_files08 != nullptr) {
        Battle::SetCharacterFile(m_files08, 0, "data/quest/XEVENT/MenuArchiveFlow.afs", 0, 0x80);
        Battle::RequestCharacterFiles(m_files08);
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
