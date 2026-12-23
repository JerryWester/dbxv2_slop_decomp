#pragma once
#include "Eva/EmTextureContainer.h"
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {
namespace Battle {

// The pictures of the figures in a figure battle (vtable 0x14111c998): a small
// and a large one for each figure and one for the first figure of each team.
// GUESS: all names but that of the class.
class TtlBtlHudCharaTexture {
public:
    enum { FIGURE_COUNT = 14, TEAM_COUNT = 2 };

    TtlBtlHudCharaTexture();           // 0x140874190
    virtual ~TtlBtlHudCharaTexture();  // 0x140874260

    Eva::EmTextureContainer* GetTeamTextures(int team);  // 0x1408743b0
    void* GetLargeTexture(int figure);                   // 0x1408743c0
    void* GetSmallTexture(int figure);                   // 0x140874400
    void Load();                                         // 0x140874420
    void Unload();                                       // 0x140874690
    void CreateTextures();                               // 0x1408746a0

private:
    enum { FILE_SMALL = FIGURE_COUNT, FILE_TEAM_0, FILE_TEAM_1, FILE_COUNT };

    void Release();  // 0x1408742e0
    void CreateContainer(Eva::EmTextureContainer*& container, int file);

    CharacterFileTable m_files08;
    Eva::EmTexture* m_small28[FIGURE_COUNT];
    Eva::EmTextureContainer* m_large98[FIGURE_COUNT];
    Eva::EmTextureContainer* m_teams108[TEAM_COUNT];
};
static_assert(sizeof(TtlBtlHudCharaTexture) == 0x118, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
