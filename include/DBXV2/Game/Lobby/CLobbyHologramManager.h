#pragma once
#include "Game/Common/Scene.h"
#include "Game/Lobby/CLobbyHologramChara.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/ILobbyCharaManager.h"

namespace XG {
namespace Game {
namespace Battle {
class CharacterFileHandle;
}

namespace Lobby {

// GUESS: name. The file ./data/stage/LBY/LBY.chp.
class LobbyChpFile {
public:
    LobbyChpFile();   // 0x14029f090 (folded)
    ~LobbyChpFile();  // 0x1404a6fd0
    void Load();      // 0x1404a7000

    Battle::CharacterFileHandle* m_file;
};

// GUESS: name. One look of the holograms: the scale and the colours of
// Common::CharaSubBufferDrawParam, without its last two parts.
struct LobbyHologramLook {
    LobbyHologramLook() : m_drawType10(0), m_backType14(0), m_unk30(0.0f, 0.0f, 1.0f) {
        m_unk20.Set(1.0f, 1.0f, 1.0f, 1.0f);
        m_unk40.Set(1.0f, 1.0f, 1.0f, 1.0f);
        m_unk50.Set(1.0f, 0.0f, 0.0f, 1.0f);
    }

    float m_scale00;
    unsigned char m_pad04[0xc];
    unsigned int m_drawType10;
    unsigned int m_backType14;
    Eva::EmColor m_unk20;
    Common::CharaSubBufferDrawParam::Float3 m_unk30;
    Eva::EmColor m_unk40;
    Eva::EmColor m_unk50;
};
static_assert(sizeof(LobbyHologramLook) == 0x60, "LobbyHologramLook size");

// GUESS: name. How the holograms are drawn.
struct LobbyHologramDraw {
    LobbyHologramDraw();                        // 0x1404a8130
    void Apply(const LobbyHologramLook& look);  // 0x1404a85c0

    LobbyHologramLook m_looks00[2];
    Common::CharaSubBufferDrawParam m_paramc0;
};
static_assert(sizeof(LobbyHologramDraw) == 0x150, "LobbyHologramDraw size");

// XG::Game::Lobby::CLobbyHologramManager, vtables 0x1410a0ea0 and 0x1410a0f38.
// Method names are GUESSES.
class CLobbyHologramManager : public ILobbyCharaManager, public CSingleton<CLobbyHologramManager> {
public:
    CLobbyHologramManager();                             // 0x1404a80c0
    virtual ~CLobbyHologramManager() { CLobbyHologramManager::vf03(); }  // deleting 0x1404a8350
    virtual void Initialize(unsigned int capacity) override;  // 0x1404a86c0
    virtual void vf03() override {                       // 0x1404a8640
        if (m_file558 != nullptr) {
            delete m_file558;
            m_file558 = nullptr;
        }
        Clear();
        ILobbyCharaManager::vf03();
    }
    virtual void Remove(unsigned int id) override;       // 0x1404a8730
    virtual void Clear() override;                       // slot 14, not reviewed
    virtual void RemoveFinished() override;              // 0x1404a87a0

    const char* GetNameId(int index);  // 0x1404a86a0 the text with the name of a hologram, null from 8 on
    void ResetLooks();                 // 0x1404a88d0
    void ShowEffect(int show);         // 0x1404a8b20 the effect under the chosen hologram

    static void operator delete(void* p) { XG::HeapFree(p); }

private:
    const LobbyHologramLook& GetLook() const {
        return m_look568 != 1 ? m_draw570.m_looks00[0] : m_draw570.m_looks00[1];
    }

    LobbyChpFile* m_file558;             // +0x558
    int m_scaleChanged560;               // +0x560 the characters have to take over the scale
    int m_lookChanged564;                // +0x564 the scene has to take over the colours
    int m_look568;                       // +0x568 1: the second look
    unsigned char m_pad56c[0x4];
    LobbyHologramDraw m_draw570;         // +0x570
    CLobbyHologramChara* m_chara6c0;     // +0x6c0 GUESS: the chosen hologram, owner of the effect
    int m_effect6c8;                     // +0x6c8 1: show, 2: shown, 3: remove
    unsigned char m_pad6cc[0x4];
};
static_assert(sizeof(CLobbyHologramManager) == 0x6d0, "CLobbyHologramManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
