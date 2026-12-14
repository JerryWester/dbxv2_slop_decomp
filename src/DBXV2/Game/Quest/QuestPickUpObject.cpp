// XG::Game::Quest::QuestPickUpObject
#include "Game/Quest/QuestPickUpObject.h"

#include "XG/Heap.h"
#include "Eva/EmCamera.h"
#include "Eva/EmModel.h"

// The name is released through the shared out-of-line std::string
// destructor (sub_140041a50), as in Lobby/CMain.cpp.
namespace std {
extern template basic_string<char>::~basic_string();
}

namespace XG {
namespace Game {
namespace Quest {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.
struct PickUpStyleChara {
    int GetIndex();  // sub_1407de420
    unsigned char m_unknown000[0x3d8];
    float m_unk3d8;
};

struct PickUpPlayer {
    void Func0c4570(int value);  // sub_1400c4570
    void SetMotion(int motion);  // sub_1400c3be0
    void Func0d6f60();           // sub_1400d6f60
    unsigned char m_unknown000[0x238];
    float m_view_distance238;
    unsigned char m_unknown23c[0x1a70 - 0x23c];
    Eva::EmVector m_position1a70;
};
PickUpStyleChara* sub_1408147f0(PickUpPlayer* player);

struct PickUpLocal {
    int GetIndex();  // sub_140092050
};

struct PickUpField {
    float GetPickUpRadius();  // sub_1401e0b30 (+0x2f54)
    int GetState();           // ICF 0x1400ada10 (+0x9c)
};

struct PickUpBattle {
    unsigned char m_unknown000[0x7c];
    PickUpLocal m_local7c;
    unsigned char m_unknown07d[0x3a58 - 0x7d];
    PickUpPlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    unsigned char* m_field4a58;
};
extern PickUpBattle* g_1415681c0;

struct PickUpCameraOwner {
    Eva::EmCamera* GetCamera();  // sub_1400b9180
};
extern PickUpCameraOwner* g_14157f168;

struct PickUpItemRecord {
    short m_unk00;
    short m_unk02;
    short m_unk04;
};
struct PickUpQuestView {
    unsigned char m_unknown000[0x750];
    unsigned char m_items750[0x918 - 0x750];
    void* m_unk918;
    void* m_unk920;
    void* m_items928;
};
extern PickUpQuestView* g_1415681b8;
PickUpItemRecord* sub_140808830(void* table, int id, float* out, void* items);
void sub_140240080(int a, int b, int c, int d);
void sub_140800d30(void* table, QuestPickUpObject* object);
void sub_1408037a0(void* table, int a, int b);

// The bounding sphere the frustum test reads (EMG_BOUNDING layout).
// The integer fields are stored as merged qword/dword zeros.
struct PickUpBounding {
    PickUpBounding(const Eva::EmVector& c, float r_sq, float d)
        : center(c), unk10(0), unk14(0), unk18(0), radius_sq(r_sq), unk20(0), unk24(0), unk28(0), diameter(d) {}

    Eva::EmVector center;
    int unk10;
    int unk14;
    int unk18;
    float radius_sq;
    int unk20;
    int unk24;
    int unk28;
    float diameter;
};

QuestPickUpObject::QuestPickUpObject() : m_item90(0), m_in_range94(0), m_unkb8(0), m_unkbc(0) {
    SetKind(0);
}

inline QuestPickUpObject::~QuestPickUpObject() {
    Release();
}

void QuestPickUpObject::Create() {
    QuestObject::Create();
    if (m_child58) {
        m_child58->m_unk1e8 = 0;
    }
    SetFlags(0x10000000, 1);
    SetFlags(0x20000000, 1);
    SetFlags(0x40000000, 1);
    SetFlags(static_cast<int>(0x80000000), 1);
    SetFlags(0x20000000, 0);
    m_in_range94 = 0;
    RegisterUpdateJob(0x14);
    RegisterDrawJob(0x17);
}

void QuestPickUpObject::OnPickUp(int player) {
    SetState(1);
    if (static_cast<unsigned int>(player) >= 14) {
        return;
    }
    PickUpPlayer* chara = g_1415681c0->m_players3a58[player];
    if (!chara) {
        return;
    }
    chara->Func0c4570(0x3b);
    chara->SetMotion(0x72ae);
    int index = -1;
    if (PickUpStyleChara* style = sub_1408147f0(chara)) {
        style->m_unk3d8 = 1.0f;
        index = style->GetIndex();
    }
    if (PickUpQuestView* quest = g_1415681b8) {
        float value = 0.0f;
        if (PickUpItemRecord* record = sub_140808830(quest->m_items928, m_item90, &value, quest->m_items750)) {
            sub_140240080(record->m_unk02, record->m_unk04, 1, index);
        }
        if (quest->m_unk918) {
            chara->Func0d6f60();
            vf15(-1);
        }
    }
}

void QuestPickUpObject::vf15(int) {
    PickUpQuestView* quest = g_1415681b8;
    if (quest && quest->m_unk918) {
        sub_140800d30(quest->m_unk918, this);
        if (quest->m_unk920) {
            sub_1408037a0(quest->m_unk920, m_unkb8, m_unkbc);
        }
    }
}

void QuestPickUpObject::Draw(Eva::EmDrawContext*) {
    if (TestFlags(0x10000000)) {
        TestFlags(0x20000000);
    }
}

void QuestPickUpObject::Update(float) {
    if (!TestFlags(0x10000000)) {
        return;
    }
    PickUpBattle* battle = g_1415681c0;
    if (!battle->m_field4a58) {
        return;
    }
    PickUpField* field = reinterpret_cast<PickUpField*>(battle->m_field4a58 + 0x1ba70);
    float radius = field->GetPickUpRadius();
    unsigned int index = battle->m_local7c.GetIndex();
    if (index >= 14) {
        return;
    }
    PickUpPlayer* player = battle->m_players3a58[static_cast<int>(index)];
    if (!player) {
        return;
    }
    Eva::EmVector delta = m_position60 - player->m_position1a70;
    if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z > radius * radius) {
        if (m_in_range94) {
            SetFlags(0x20000000, 0);
            m_in_range94 = 0;
        }
        return;
    }
    if (m_in_range94 || field->GetState() != 2) {
        return;
    }
    Eva::EmCamera* camera = g_14157f168->GetCamera();
    if (!camera) {
        return;
    }
    PickUpBattle* battle2 = g_1415681c0;
    int local = battle2->m_local7c.GetIndex();
    if (static_cast<unsigned int>(local) >= 14) {
        return;
    }
    PickUpPlayer* viewer = battle2->m_players3a58[local];
    if (!viewer) {
        return;
    }
    PickUpBounding bounding(m_position60, 1.0f, 2.0f);
    Eva::EmFrustum frustum;
    frustum.SetPerspectiveFovLH(camera->GetFovY(), camera->GetAspect(), camera->GetNearClip(),
                                viewer->m_view_distance238);
    Eva::EmVector out;
    if (Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &camera->GetViewMatrix(), &frustum,
                                      reinterpret_cast<const Eva::EMG_BOUNDING*>(&bounding))) {
        SetFlags(0x20000000, 1);
        m_in_range94 = 1;
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
