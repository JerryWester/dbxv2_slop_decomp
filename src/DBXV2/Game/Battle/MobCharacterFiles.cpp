#include "Game/Battle/MobCharacterFiles.h"
#include <cstddef>
#include <cstring>
#include <string>
#include "Game/Battle/FpfFile.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {

int sub_1402900c0(int chara);         // whether it is a created character
int sub_140290000(const char* code);  // character code to id
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);
int sub_1402b9970();                  // installed content level
int sub_1402b9ac0();                  // version of the game (GUESS)
int sub_1402dca90(const char* path);  // whether the file exists

namespace Battle {

namespace {

// Start of the settings of a battle, dat_1415681c0 +0x7c (GUESS: names).
struct FilesRule {
    int HasMasterMotions();  // sub_140092800
    int IsMasterMode();      // sub_1400928d0
    int IsLobbyMode();       // sub_1400927e0

    int m_unk00;
    int m_kind04;
};
struct FilesBattle {
    unsigned char m_pad00[0x7c];
    FilesRule m_rule7c;
};
struct FilesCharaRecord {
    int m_chara00;
    char m_code04[4];
};
struct FilesFileSystem {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual int Exists(const char* path, int arg2);  // slot 20 (GUESS: name)
};
// Methods of the resource that Chara.h does not list (GUESS: names).
struct FilesResource {
    void Func2986B0(int chara);   // sub_1402986b0
    void* GetShape();             // sub_1402980f0
    void Func298B20();            // sub_140298b20
    void Func298D30(int index);   // sub_140298d30
    void Func298F90(int index);   // sub_140298f90
    void ReleaseModel();          // sub_140299770
};

extern FilesBattle* g_1415681c0;

}  // namespace

const FilesCharaRecord* sub_1402c5560(const void* table, int chara);
const char* sub_1402c55b0(const void* table, int chara, int kind, char* out);  // path of a file of a character
void sub_140195c70(const void* file);  // makes the offsets of a bac pointers (GUESS)
void sub_140195e20(const void* file);  // bcm
void sub_140196150(const void* file);  // bdm
int sub_140195d10(const void* file);   // 0 when it is no such file
int sub_140195d60(const void* file);

namespace {

inline FilesResource* Resource(Common::CharaResourceBase* resource) {
    return reinterpret_cast<FilesResource*>(resource);
}

}  // namespace

__forceinline void MobCharacterFiles::SetMotion(int index, const char* path) {
    if (path != nullptr && index < kMotions && m_resource00 != nullptr) {
        m_resource00->SetFile(index, path, 0x80);
        m_state28 = 1;
    }
}

__forceinline void MobCharacterFiles::SetFile(int slot, const char* path) {
    SetCharacterFile(&m_table08, slot, path, 1, 0x80);
}

__forceinline void MobCharacterFiles::SetAic(const char* path) {
    SetFile(SLOT_AIC, path);
    RequestCharacterFiles(&m_table08);
    m_state28 = 1;
}

__forceinline void MobCharacterFiles::ReleaseInline() {
    if (m_resource00 != nullptr) {
        m_resource00->Unload();
    }
    ReleaseCharacterFiles(&m_table08);
}

__forceinline const void* MobCharacterFiles::GetInline(int slot) const {
    return GetLoadedCharacterFile(&m_table08, slot);
}

__forceinline void MobCharacterFiles::ResetInline(int slot) {
    ResetCharacterFile(&m_table08, slot);
}

// 0x140113ba0
MobCharacterFiles::MobCharacterFiles(int kind)
    : m_resource00(new (nullptr, -1, nullptr) Common::CharaResourceBase()), m_table08(SLOT_COUNT), m_state28(0), m_owns2c(1), m_monitor30(0) {
    if (m_resource00 != nullptr) {
        m_resource00->m_unkc8 = kind;
    }
}

// 0x140113c50
MobCharacterFiles::~MobCharacterFiles() {
    ReleaseInline();
    if (m_owns2c != 0 && m_resource00 != nullptr) {
        delete m_resource00;
        m_resource00 = nullptr;
    }
}

// 0x140113cc0
void MobCharacterFiles::Update() {
    if (m_resource00 != nullptr) {
        m_resource00->Poll();
    }
    if (m_state28 == 1 && (m_resource00 == nullptr || m_resource00->m_state16c == 0 || m_resource00->m_state16c == 8) &&
        AreCharacterFilesReady(&m_table08) != 0) {
        Prepare();
        m_state28 = 2;
    }
}

// 0x140113d20
void* MobCharacterFiles::GetFile46() {
    return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_FILE_46));
}

