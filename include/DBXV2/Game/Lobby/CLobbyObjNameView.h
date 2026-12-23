#pragma once
#include <vector>

#include "Game/Common/Message/TextDraw.h"
#include "Game/Lobby/CSingleton.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteNode;
}

namespace Game {
namespace Lobby {

// The name of an object as ILobbyObject holds it: the text and a sprite. GUESS: names.
struct LobbyNameText {
    Common::Message::TextDraw text;  // +0x00
    Eva::IEmSpriteNode* icon;        // +0x58
};

struct LobbyNameEntry {
    LobbyNameEntry() {}   // 0x1404040b0
    ~LobbyNameEntry() {}  // 0x1404040e0
    int used;             // +0x00
    int id;               // +0x04, in CLobbyObjectManager
    LobbyNameText name;   // +0x08
};
static_assert(sizeof(LobbyNameEntry) == 0x68, "LobbyNameEntry size");

struct LobbyNameUnk28b0 {
    int unk00;
    int unk04;
};

struct LobbyNameViewParam {
    unsigned int text_kind;  // of TextDraw::ConfigureTextSlot
};

// Draws the names of the lobby objects. The class name is from RTTI (vtable
// 0x14108b010); member and method names are guesses.
class CLobbyObjNameView : public CSingleton<CLobbyObjNameView> {
public:
    CLobbyObjNameView();                          // 0x140403b00
    ~CLobbyObjNameView() override { Release(); }  // deleting 0x140404130
    void Release();                               // 0x1404041d0
    void Draw(Eva::EmDrawContext* context);       // 0x1404042d0
    int sub_140404690();                          // 0x140404690
    int sub_1404046a0();                          // 0x1404046a0
    std::vector<int>* sub_1404046b0();            // 0x1404046b0
    void Initialize(const LobbyNameViewParam& param);     // 0x1404046c0
    void sub_1404047c0(Common::Message::TextDraw* text);  // 0x1404047c0, gives a text back
    void ShowNames();                             // 0x140405180

private:
    enum { NAME_MAX = 100, UNK28B0_MAX = 746 };

    unsigned int m_text_kind;             // +0x08
    LobbyNameEntry m_names[NAME_MAX];     // +0x10
    LobbyNameUnk28b0 m_unk28b0[UNK28B0_MAX];  // +0x28b0
    std::vector<LobbyNameEntry*> m_draw_list;  // +0x4000
    Eva::EmTextureContainer* m_textures;  // +0x4018
    std::vector<int> m_unk4020;           // +0x4020
    Monitor m_monitor;                    // +0x4038
    int m_unk4060;                        // +0x4060
    int m_unk4064;                        // +0x4064
};
static_assert(sizeof(CLobbyObjNameView) == 0x4068, "CLobbyObjNameView size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
