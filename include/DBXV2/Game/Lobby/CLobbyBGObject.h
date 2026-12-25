#pragma once
#include <string>
#include "Game/Lobby/ILobbyObject.h"
#include "Game/Sound/Handle.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Job/Helper.h"

namespace XG {
namespace Game {
namespace Lobby {

class CLobbyBGObject;

// The effect owner of a background object.
// RTTI: XG::Game::Lobby::BgObjVfxOwner, vtable 0x14109cfa8.
class BgObjVfxOwner : public Vfx::IVfxOwner {
public:
    explicit BgObjVfxOwner(CLobbyBGObject* object) : m_object(object) {}
    ~BgObjVfxOwner() override {}               // deleting 0x140483970
    int vf04() const override;                 // 0x14024b8d0 (shared body)
    void vf10(Eva::EmVector& out) override;    // 0x140485640
    void vf11(Eva::EmVector& out) override;    // 0x14011e090 (shared body)
    Vfx::EffectSfix32 GetMotionStep() override;  // 0x14019c990 (shared body)
    int vf14() override;                       // 0x140485660
    int IsVisible() override;                  // 0x140485680

private:
    CLobbyBGObject* m_object;  // +0x08
};

static_assert(sizeof(BgObjVfxOwner) == 0x10, "BgObjVfxOwner size");

// GUESS: name and meaning; four floats that are not aligned, (0, 0, 0, 1) at the start.
struct LobbyFloat4 {
    float x, y, z, w;
};

// GUESS: name. What a background object is made from.
struct LobbyBGObjectParam {
    int m_id;  // +0x00
};

// An object in the background of the lobby map with a sound and an effect; it is shown only on the map it belongs to.
// RTTI: XG::Game::Lobby::CLobbyBGObject, vtable 0x14109d060. Method and member names are GUESSES.
class CLobbyBGObject : public ILobbyObject, public Job::Helper {
public:
    CLobbyBGObject();                          // 0x140483870
    ~CLobbyBGObject() override { Release(); }  // deleting 0x1404839c0
    int vf01() override;                       // 0x14001f590 (folded, 0)
    void Release() override;                   // 0x140483a30
    void Update() override;                    // 0x140484280
    void vf05() override;                      // 0x140483ec0
    void SetMuted(int muted) override;         // 0x140483f10
    void vf10() override;                      // 0x1404843d0
    int IsLoaded() override;                   // 0x140483ea0

    int PlayVfx(int id, const Eva::EmVector& position, int unused);  // 0x140483b10 GUESS: type of the last one
    BgObjVfxOwner* GetVfxOwner();              // 0x140483c80
    void Start(const LobbyBGObjectParam* param, const std::string& name);  // 0x140483c90
    int IsVisible();                           // 0x140483da0
    int IsName(const std::string& name);       // 0x140483e40
    void StopSound();                          // 0x140483ed0
    void Show();                               // 0x140483f00
    void SetName(const std::string& name);     // 0x140483f60
    void SetUnk3a0(const LobbyFloat4& value);  // 0x140483f90
    void SetUnk3b0(void* value);               // 0x140483fa0
    void SetVfx(int id, void* arg);            // 0x140483fb0
    void Hide();                               // 0x140483fc0

private:
    void UpdateJob(Job::HandlePrefix* job);    // 0x1404842a0, section 7
    void sub_140484030();                      // 0x140484030
    void sub_140484a80();                      // 0x140484a80
    void StopVfx();                            // only inline

    std::string m_name;            // +0x378
    unsigned char m_pad398[0x8];
    LobbyFloat4 m_unk3a0;          // +0x3a0
    void* m_unk3b0;                // +0x3b0
    int m_visible;                 // +0x3b8
    void* m_unk3c0;                // +0x3c0
    int m_vfx;                     // +0x3c8, the effect, -1: none
    void* m_unk3d0;                // +0x3d0
    BgObjVfxOwner* m_vfx_owner;    // +0x3d8
    int m_unk3e0;                  // +0x3e0, not 0: not visible
    Sound::Handle* m_sound;        // +0x3e8
    int m_muted;                   // +0x3f0
};

static_assert(sizeof(CLobbyBGObject) == 0x400, "CLobbyBGObject size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
