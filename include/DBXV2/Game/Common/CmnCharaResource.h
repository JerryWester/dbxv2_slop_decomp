#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// The menu lists built from the four chara_custom files. GUESS: name. Only
// its calls from CmnCharaResource are known; the size is not.
class CharaCustomMenuList {
public:
    CharaCustomMenuList();   // 0x14085f390
    ~CharaCustomMenuList();  // 0x14085f650

    void Release();          // 0x140861a30
    void SetFiles(const void* skills, const void* talismans, const void* occ_skills,
                  const void* occ_talismans);  // 0x140861a70

private:
    void* m_unk00;
};

// Loads the tables every character needs: model specs, skills, combination
// skills, throw branches, transformations and the custom lists of the menus.
class CmnCharaResource : public Singleton<CmnCharaResource> {
public:
    CmnCharaResource();                            // 0x14029a840
    virtual ~CmnCharaResource() {                  // deleting: 0x14029a940
        Battle::ReleaseCharacterFiles(&m_files);
        m_custom_lists.Release();
    }

    void Setup();                                  // 0x14029a9e0
    int IsLoaded();                                // 0x14029ab30
    void Load();                                   // 0x14029ab40
    void Release();                                // 0x14029ab50

private:
    Battle::CharacterFileTable m_files;            // +0x08
    CharaCustomMenuList m_custom_lists;            // +0x28
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
