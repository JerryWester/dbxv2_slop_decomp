#pragma once
#include <string>

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyNpcOwnedBase {
public:
    virtual ~ILobbyNpcOwnedBase();
};

// GUESS: object returned by ILobbyChara::GetData(); only the name string is known.
struct ILobbyCharaData {
    unsigned char m_pad00[0xb0];
    std::string m_name;  // +0xb0
};

class ILobbyChara {
public:
    ILobbyChara();
    virtual ~ILobbyChara();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual int vf08();  // slot 8 (+0x40), polled by ILobbyCharaManager::RemoveFinished

    void vf19();
    // Out-of-line getters; their retail bodies are ICF-folded with other classes'
    // identical one-instruction accessors.
    int GetState() const;               // +0x14 (folded into 0x1400431e0)
    int GetUnk18() const;               // +0x18 (folded into 0x14017aae0)
    int* GetUnk1c();                    // &+0x1c (0x1404aaa60)
    ILobbyCharaData* GetData() const;   // +0x510 (0x140488010)

protected:
    unsigned char m_chara_pad[0xbd8];  // 0x008..0xbdff (total base size 0xbe0)
};

class ILobbyNpc : public ILobbyChara {
public:
    ILobbyNpc();
    virtual ~ILobbyNpc();
    virtual void vf02() override;

private:
    int m_unkbe0;                       // 0xbe0
    int m_unkbe4;                       // 0xbe4
    ILobbyNpcOwnedBase* m_unkbe8;       // 0xbe8
    ILobbyNpcOwnedBase* m_unkbf0;       // 0xbf0
    int m_unkbf8;                       // 0xbf8
    std::string m_unkc00;               // 0xc00
    std::string m_unkc20;               // 0xc20
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