// 0x140113d30
void* MobCharacterFiles::GetAic() {
    return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_AIC));
}

// 0x140113d40
void* MobCharacterFiles::GetActions(int index) {
    if (index >= 0 && index < kActionFiles) {
        return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_BAC + index));
    }
    return nullptr;
}

// 0x140113d60
const Eva::EAN_HEADER* MobCharacterFiles::GetFile(int slot) {
    return static_cast<const Eva::EAN_HEADER*>(GetLoadedCharacterFile(&m_table08, slot));
}

// 0x140113d70
void* MobCharacterFiles::GetShape() {
    return Resource(m_resource00)->GetShape();
}

// 0x140113d80
const MobCommandTable* MobCharacterFiles::GetCommands(int index) {
    return static_cast<const MobCommandTable*>(GetLoadedCharacterFile(&m_table08, SLOT_BCM + index));
}

// 0x140113d90
void* MobCharacterFiles::GetHits(int index) {
    if (index >= 0 && index < kHitFiles) {
        return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_BDM + index));
    }
    return nullptr;
}

// 0x140113db0
void* MobCharacterFiles::GetBodyActions() {
    return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_BODY_BAC));
}

// 0x140113df0
void* MobCharacterFiles::GetFile48(int index) {
    return const_cast<void*>(GetLoadedCharacterFile(&m_table08, SLOT_FILE_48 + index));
}

