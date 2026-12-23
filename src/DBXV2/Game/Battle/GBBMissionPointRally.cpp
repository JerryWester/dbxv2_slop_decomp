#include "Game/Battle/GBBMissionPointRally.h"
#include <unordered_set>
#include "Game/Battle/NeGbbMsCommonCommand.h"
#include "Game/Battle/NeGbbBattleStats.h"

// Address-named external caller declarations only. No provider implementation,
// original nominal argument types or guessed VfxOwner ownership is asserted.
void* sub_14019e910(void* table, unsigned int kind);
XG::Game::Battle::PointRallyData* sub_140196320(void* table, unsigned int id);
void sub_1401a3de0(XG::Game::Battle::GBBMissionCommon* self, int arg1, int arg2,
                  unsigned char arg3, unsigned char arg4, unsigned char id,
                  int value, void* context);
void sub_1401ab480(XG::Game::Battle::GBBMissionPointRally* self);
void sub_1401ab700(XG::Game::Battle::GBBMissionPointRally* self);
void sub_1401ac280(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401ac4a0(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_140963930(void* manager, XG::Game::Vfx::IVfxOwner* owner, int arg1, int arg2);
void sub_1401aae00(XG::Game::Battle::GBBMissionPointRally** context);
XG::Game::Battle::GBBMsPointRallyObject* sub_1401abd80(
    XG::Game::Battle::GBBMissionPointRally* self, int arg1, unsigned short arg2);
void sub_1401ac520(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401ac670(XG::Game::Battle::GBBMsPointRallyObject* resource, int session);
int sub_1401ac500(XG::Game::Battle::GBBMsPointRallyObject* resource, int arg1, unsigned short arg2);
void sub_1401ac760(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401ac7c0(XG::Game::Battle::GBBMsPointRallyObject* resource, int arg1, int arg2);
void sub_1401ac860(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401ac960(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401ac9e0(XG::Game::Battle::GBBMsPointRallyObject* resource, int arg1, int arg2);
int sub_1401a3b80(XG::Game::Battle::GBBMissionCommon* self, int arg);
void sub_1401aca60(XG::Game::Battle::GBBMsPointRallyObject* resource);
void sub_1401a0a80(void* context, int key, int value, int arg3, int arg4,
                  signed char arg5, signed char arg6);
void sub_1401ac3c0(XG::Game::Battle::GBBMsPointRallyObject* resource, int mode,
                   const void* data, unsigned int id, float value, int enabled);
extern float g_141488de0;
extern float g_141488de4;
extern void* g_141568368;

namespace XG { namespace Game { namespace Battle {
// Native callback RTTI: GBBMsVfxOwner -> IVfxOwner -> IEmVfxOwner, all public +0.
// These uncalled overrides retain the existing caller-ABI signatures only;
// original parameter types, constness and provider semantics are unrecovered.
// Inherited slots12/19..21 retain the existing declarations/default gap.
class GBBMsVfxOwner : public Vfx::IVfxOwner {
public:
    GBBMsVfxOwner() : m_word08(0) {} // inline stores observed within the owned vf18
    int vf00(void* arg) override;
    void GetMatrix(Eva::EmMatrix& out) const override;
    void vf02(void* out, unsigned int node) override;
    void vf03(void* out, unsigned int node) override;
    int vf04() const override;
    ~GBBMsVfxOwner() override; // external ordinary lifetime contract, native body unread
    int vf06(void* arg) override;
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;
    void vf08(void* out, unsigned int node) override;
    void vf09(void* out, unsigned int node) override;
    void vf10(Eva::EmVector& out) override;
    void vf11(Eva::EmVector& out) override;
    Vfx::EffectSfix32 GetMotionStep() override;
    int vf14() override;
    void vf15(Eva::EmVector& out) override;
    void vf16(Eva::EmVector& out, int node) override;
    void* vf17() override;
    int IsVisible() override;
    unsigned __int64 m_word08; // raw zeroed word; original member type/meaning unknown
};
static_assert(sizeof(GBBMsVfxOwner) == 0x10, "observed callback allocation size");

extern GbbMissionBattleSystem* g_1415681c0;

GBBMissionPointRally::GBBMissionPointRally(void* context, const PointRallyConfig* config) {
    vf16();
    if (config != nullptr && config->m_byte0a == 0) {
        void* table = g_1415681c0->m_unknown0000 + 0xe948;
        if (table != nullptr) {
            table = sub_14019e910(table, 0x184);
            if (table != nullptr) m_data260 = sub_140196320(table, config->m_byte0b);
        }
        int value = -1;
        if (m_data260 != nullptr) value = m_data260->m_word00;
        sub_1401a3de0(this, config->m_byte08, config->m_byte0a, config->m_byte09,
                     0, config->m_byte0b, value, context);
        vf18(config);
    }
}

GBBMissionPointRally::GBBMissionPointRally(int arg1, unsigned char arg2,
    unsigned char arg3, unsigned char id, void* context) {
    vf16();
    void* table = g_1415681c0->m_unknown0000 + 0xe948;
    if (table != nullptr) {
        table = sub_14019e910(table, 0x184);
        if (table != nullptr) m_data260 = sub_140196320(table, id);
    }
    int value = -1;
    if (m_data260 != nullptr) value = m_data260->m_word00;
    sub_1401a3de0(this, arg1, 0, arg2, arg3, id, value, context);
    sub_1401ab480(this);
}

inline GBBMissionPointRally::~GBBMissionPointRally() {
    if (m_resource40 != nullptr) delete m_resource40;
    m_resource40 = nullptr;
    m_count48 = 0;
    for (int i = 0; i < 64; ++i) {
        if (m_resources50[i] != nullptr) delete m_resources50[i];
        m_resources50[i] = nullptr;
    }
    sub_1401ab700(this);
}

void GBBMissionPointRally::vf10() {
    if (m_word1c == 0) return;
    sub_1401ac280(m_resource40);
    for (int i = 0; i < m_count48; ++i) {
        if (m_resources50[i] != nullptr) sub_1401ac280(m_resources50[i]);
    }
}

void GBBMissionPointRally::vf11() {
    if (m_word1c == 0) return;
    sub_1401ac4a0(m_resource40);
    for (int i = 0; i < m_count48; ++i) {
        if (m_resources50[i] != nullptr) sub_1401ac4a0(m_resources50[i]);
    }
    if (m_owner268 != nullptr && g_141568368 != nullptr)
        sub_140963930(g_141568368, m_owner268, -1, -1);
}

void GBBMissionPointRally::vf16() {
    m_resource40 = nullptr;
    m_count48 = 0;
    for (int i = 0; i < 64; ++i) m_resources50[i] = nullptr;
    m_resource250 = nullptr;
    m_value258 = 0.0f;
    m_data260 = nullptr;
    m_owner268 = nullptr;
}

void GBBMissionPointRally::vf17() {
    if (m_resource40 != nullptr) delete m_resource40;
    m_resource40 = nullptr;
    m_count48 = 0;
    for (int i = 0; i < 64; ++i) {
        if (m_resources50[i] != nullptr) delete m_resources50[i];
        m_resources50[i] = nullptr;
    }
    sub_1401ab700(this);
}

void GBBMissionPointRally::vf14(int session, unsigned char command, const GbbMsCommandArgs* args) {
    GBBMissionPointRally* context = this;
    switch (command) {
    case 1:
        if (m_word1c == 1) {
            m_word1c = 2;
            sub_1401ac860(m_resource40);
            sub_1401ac9e0(m_resource40, 4, 0);
        }
        break;
    case 2:
        if (m_word1c != 2) break;
        m_word20 = 1;
        m_word1c = 3;
        sub_1401aae00(&context);
        break;
    case 3:
        if (m_word1c != 2) break;
        m_word20 = 2;
        m_word1c = 3;
        sub_1401aae00(&context);
        break;
    case 4:
        m_word20 = 2;
        m_word1c = 3;
        sub_1401aae00(&context);
        break;
    case 5: {
        unsigned short id = static_cast<unsigned short>(args->m_unknown04);
        int key = args->m_unknown02;
        switch (args->m_unknown01) {
        case 0: {
            GBBMsPointRallyObject* resource = sub_1401abd80(this, key, id);
            if (resource != nullptr) sub_1401ac520(resource);
            break;
        }
        case 1: {
            GBBMsPointRallyObject* resource = sub_1401abd80(this, key, id);
            if (resource == nullptr) break;
            if (resource->m_word60 == 0) {
                if (resource->m_word68 == 1) {
                    sub_1401ac960(resource);
                    for (int i = 0; i < 64; ++i)
                        if (m_resources50[i] != nullptr) sub_1401ac860(m_resources50[i]);
                    sub_1401ac9e0(resource, 5, 0);
                    sub_1401ac9e0(resource, 6, 0);
                }
            } else if (resource->m_word60 == 1) {
                sub_1401ac670(resource, session);
                if (m_resource250 != nullptr && sub_1401ac500(m_resource250, key, id))
                    XG::Singleton<NeGbbBattleStats>::GetInstancePtr()->Request(3, session, 0, 0, 0);
            }
            break;
        }
        case 2: {
            GBBMsPointRallyObject* resource = sub_1401abd80(this, key, id);
            if (resource != nullptr) sub_1401ac760(resource);
            break;
        }
        case 3: {
            GBBMsPointRallyObject* resource = sub_1401abd80(this, key, id);
            if (resource != nullptr) sub_1401ac7c0(resource, args->m_unknown08, args->m_unknown03);
            break;
        }
        }
        break;
    }
    }
}

void GBBMissionPointRally::vf01(float value) {
    if (m_word1c != 2) return;
    if (m_resource40 != nullptr) sub_1401aca60(m_resource40);
    for (int i = 0; i < 64; ++i)
        if (m_resources50[i] != nullptr) sub_1401aca60(m_resources50[i]);

    if (m_resource250 == nullptr) {
        GBBMsPointRallyObject* resource = nullptr;
        for (int i = 0; i < 64; ++i) {
            GBBMsPointRallyObject* candidate = m_resources50[i];
            if (candidate != nullptr && candidate->m_word68 != 2) {
                if (resource != nullptr) {
                    resource = nullptr;
                    break;
                }
                resource = candidate;
            }
        }
        m_resource250 = resource;
    }
    if (!g_14157f0b0->IsHost()) return;
    if (m_resource40 != nullptr && m_resource40->m_word68 == 2) {
        m_value258 += value;
        if (m_value258 >= static_cast<float>(m_data260->m_wordac)) {
            XG::Singleton<NeGbbMsCommonCommand>::GetInstancePtr()->Broadcast(this, 3, nullptr);
            sub_1401ac9e0(m_resource40, 7, 0);
            return;
        }
    }
    for (int i = 0; i < 64; ++i)
        if (m_resources50[i] != nullptr && m_resources50[i]->m_word68 != 2) return;

    GbbMissionBattleSystem* system = g_1415681c0;
    if (system != nullptr) {
        std::unordered_set<int> keys;
        for (int i = 0; i < 64; ++i) {
            if (m_resources50[i] != nullptr) {
                signed char key = m_resources50[i]->m_byte6c;
                if (key >= 0) keys.emplace(key);
            }
        }
        if (!keys.empty()) {
            int amount = sub_1401a3b80(this, m_data260->m_wordb2) / static_cast<int>(keys.size());
            if (amount < 10) amount = 10;
            else {
                int remainder = amount % 10;
                if (remainder != 0) {
                    amount -= remainder;
                    if (remainder >= 5) amount += 10;
                }
            }
            for (int key : keys) {
                sub_1401a0a80(system->m_unknown0000 + 0xd5e0, key, amount, 7, 7, -1, -1);
                XG::Singleton<NeGbbBattleStats>::GetInstancePtr()->Request(1, key, 0, 0, 0);
            }
        }
    }
    XG::Singleton<NeGbbMsCommonCommand>::GetInstancePtr()->Broadcast(this, 2, nullptr);
}

bool GBBMissionPointRally::vf18(const void* config) {
    vf17();
    if (m_data260 == nullptr) return false;
    m_resource40 = XG_NEW GBBMsPointRallyObject(this);
    sub_1401ac3c0(m_resource40, 0, m_data260->m_region24, m_data260->m_word44,
                  g_141488de0, m_data260->m_byte02 != 0);
    const unsigned char* bytes = static_cast<const unsigned char*>(config);
    m_count48 = static_cast<signed char>(bytes[0x10]);
    const unsigned short* ids = reinterpret_cast<const unsigned short*>(bytes + 0x14);
    for (int i = 0; i < m_count48; ++i) {
        m_resources50[i] = XG_NEW GBBMsPointRallyObject(this);
        sub_1401ac3c0(m_resources50[i], 1, m_data260->m_region48, ids[i],
                      g_141488de4, m_data260->m_byte02 != 0);
    }
    if (m_owner268 != nullptr && g_141568368 != nullptr)
        sub_140963930(g_141568368, m_owner268, -1, -1);
    if (m_owner268 != nullptr) {
        delete m_owner268;
        m_owner268 = nullptr;
    }
    m_owner268 = XG_NEW GBBMsVfxOwner;
    m_word1c = 1;
    return true;
}

}}}
