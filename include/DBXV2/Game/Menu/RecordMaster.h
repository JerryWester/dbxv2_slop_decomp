#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/RecordStatsData.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
class TrainingGauge;

// Page of the record screen that lists the masters, twelve at a time. RTTI
// names OggyBaseSe as the only parent. GUESS: method and member names.
class RecordMaster : public OggyBaseSe {
public:
    explicit RecordMaster(const RecordStatsData* data);  // 0x1405bf930, not written
    ~RecordMaster() override;                            // inlined in ??_G 0x1405bfbf0
    void vf09(float elapsed) override;                   // 0x1405bfe10
    void vf11(Eva::EmDrawContext* context) override;     // 0x1405bfd10
    void vf13(const OggyEventPrefix*) override { SetMenuFlagMask(1, 1); }
    void vf17(const OggyEventPrefix* event) override;    // 0x1405bfcd0

    void sub_1405bfd40();  // closes it
    void sub_1405bfd70();  // opens it
    int IsInputEnabled() const { return m_input_enabled7a8; }

private:
    enum { kRowCount = 12, kQuestCount = 4 };

    void SendTexts();                                        // 0x1405c01c0
    const wchar_t* GetMasterName(int index);                 // 0x1405c0a10
    int GetMasterChara(int index);
    void GetQuests(std::vector<int>& quests, int master);    // 0x1405c0ae0
    int GetClearedPercent();                                 // 0x1405c0be0
    void ClearTexts();                                       // 0x1405c0d10
    int sub_1405c0f60(int index);                            // whether the master can be shown, not written
    void SendEmptyRow(int row);

    TrainingGauge* m_gauge1f0;
    FesReceptionState m_images1f8;
    int m_first298;                        // first visible master
    RecordStatsData m_data29c;
    int m_is_own7a4;
    int m_input_enabled7a8;                // the opening animation ended
    std::wstring m_names7b0[kRowCount];
    std::wstring m_image_names930[kRowCount];
    std::wstring m_textab0;
};
static_assert(sizeof(RecordMaster) == 0xad0, "page allocation of RecordMain");
}}}  // namespace XG::Game::Menu
