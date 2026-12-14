// XG::Game::Quest::QuestHudObject
#include "Game/Quest/QuestHudObject.h"

#include "XG/Heap.h"
#include <emmintrin.h>
#include "Game/Common/Message/File.h"
#include "Game/Quest/QuestObject.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_1402c7560(OggyBase* oggy, int index, int value);  // shared UI helper
}
namespace Quest {

namespace {

// Borrowed views of external services; only the accessed members are typed.
struct QuestHudVfxParam {
    QuestHudVfxParam()
        : m_id(0),
          m_owner(nullptr),
          m_pos(Eva::EmMathConst::vW),
          m_up(Eva::EmMathConst::vY),
          m_dir(Eva::EmMathConst::vW),
          m_scale(Eva::EmMathConst::vOne),
          m_unk50(0),
          m_unk54(0.0f),
          m_unk58(0),
          m_unk5c(0),
          m_unk60(0),
          m_unk64(-1),
          m_unk68(0) {
        // Retail stores this zero with movdqa: an integer-typed zero.
        m_unk70.v = _mm_castsi128_ps(_mm_setzero_si128());
    }

    int m_id;
    int m_pad04;
    Vfx::IVfxOwner* m_owner;
    Eva::EmVector m_pos;
    Eva::EmVector m_up;
    Eva::EmVector m_dir;
    Eva::EmVector m_scale;
    int m_unk50;
    float m_unk54;
    unsigned short m_unk58;
    unsigned short m_pad5a;
    int m_unk5c;
    int m_unk60;
    int m_unk64;
    int m_unk68;
    int m_pad6c;
    Eva::EmVector m_unk70;
};
static_assert(sizeof(QuestHudVfxParam) == 0x80, "vfx request size");

}  // namespace

struct QuestHudVfxManager {
    void Stop(Vfx::IVfxOwner* owner, unsigned int mask, int arg3);  // sub_140963930
    void Play(const QuestHudVfxParam* param, int group, int sub_id, int stop_flag, int a5, int a6);  // 0x140965080
};
extern QuestHudVfxManager* g_141568368;

struct QuestHudPlayer {
    int GetState();               // sub_1400c8bb0 (+0x22ec)
    Eva::EmVector GetPosition() const { return m_position1a70; }
    unsigned char m_unknown000[0x44];
    int m_unk44;
    unsigned char m_unknown048[0x1a70 - 0x48];
    Eva::EmVector m_position1a70;
};
int sub_140818520(int id);

struct QuestHudLocal {
    int GetIndex();  // sub_140092050
};

struct QuestHudBattle {
    QuestHudPlayer* GetLocalPlayer();  // sub_14014d100

