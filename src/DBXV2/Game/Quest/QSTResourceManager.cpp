#include "Game/Quest/QSTResourceManager.h"
#include "XG/Heap.h"

#include <string>

// The path is built through the shared out-of-line std::string members.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);
extern template basic_string<char>& basic_string<char>::append(const char*, size_t);
}

namespace XG {
namespace Game {
namespace Quest {

// GUESS: a loaded quest map and its locator nodes.
struct QstMapNode {
    unsigned char m_unknown00[0xa0];
    Eva::EmMatrix m_worlda0;  // rows at +0xa0..+0xd0; +0xd0 is the position
};

struct QstMap {
    unsigned char m_unknown00[0x18];
    int m_handle18;
};

QstMap* sub_140343dd0(const void* file, const char* dir, int index, int flags);
void sub_140344520(QstMap* map, void* scene, int a, int b, int c, int d);
QstMapNode* sub_140345d30(QstMap* map, const char* name);
int sub_140346590(QstMap* map);
void sub_140348520(int handle, int value);
int sub_1402dca90(const char* path);  // nonzero when the file exists

namespace {

// GUESS: one entry of the stage table (dat_140fa74b0, 0x28 bytes).
struct QstStage {
    const char* m_dir00;
    const char* m_code08;
    unsigned char m_unknown10[0x18];
};

// GUESS: the battle system (dat_1415681c0).
struct QstBattleSystem {
    unsigned char m_unknown0000[0x88];
    int m_stage88;
    unsigned char m_unknown008c[0x6f00 - 0x8c];
    void* m_scene6f00;
};

// GUESS: the row-vector transform of v (w taken as 1) by the rotation rows,
// placed on vW.
inline Eva::EmVector TransformCoord(Eva::EmVector v, Eva::EmMatrix m) {
    Eva::EmVector x, y, z;
    x.v = _mm_set1_ps(v.x);
    y.v = _mm_set1_ps(v.y);
    z.v = _mm_set1_ps(v.z);
    return x * m.Row(0) + y * m.Row(1) + z * m.Row(2) + Eva::EmMathConst::vW;
}

}  // namespace

extern QstStage g_140fa74b0[];
extern QstBattleSystem* g_1415681c0;

QSTResourceManager::QSTResourceManager() : m_files08(1), m_map28(nullptr), m_exists30(0) {}

void QSTResourceManager::Release() {
    Battle::ReleaseCharacterFiles(&m_files08);
    if (m_map28) {
        sub_140348520(m_map28->m_handle18, 0);
        m_map28 = nullptr;
    }
    m_exists30 = 0;
}

QstMapNode* QSTResourceManager::GetLocator(const char* name, QstMap* map, Eva::EmVector* pos,
                                           Eva::EmVector* dir) {
    if (!m_exists30 || !name) {
        return nullptr;
    }
    if (!map) {
        map = m_map28;
        if (!map) {
            return nullptr;
        }
    }
    QstMapNode* node = sub_140345d30(map, name);
    if (node) {
        if (pos) {
            *pos = node->m_worlda0.Row(3);
        }
        if (dir) {
            *dir = TransformCoord(Eva::EmMathConst::vZ, node->m_worlda0);
        }
    }
    return node;
}

int QSTResourceManager::IsReady() {
    if (!m_exists30) {
        return 1;
    }
    if (m_map28 && sub_140346590(m_map28)) {
        return Battle::AreCharacterFilesReady(&m_files08);
    }
    return 0;
}

void QSTResourceManager::Load() {
    const QstStage& stage = g_140fa74b0[g_1415681c0->m_stage88];
    std::string path(stage.m_dir00);
    path += stage.m_code08;
    path.append("_QST.map", 8);
    m_exists30 = sub_1402dca90(path.c_str());
    if (m_exists30) {
        Battle::SetCharacterFile(&m_files08, 0, path.c_str(), 1, 0x80);
        Battle::RequestCharacterFiles(&m_files08);
    }
}

void QSTResourceManager::Start() {
    if (m_exists30 && m_map28) {
        QstBattleSystem* battle = g_1415681c0;
        if (battle) {
            sub_140344520(m_map28, battle->m_scene6f00, 1, 0, 0, 0);
        }
    }
}

void QSTResourceManager::Update() {
    if (!m_exists30 || !Battle::AreCharacterFilesReady(&m_files08) || m_map28) {
        return;
    }
    std::string dir(g_140fa74b0[g_1415681c0->m_stage88].m_dir00);
    m_map28 = sub_140343dd0(Battle::GetLoadedCharacterFile(&m_files08, 0), dir.c_str(), -1, 0);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