// 0x140113e00
void MobCharacterFiles::Load(const Common::CharaResourceParam* setup, int noTitle) {
    FilesRule* rule = &g_1415681c0->m_rule7c;
    int has = rule->HasMasterMotions();
    int masterMotions = rule->m_kind04 == 1;
    masterMotions |= has;
    int masterMode = rule->IsMasterMode();
    int lobbyMode = rule->IsLobbyMode();
    int title = 0;
    if (noTitle == 0 && setup->m_unk30 != 0) {
        title = 1;
    }
    char path[0x100];
    if (m_resource00 != nullptr) {
        Common::CharaResourceParam param(*setup);
        m_resource00->Setup(&param);
        const void* table = g_mob_files->GetFile(0);
        if (sub_1402c55b0(table, setup->m_chara00, 1, path) != nullptr) {
            SetMotion(5, path);
            SetMotion(0, std::string("data/chara/CMN/CMN.ean").c_str());
        }
        if (sub_1402c55b0(table, setup->m_chara00, 3, path) != nullptr) {
            SetMotion(10, path);
        }
        if (sub_1402c55b0(table, setup->m_chara00, 4, path) != nullptr) {
            SetMotion(11, path);
        }
        SetMotion(9, std::string("data/chara/CMN/CMN.tal.ean").c_str());
        Resource(m_resource00)->Func298D30(-1);
        Resource(m_resource00)->Func298F90(-1);
        Resource(m_resource00)->Func298B20();
        if (masterMotions != 0) {
            Resource(m_resource00)->Func2986B0(setup->m_chara00);
        }
    }
    SetFile(SLOT_BAC, "data/chara/CMN/CMN.bac");
    SetFile(SLOT_BDM, "data/chara/CMN/CMN.bdm");
    SetFile(SLOT_CAMERA, "data/chara/CMN/CMN.cam.ean");
    if (masterMode != 0 || lobbyMode != 0) {
        char motions[0x40] = "data/chara/CM2/CM2.HUM.xvs.ean";
        const void* table = g_mob_files->GetFile(0);
        if (table != nullptr && sub_1402900c0(setup->m_chara00) != 0) {
            std::string code = "";
            if (sub_140290000("SYM") == setup->m_chara00) {
                code = "HUM";
            } else if (sub_140290000("SYF") == setup->m_chara00) {
                code = "HUF";
            } else {
                const FilesCharaRecord* record = sub_1402c5560(table, setup->m_chara00);
                if (record != nullptr) {
                    code = record->m_code04;
                }
            }
            sub_1402ab540(motions, sizeof(motions), "data/chara/CM2/CM2.%s.xvs.ean", code.c_str());
        }
        SetMotion(0x5f, motions);
    }
    if (masterMode != 0 || lobbyMode != 0) {
        char actions[0x40] = "data/chara/CM2/CM2.HUM.bac";
        const void* table = g_mob_files->GetFile(0);
        if (table != nullptr && sub_1402900c0(setup->m_chara00) != 0) {
            std::string code = "";
            if (sub_140290000("SYM") == setup->m_chara00) {
                code = "HUM";
            } else if (sub_140290000("SYF") == setup->m_chara00) {
                code = "HUF";
            } else {
                const FilesCharaRecord* record = sub_1402c5560(table, setup->m_chara00);
                if (record != nullptr) {
                    code = record->m_code04;
                }
            }
            sub_1402ab540(actions, sizeof(actions), "data/chara/CM2/CM2.%s.bac", code.c_str());
        }
        if (reinterpret_cast<FilesFileSystem*>(Common::GetFileSystem())->Exists(actions, 0) != 0) {
            SetFile(SLOT_BODY_BAC, actions);
        }
    }
    const void* table = g_mob_files->GetFile(0);
    const unsigned int kOwnKinds = 1u << 6 | 1u << 7 | 1u << 8 | 1u << 9 | 1u << 12;
    for (unsigned int kind = 0; kind < 13; ++kind) {
        if (((1u << kind) & kOwnKinds) == 0) {
            continue;
        }
        int slot;
        switch (kind) {
        case 6:
            slot = SLOT_CAMERA_OWN;
            break;
        case 7:
            slot = SLOT_BAC + 4;
            break;
        case 8:
            slot = SLOT_BCM;
            break;
        case 9:
            slot = SLOT_FILE_46;
            break;
        case 12:
            slot = SLOT_BDM + 1;
            break;
        default:
            continue;
        }
        if (sub_1402c55b0(table, setup->m_chara00, kind, path) != nullptr) {
            SetFile(slot, path);
        }
    }
    if (masterMotions != 0) {
        SetMotion(2, "data/chara/CMN/MCM.DBA.ean");
        SetMotion(0x15, "data/chara/CMN/MCM.DBA.LHAND.ean");
        SetMotion(0x16, "data/chara/CMN/MCM.DBA.LRHAND.ean");
        SetFile(SLOT_BAC + 3, "data/chara/CMN/CMN_M_QEA.bac");
        SetFile(SLOT_CAMERA_MOTION, "data/chara/CMN/MCM.cam.ean");
        if (title == 0) {
            SetFile(SLOT_BAC + 2, "data/chara/CMN/CMN_M_DBA.bac");
        }
        if (static_cast<unsigned int>(sub_1402b9970()) >= 6) {
            SetMotion(0x29, "data/chara/CMN/MCM.XV1.ean");
        }
        if (static_cast<unsigned int>(sub_1402b9970()) >= 8) {
            SetMotion(0x2a, "data/chara/CMN/MCM.TTL.ean");
        }
        if (static_cast<unsigned int>(sub_1402b9970()) >= 9) {
            SetMotion(0x2b, "data/chara/CMN/MCM.TU6.ean");
        }
        if (sub_1402b9ac0() >= 23) {
            SetMotion(0x5e, "data/chara/CMN/MCM.TU13.5.ean");
        }
        if (sub_1402b9ac0() >= 37) {
            SetMotion(0x60, "data/chara/CMN/MCM.CMN.FULL.ean");
            SetMotion(0x61, "data/chara/CM2/CM2.XAC.frs.ean");
            SetMotion(0x62, "data/chara/CM2/CM2.XAN.frs.ean");
        }
    }
    if (title != 0) {
        if (m_resource00->m_unkc8 == 0 || m_resource00->m_unkc8 == 6) {
            char motions[0x80] = "data/chara/CMN_TTL/CMN.HUM.TTL.ean";
            const void* charas = g_mob_files->GetFile(0);
            if (charas != nullptr && sub_1402900c0(setup->m_chara00) != 0) {
                const FilesCharaRecord* record = sub_1402c5560(charas, setup->m_chara00);
                if (record != nullptr) {
                    sub_1402ab540(motions, sizeof(motions), "data/chara/CMN_TTL/CMN.%s.TTL.ean", record->m_code04);
                }
            }
            SetMotion(0x28, motions);
        } else if (setup->m_chara00 >= 0) {
            const char* code = GetCharacterCode(setup->m_chara00);
            std::string name = "data/chara/";
            name += code;
            name += "/";
            name += code;
            name += "_TTL.aic";
            SetAic(name.c_str());
        }
        SetFile(SLOT_BAC + 2, "data/chara/CMN_TTL/CMN_M_TTL.bac");
        SetFile(SLOT_CAMERA_TITLE, "data/chara/CMN_TTL/CMN.cam_TTL.ean");
        int partner = setup->m_unk34;
        if (partner > -1) {
            std::memset(path, 0, 0x80);
            if (FormatFpfPath(setup->m_chara00, setup->m_costume04, partner, path, 0x80) != nullptr && sub_1402dca90(path) != 0) {
                SetFile(SLOT_FPF, path);
            }
        }
    }
    RequestCharacterFiles(&m_table08);
    m_state28 = 1;
}

