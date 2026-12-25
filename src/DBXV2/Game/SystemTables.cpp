#include "Game/SystemTables.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Common/AuraFile.h"
#include <string.h>

namespace XG { namespace Game {

void CameraActionTable::Prepare() {
    if (sign00 != '!' && strncmp(magic01, "ACM", 3) == 0 && 0xfffe == endian04) {
        SetOffsets();
        sign00 = '!';
    }
}

const CameraActionNode* CameraActionTable::GetRoot() const {
    return reinterpret_cast<const CameraActionNode*>(reinterpret_cast<const char*>(this) + offset08);
}

namespace {
inline CameraActionNode* GetChild(CameraActionNode* node, int index) {
    return reinterpret_cast<CameraActionNode*>(reinterpret_cast<char*>(node) + node->offset0c) + index;
}
inline unsigned int GetDistance(const void* from, const void* to) {
    return static_cast<unsigned int>(static_cast<const char*>(to) - static_cast<const char*>(from));
}
}  // namespace

void CameraActionTable::SetOffsets() {
    char* base = reinterpret_cast<char*>(this);
    unsigned short pos = header_size06;
    offset08 = pos;
    CameraActionNode* root = reinterpret_cast<CameraActionNode*>(base + offset08);
    pos += sizeof(CameraActionNode);
    root->offset0c = pos - offset08;
    pos += 2 * sizeof(CameraActionNode);

    CameraActionNode* actions = reinterpret_cast<CameraActionNode*>(base + pos);
    int num = 0;
    for (unsigned short i = 0; i < 2; ++i) {
        root = reinterpret_cast<CameraActionNode*>(base + offset08);
        GetChild(root, i)->offset0c = GetDistance(GetChild(root, i), actions + num);
        num += 17;
    }
    pos += 2 * 17 * sizeof(CameraActionNode);

    CameraActionNode* steps = reinterpret_cast<CameraActionNode*>(base + pos);
    num = 0;
    for (unsigned short i = 0; i < 2; ++i) {
        CameraActionNode* group = GetChild(reinterpret_cast<CameraActionNode*>(base + offset08), i);
        for (unsigned short j = 0; j < 17; ++j) {
            CameraActionNode* action = GetChild(group, j);
            action->offset0c = GetDistance(action, steps + num);
            num += 3;
        }
    }
    pos += 2 * 17 * 3 * sizeof(CameraActionNode);

    CameraActionEffect* effects = reinterpret_cast<CameraActionEffect*>(base + pos);
    num = 0;
    for (unsigned short i = 0; i < 2; ++i) {
        CameraActionNode* group = GetChild(reinterpret_cast<CameraActionNode*>(base + offset08), i);
        for (unsigned short j = 0; j < 17; ++j) {
            CameraActionNode* action = GetChild(group, j);
            for (unsigned short k = 0; k < 3; ++k) {
                CameraActionNode* step = GetChild(action, k);
                const int count = step->num08;
                if (count != 0) {
                    step->offset0c = GetDistance(step, effects + num);
                    num += count;
                }
            }
        }
    }
}

namespace Common {

void AuraFile::Prepare() {
    if (m_sign00 != '!' && strncmp(m_magic01, "AUR", 3) == 0 && 0xfffe == m_endian04) m_sign00 = '!';
}

const AuraChara* FindAura(const AuraFile* file, int chara, int costume) {
    if (file == nullptr) return nullptr;
    for (int i = 0; i < file->m_num_charas18; ++i) {
        const AuraChara* row = &file->GetCharas()[i];
        if (row->m_chara00 == chara && row->m_costume04 == costume) return row;
    }
    return nullptr;
}

const AuraChara* AuraFile::GetCharas() const {
    if (m_num08 <= 0 || m_chara_offset1c < HEADER_SIZE) return nullptr;
    return reinterpret_cast<const AuraChara*>(reinterpret_cast<const char*>(this) + m_chara_offset1c);
}

}  // namespace Common

namespace Battle {

// camera.cam
struct CameraSkillTable : SystemTableHeader {
    unsigned int num08;
    int version0c;

