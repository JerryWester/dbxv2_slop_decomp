#pragma once
#include <string>

#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {

// The window with the pages of a tutorial. The class name is from the RTTI,
// all other names are guesses.
class Tutorial : public OggyBaseSe {
public:
    // One tutorial of the table file (Tutorial.tnn).
    struct Record {
        int m_id;
        int m_unk04;
        int m_page_count;
        unsigned char m_unk0c[0xc];
    };
    static_assert(sizeof(Record) == 0x18, "stride of the search");

    struct Param {
        int m_id;
        int m_is_passive;           // +0x04 GUESS: the button guide gets no update job
        Record* m_records;          // +0x08 null to load the table file
        unsigned int m_count;       // +0x10
        ButtonGuide* m_guide;       // +0x18 null to make an own one
        int m_unk20;
        int m_is_figure_battle;     // +0x24 takes the other table file
        int m_unk28;
    };

    explicit Tutorial(const Param& param);               // 0x140610fa0
    ~Tutorial() override;                                // ??_G 0x1406112e0
    void vf11(Eva::EmDrawContext* ctx) override;         // 0x140611520
    void vf17(const OggyEventPrefix* event) override;    // 0x140611430, not read
    virtual void vf18(float elapsed, int unk1);          // 0x140613e00, not read; as TtlFigureCustomLimitAnim calls it

    static void SetTableFile(Battle::CharacterFileTable* files, unsigned int kind);  // 0x1406115a0

private:
    Record* FindRecord(int id);               // 0x140611560
    int SetPage(int page);                    // 0x140612db0, returns whether there is no such page
    void SelectPicture();                     // 0x140612e20
    const wchar_t* FindLine(const wchar_t* key);  // 0x140613c10
    void UpdateGuide(float elapsed);          // 0x1406141b0

    int m_is_loaded1f0;
    int m_id1f4;
    int m_id1f8;
    int m_page1fc;
    FesReceptionState m_pictures200;
    std::wstring m_names2a0[2];   // the second is the picture
    std::wstring m_texts2e0[13];
    Battle::CharacterFileTable m_files480;
    int m_unk4a0;
    int m_unk4a4;
    int m_has_foreign_guide4a8;
    ButtonGuide* m_guide4b0;
    int m_unk4b8;
    void* m_unk4c0;
    void* m_unk4c8;
    Record* m_records4d0;
    unsigned int m_count4d8;
    std::wstring m_text4e0;
    unsigned int m_table500;
};

// The buttons that a tutorial of the battle training asks for. GUESS: names.
unsigned int GetTutorialGlyph(unsigned int list, unsigned int index);          // 0x1406141d0
const wchar_t* GetTutorialGlyphText(unsigned int list, unsigned int index);    // 0x1406142c0
int FindTutorialGlyphList(int unk00, int unk04);                               // 0x140614350
int IsTutorialGlyphShown(unsigned int list, unsigned int index);               // 0x140614390
}}}  // namespace XG::Game::Menu