// 0x140114a90
void MobCharacterFiles::LoadActions(int index, const char* path) {
    if (path != nullptr && index < kActionFiles) {
        SetFile(SLOT_BAC + index, path);
        RequestCharacterFiles(&m_table08);
        m_state28 = 1;
    }
}

// 0x140114ae0
void MobCharacterFiles::LoadMotion(int index, const char* path) {
    SetMotion(index, path);
}

// 0x140114b20
void MobCharacterFiles::LoadCamera(int slot, const char* path) {
    if (path != nullptr && slot < kCameras) {
        SetFile(slot, path);
        RequestCharacterFiles(&m_table08);
        m_state28 = 1;
    }
}

// 0x140114b70
void MobCharacterFiles::LoadCommands(int index, const char* path) {
    if (path != nullptr && index < kCommandFiles) {
        SetFile(SLOT_BCM + index, path);
        RequestCharacterFiles(&m_table08);
        m_state28 = 1;
    }
}

// 0x140114bc0
void MobCharacterFiles::LoadHits(int index, const char* path) {
    if (path != nullptr && index < kHitFiles) {
        SetFile(SLOT_BDM + index, path);
        RequestCharacterFiles(&m_table08);
        m_state28 = 1;
    }
}

// 0x140114c10
void MobCharacterFiles::LoadFile48(int index, const char* path) {
    if (path != nullptr && index < kFiles48) {
        SetFile(SLOT_FILE_48 + index, path);
        RequestCharacterFiles(&m_table08);
        m_state28 = 1;
    }
}

// 0x140114c60
void MobCharacterFiles::Release() {
    ReleaseInline();
}

// 0x140114c90
void MobCharacterFiles::ResetActions(int index) {
    ResetCharacterFile(&m_table08, SLOT_BAC + index);
}

// 0x140114ca0
void MobCharacterFiles::ResetMotion(int index) {
    if (m_resource00 != nullptr) {
        m_resource00->vf04(index);
    }
}

// 0x140114cb0
void MobCharacterFiles::ResetFile(int slot) {
    ResetCharacterFile(&m_table08, slot);
}

// 0x140114cc0
void MobCharacterFiles::ResetCommands(int index) {
    ResetCharacterFile(&m_table08, SLOT_BCM + index);
}

// 0x140114cd0
void MobCharacterFiles::ResetFile48(int index) {
    ResetCharacterFile(&m_table08, SLOT_FILE_48 + index);
}

// 0x140114ce0
void MobCharacterFiles::ReleaseModel() {
    if (m_resource00 != nullptr) {
        Resource(m_resource00)->ReleaseModel();
    }
}

// 0x140114cf0
void MobCharacterFiles::Prepare() {
    XG::MonitorLock lock(m_monitor30);
    for (int i = 0; i < kActionFiles; ++i) {
        const void* file = GetInline(SLOT_BAC + i);
        if (file != nullptr) {
            sub_140195c70(file);
        }
    }
    for (int i = 0; i < kCommandFiles; ++i) {
        const void* file = GetInline(SLOT_BCM + i);
        if (file != nullptr) {
            sub_140195e20(file);
        }
    }
    for (int i = 0; i < kFiles48; ++i) {
        const void* file = GetInline(SLOT_FILE_48 + i);
        if (file != nullptr && sub_140195d60(file) == 0) {
            ResetInline(SLOT_FILE_48 + i);
        }
    }
    for (int i = 0; i < kHitFiles; ++i) {
        const void* file = GetInline(SLOT_BDM + i);
        if (file != nullptr) {
            sub_140196150(file);
        }
    }
    const void* file = GetInline(SLOT_FILE_46);
    if (file != nullptr && sub_140195d10(file) == 0) {
        ResetInline(SLOT_FILE_46);
    }
    void* fpf = const_cast<void*>(GetInline(SLOT_FPF));
    if (fpf != nullptr) {
        NormalizeFpfMagic(static_cast<FpfHeader*>(fpf), GetLoadedCharacterFileSize(&m_table08, SLOT_FPF));
    }
    file = GetInline(SLOT_BODY_BAC);
    if (file != nullptr) {
        sub_140195c70(file);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