    void Prepare();  // 0x14085c5e0
};

static CameraSkillData s_defaultCamera = {0xffff};  // 0x1414c36a0
void SetDefaultSkillCamera();                       // 0x14085c6a0

void CameraSkillTable::Prepare() {
    if (sign00 != '!' && strncmp(magic01, "CAM", 3) == 0 && 0xfffe == endian04) sign00 = '!';
}

const CameraSkillData* GetSkillCamera(int chara, CameraSkillTable* table) {
    if (table == nullptr) {
        if (chara <= 0) {
            SetDefaultSkillCamera();
            return &s_defaultCamera;
        }
        return nullptr;
    }
    if (table->version0c != 1) {
        SetDefaultSkillCamera();
        return &s_defaultCamera;
    }
    for (unsigned int i = 0; i < table->num08; ++i) {
        const CameraSkillData* data =
            reinterpret_cast<const CameraSkillData*>(reinterpret_cast<const char*>(table) + table->header_size06) + i;
        if (data->m_id000 == chara) return data;
    }
    return nullptr;
}

static inline Vector4& AsVector4(float* v) { return *reinterpret_cast<Vector4*>(v); }

void SetDefaultSkillCamera() {
    if (s_defaultCamera.m_id000 == 0xfffe) return;
    s_defaultCamera.m_id000 = 0xfffe;

    CameraViewSet& nearSet = s_defaultCamera.m_near004;
    nearSet.distance00 = 5.0f;
    nearSet.interestRate04 = 0.5f;
    nearSet.turnRate08 = 2.0f;
    nearSet.heightRate10 = 0.5f;
    nearSet.fovY14 = 30.0f;
    nearSet.height18 = 5.0f;
    nearSet.distanceBelow1c = 1.0f;
    nearSet.pitchUp20 = 45.0f;
    nearSet.distanceAbove24 = 1.0f;
    nearSet.pitchDown28 = 45.0f;
    for (int i = 0; i < 7; ++i) {
        nearSet.kinds2c[i].distanceRate00 = 2.0f;
        nearSet.kinds2c[i].angle04 = 50.0f;
        nearSet.kinds2c[i].height08 = -0.25f;
    }

    CameraViewSet& farSet = s_defaultCamera.m_far084;
    farSet.distance00 = 50.0f;
    farSet.interestRate04 = 0.5f;
    farSet.turnRate08 = 4.0f;
    farSet.heightRate10 = 0.5f;
    farSet.fovY14 = 30.0f;
    farSet.height18 = 10.0f;
    farSet.distanceBelow1c = 1.0f;
    farSet.pitchUp20 = 45.0f;
    farSet.distanceAbove24 = 1.0f;
    farSet.pitchDown28 = 45.0f;
    for (int i = 0; i < 7; ++i) {
        farSet.kinds2c[i].distanceRate00 = 2.0f;
        farSet.kinds2c[i].angle04 = 50.0f;
        farSet.kinds2c[i].height08 = -0.25f;
    }

    Eva::EmVector position;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    position.w = 0.0f;
    Eva::EmVector interest;
    interest.x = 0.0f;
    interest.y = 0.0f;
    interest.z = 0.0f;
    interest.w = 0.0f;
    s_defaultCamera.m_common104.bone00 = -1;
    AsVector4(s_defaultCamera.m_common104.position04) = reinterpret_cast<const Vector4&>(position);
    AsVector4(s_defaultCamera.m_common104.interest14) = reinterpret_cast<const Vector4&>(interest);
    for (int j = 0; j < 3; ++j) {
        s_defaultCamera.m_steps128[j].bone00 = -1;
        AsVector4(s_defaultCamera.m_steps128[j].position04) = reinterpret_cast<const Vector4&>(position);
        AsVector4(s_defaultCamera.m_steps128[j].interest14) = reinterpret_cast<const Vector4&>(interest);
    }
}

}  // namespace Battle

const CharaBodyRow* FindCharaBody(const CharaBodyTable* table, int chara, int costume) {
    if (table == nullptr) return nullptr;
    const CharaBodyRow* rows = table->GetRows();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->num08; ++i) {
        const CharaBodyRow* row = &rows[i];
        if (row->chara00 == chara && row->costume02 == costume) return row;
    }
    return nullptr;
}

void CustomCharaTable::Prepare() {
    if (sign00 != '!' && strncmp(magic01, "CCL", 3) == 0 && 0xfffe == endian04) sign00 = '!';
}

const CustomCharaVariant* FindCustomCharaVariant(const CustomCharaTable* table, int id, int index) {
    if (table == nullptr) return nullptr;
    const CustomCharaRow* rows = table->GetRows();
    if (rows == nullptr) return nullptr;
    const CustomCharaRow* row = nullptr;
    for (unsigned int i = 0; i < table->num08; ++i) {
        if (rows[i].id00 == id) {
            row = &rows[i];
            break;
        }
    }
    if (row == nullptr || row->numVariants04 <= index) return nullptr;
    const CustomCharaVariant* variants = reinterpret_cast<const CustomCharaVariant*>(
        reinterpret_cast<const char*>(table) + table->offset0c + table->offsetVariants10);
    return variants + row->firstVariant08 + index;
}

const CustomCharaRow* FindCustomChara(const CustomCharaTable* table, int id) {
    if (table == nullptr) return nullptr;
    const CustomCharaRow* rows = table->GetRows();
    if (rows == nullptr) return nullptr;
    for (unsigned int i = 0; i < table->num08; ++i) {
        if (rows[i].id00 == id) return &rows[i];
    }
    return nullptr;
}

const CharaSoundTableRow* FindCharaSound(const CharaSoundTable* table, int chara, int costume) {
    if (table == nullptr) return nullptr;
    const CharaSoundTableRow* first = nullptr;
    const int num = table->num08;
    for (int i = 0; i < num; ++i) {
        const CharaSoundTableRow* row = &table->GetRows()[i];
        if (row->chara00 == chara) {
            if (first == nullptr) first = row;
            if (row->costume04 == costume) return row;
        }
    }
    return first;
}

void DemoMovieTable::Check() {
    if (strncmp(magic01, "DML", 3) == 0) {
        if (0xfffe != endian04 || header_size06 != 1) num08 = 0;
    }
}

const DemoMovieRow* FindDemoMovie(const DemoMovieTable* table, int id) {
    if (table == nullptr) return nullptr;
    const DemoMovieRow* rows = table->GetRows();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->num08; ++i) {
        if (rows[i].id00 == id) {
            if (rows[i].unk02 == -1) return nullptr;
            return &rows[i];
        }
    }
    return nullptr;
}