    unsigned char m_unknown000[0x7c];
    QuestHudLocal m_local7c;
    unsigned char m_unknown07d[0x3a58 - 0x7d];
    QuestHudPlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    unsigned char* m_hud4a58;
};
extern QuestHudBattle* g_1415681c0;

struct QuestHudQuestView {
    unsigned char m_unknown000[0x900];
    void* m_text900;
};
extern QuestHudQuestView* g_1415681b8;
void* sub_140800870(void* table, int kind);

QuestHudObject::QuestHudObject() : Menu::OggyBase(1, 10) {
    m_label1e0 = nullptr;
    m_unk1e8 = 0;
    m_flags1ec = 0;
    m_owner1f0 = nullptr;
    m_vfx1f8 = nullptr;
    vf03();
}

inline void QuestHudObject::StopEffect() {
    if (m_flags1ec & 2) {
        g_141568368->Stop(m_vfx1f8, 0xffffffffu, -1);
        m_flags1ec &= ~2u;
    }
}

inline void QuestHudObject::vf04() {
    Common::OggyBase::vf04();
    StopEffect();
    if (m_vfx1f8) {
        delete m_vfx1f8;
        m_vfx1f8 = nullptr;
    }
}

inline QuestHudObject::~QuestHudObject() {
    vf04();
}

inline void QuestHudObject::vf03() {
    Common::OggyBase::vf03();
    m_vfx1f8 = XG_NEW QuestVfxOwner;
    sub_1402c75d0(0x13);
    Menu::sub_1402c7560(this, 0x17, 0);
    if (unsigned char* hud = g_1415681c0->m_hud4a58) {
        m_label1e0 = reinterpret_cast<QuestHudLabel*>(hud + 0x1fc70);
    }
}

inline void QuestHudObject::HideLabel() {
    if (m_flags1ec & 4) {
        if (m_label1e0) {
            m_label1e0->Hide();
        }
        m_flags1ec &= ~4u;
    }
}

void QuestHudObject::Hide() {
    HideLabel();
    StopEffect();
}

void QuestHudObject::vf09(float elapsed) {
    if (!m_owner1f0 || m_owner1f0->GetKind() == 2) {
        return;
    }
    if (m_owner1f0->TestFlags(0x10000000) && m_owner1f0->TestFlags(0x20000000) &&
        m_owner1f0->GetState() != 1) {
        if (g_1415681c0) {
            if (QuestHudPlayer* player = g_1415681c0->GetLocalPlayer()) {
                int state = player->GetState();
                if (state == 11 || state == 12) {
                    Hide();
                    return;
                }
            }
        }
        const char* label = "";
        float radius = 2.25f;
        float height = 0.0f;
        switch (m_unk1e8) {
        case 0:
            height = 0.1f;
            label = "BHD_ACT_00_001";
            break;
        case 1:
            height = 2.0f;
            label = "BHD_ACT_00_000";
            break;
        case 3:
            height = 2.0f;
            label = "BHD_ACT_00_002";
            radius = 6.0f;
            break;
        }
        UpdateMarker(radius, label, Eva::EmVector(0.0f, height, 0.0f, 1.0f));
        Menu::OggyBase::vf09(elapsed);
        return;
    }
    Hide();
}

void QuestHudObject::UpdateMarker(float radius, const char* label, Eva::EmVector offset) {
    QuestHudBattle* battle = g_1415681c0;
    void* text = g_1415681b8->m_text900;
    unsigned int index = battle->m_local7c.GetIndex();
    if (index >= 14) {
        return;
    }
    QuestHudPlayer* player = battle->m_players3a58[static_cast<int>(index)];
    if (!player || !m_owner1f0) {
        return;
    }
    Eva::EmVector delta = player->GetPosition() - *m_owner1f0->GetPosition();
    float dist_sq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (m_owner1f0->GetKind() == 3 &&
        player->GetPosition().y - m_owner1f0->GetPosition()->y > 2.0f) {
        offset.y += 2.0f;
    }
    if (m_owner1f0->TestFlags(0x40000000)) {
        if (!(m_flags1ec & 2)) {
            QuestHudVfxParam param;
            float height = 0.1f;
            if (m_unk1e8 == 1) {
                height = 2.0f;
            }
            if (m_owner1f0) {
                param.m_pos = Eva::EmVector(m_owner1f0->GetPosition()->x,
                                            m_owner1f0->GetPosition()->y + height,
                                            m_owner1f0->GetPosition()->z, 1.0f);
            }
            param.m_id = 0x1ae;
            param.m_owner = m_vfx1f8;
            g_141568368->Play(&param, 0, -1, 0, -1, -1);
            m_flags1ec |= 2;
        }
    } else {
        StopEffect();
    }
    if (m_owner1f0->GetKind() != 3 || sub_140818520(player->m_unk44)) {
        if (!m_owner1f0->TestFlags(0x80000000)) {
            return;
        }
        if (dist_sq < radius * radius) {
            const char* str;
            void* table;
            if (text && (table = sub_140800870(text, 0x12)) != nullptr) {
                str = Common::Message::MsgData::ResolveTextA(static_cast<const Common::Message::MsgData*>(table), label, 0);
            } else {
                str = "";
            }
            Eva::EmVector position;
            // Retail reads the by-value offset unaligned (movups) and folds the
            // owner position into addps.
            position.v = _mm_add_ps(_mm_loadu_ps(&offset.x), m_owner1f0->GetPosition()->v);
            if (!(m_flags1ec & 4)) {
                if (m_label1e0) {
                    m_label1e0->SetText(str);
                    m_label1e0->SetPosition(&position);
                }
                m_flags1ec |= 4;
            }
            return;
        }
    }
    HideLabel();
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
