#pragma once

namespace XG {
namespace Game {
namespace Lobby {

// Observed seven-slot state interface. Names are inferred from slot positions;
// construction, full layout and the wider character/state API are unreviewed.
class ICharaState {
public:
    virtual ~ICharaState() {}
    virtual void vf01();
    virtual void vf02();
    virtual int vf03(float elapsed) = 0;
    virtual void vf04(float elapsed);
    virtual float vf05();
    virtual float vf06();

protected:
    // The game fallback initializer and shared-state override write this prefix.
    void* m_unknown08;
    unsigned int m_active;     // 0x10, set/cleared by vf01/vf02.
    unsigned int m_unknown14;  // 0x14, cleared by vf01; meaning/type unreviewed.
};

// The game's fallback for an out-of-range state kind. Its initializer is
// observed in the factory; precise field ownership beyond the root prefix is
// unreviewed, so this records the 32-byte object rather than a complete API.
class CharaStateNull : public ICharaState {
public:
    explicit CharaStateNull(void* context);
    int vf03(float elapsed) override;

private:
    unsigned int m_unknown18;  // 0x18, initialized to zero by the fallback factory.
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