const BattleEventStageView* FindEventStageView(const BattleEventTable* table, int id) {
    if (table == nullptr) return nullptr;
    const BattleEventStageView* row = table->GetRows(table->list34);
    const long long num = table->list34.num00;
    for (long long i = 0; i < num; ++i, ++row) {
        if (row->id00 == id) return row;
    }
    return nullptr;
}

const BattleEventRow2c* FindEventRow2c(const BattleEventTable* table, int id) {
    if (table == nullptr) return nullptr;
    const BattleEventRow2c* row = table->GetRows(table->list2c);
    const long long num = table->list2c.num00;
    for (long long i = 0; i < num; ++i, ++row) {
        if (row->id00 == id) return row;
    }
    return nullptr;
}

const BattleEventRow14* FindEventRow14(const BattleEventTable* table, const char* name, int id) {
    if (table == nullptr) return nullptr;
    const BattleEventRow14* rows = table->GetRows(table->list14);
    for (int i = 0; i < table->list14.num00; ++i) {
        const BattleEventRow14* row = &rows[i];
        if (row->id04 == id && strcmp(row->name00, name) == 0) return row;
    }
    return nullptr;
}

const BattleEventRow1c* FindEventRow1c(const BattleEventTable* table, const char* name) {
    if (table == nullptr) return nullptr;
    const BattleEventRow1c* rows = table->GetRows(table->list1c);
    for (int i = 0; i < table->list1c.num00; ++i) {
        const BattleEventRow1c* row = &rows[i];
        if (strcmp(row->name00, name) == 0) return row;
    }
    return nullptr;
}

const BattleEventRow0c* FindEventRow0c(const BattleEventTable* table, int id) {
    if (table == nullptr) return nullptr;
    const BattleEventRow0c* row = table->GetRows(table->list0c);
    const long long num = table->list0c.num00;
    for (long long i = 0; i < num; ++i, ++row) {
        if (row->id00 == id) return row;
    }
    return nullptr;
}

const BattleEventRow24* FindEventRow24(const BattleEventTable* table, int id) {
    if (table == nullptr) return nullptr;
    const BattleEventRow24* row = table->GetRows(table->list24);
    const long long num = table->list24.num00;
    for (long long i = 0; i < num; ++i, ++row) {
        if (row->id00 == id) return row;
    }
    return nullptr;
}

int FriendshipLayoutTable::GetRows(unsigned int table, std::vector<const FriendshipLayoutRow*>* rows) const {
    if (table >= GetTableCount()) return 0;
    const int count = GetTableEntryCount(table);
    rows->clear();
    rows->resize(count);
    for (int i = 0; i < count; ++i) {
        const FriendshipLayoutRow* row =
            static_cast<const FriendshipLayoutRow*>(GetData2D(sizeof(FriendshipLayoutRow), i, table));
        (*rows)[i] = row;
    }
    return 1;
}

int OptionMusicRow::GetBank() const {
    static const struct {
        int kind;
        int bank;
    } banks[] = {{0, -1}, {1, 1}, {2, 416}, {3, 417}, {4, 422}, {5, -1}};
    for (int i = 0; i < sizeof(banks) / sizeof(banks[0]); ++i) {
        if (banks[i].kind == unk00) return banks[i].bank;
    }
    return -1;
}

const OptionMusicRow* OptionMusicTable::GetRow(int group, int index) const {
    if (group < 0 || group > 3) group = 0;
    if (index < 0 || index >= num08[group]) index = 0;
    int first = 0;
    switch (group) {
    case 0: first = 0; break;
    case 1: first = num08[0]; break;
    case 2: first = num08[0] + num08[1]; break;
    case 3: first = num08[0] + num08[1] + num08[2]; break;
    }
    return reinterpret_cast<const OptionMusicRow*>(reinterpret_cast<const char*>(this) + header_size06) + (first + index);
}

int OptionMusicTable::GetCount(int group) const {
    if (group < 0 || group > 3) group = 0;
    return num08[group];
}

void OptionMusicTable::Prepare() {
    if (sign00 != '!' && strncmp(magic01, "OBL", 3) == 0 && 0xfffe == endian04) sign00 = '!';
}

}}  // namespace XG::Game
