#include "XG/Heap.h"
#include "Game/Menu/TtlMenuQuestBattleUI.h"
#include "Game/Common/StringUtil.h"
#include "XG/OggyDataValues.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
int sub_1401db030(const FesReceptionState* state);  // whether the files are ready
void sub_1408a4a70(int value);                      // plays a sound of the menu
extern const char* g_ttl_quest_battle_methods_1414c4270[];

TtlMenuQuestBattleUI::TtlMenuQuestBattleUI() : OggyBaseSe(2, 10), m_textures388(nullptr) {
    Common::OggyBase::vf03();
    m_is_requested1f0 = 0;
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    m_textures388 = new (nullptr, -1, nullptr) FesReceptionState();
}

inline TtlMenuQuestBattleUI::~TtlMenuQuestBattleUI() {
    ReleaseUiMovie();
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    sub_1402c8200();
    m_is_requested1f0 = 0;
    if (m_textures388) {
        delete m_textures388;
        m_textures388 = nullptr;
    }
    Common::OggyBase::vf04();
}

int TtlMenuQuestBattleUI::IsLoaded() {
    if (m_is_requested1f0 && vf07() && (!m_textures388 || sub_1401db030(m_textures388))) return 1;
    return 0;
}

void TtlMenuQuestBattleUI::Create(long long mode) {
    ReleaseUiMovie();
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    vf08(0, -1, 15);
    m_textures388->Register(15, nullptr);
    const char* const* name = g_ttl_quest_battle_methods_1414c4270;
    std::uintptr_t* method = m_methods1f8;
    for (int i = 0; i < kMethodNum; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
    sub_140462610(kMethodBuild, mode);
}

void TtlMenuQuestBattleUI::CallNumberText(int method, long long value, const wchar_t* text) {
    if (!m_ui40) return;
    OggyDataValues values(2);
    values.SetInt64(0, value);
    values.SetWideString(1, text);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[method], nullptr, values.GetCount(), values.GetData());
}

void TtlMenuQuestBattleUI::Create() {
    ReleaseUiMovie();
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    vf08(0, -1, 15);
    m_textures388->Register(15, nullptr);
    const char* const* name = g_ttl_quest_battle_methods_1414c4270;
    std::uintptr_t* method = m_methods1f8;
    for (int i = 0; i < kMethodNum; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void TtlMenuQuestBattleUI::DetailEnd() {
    if (!m_ui40) return;
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailEnd], nullptr, 0, nullptr);
}

void TtlMenuQuestBattleUI::DetailIn() {
    if (!m_ui40) return;
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailIn], nullptr, 0, nullptr);
}

int TtlMenuQuestBattleUI::DetailIsEnded() { return sub_1405a9180(kMethodDetailIsEnded); }

int TtlMenuQuestBattleUI::DetailIsInEnded() { return sub_1405a9180(kMethodDetailIsInEnded); }

int TtlMenuQuestBattleUI::DetailIsStarted() { return sub_1405a9180(kMethodDetailIsStarted); }

void TtlMenuQuestBattleUI::DetailSetCom1Base(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2,
                                             const wchar_t* text3) {
    if (!m_ui40) return;
    OggyDataValues values(4);
    values.SetWideString(0, text0);
    values.SetWideString(1, text1);
    values.SetWideString(2, text2);
    values.SetWideString(3, text3);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetCom1Base], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetCom1Common(const wchar_t* text0, const wchar_t* text1, int value) {
    if (!m_ui40) return;
    OggyDataValues values(3);
    values.SetWideString(0, text0);
    values.SetWideString(1, text1);
    values.SetInt64(2, value);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetCom1Common], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetCom1EnemyImage(const wchar_t* image) {
    sub_1405dd890(kMethodDetailSetCom1EnemyImage, image);
}

void TtlMenuQuestBattleUI::DetailSetCom1EnemyName(const wchar_t* name) {
    sub_1405dd890(kMethodDetailSetCom1EnemyName, name);
}

void TtlMenuQuestBattleUI::DetailSetCom1FigureIconLevel(const std::vector<TtlQuestFigure>& figures,
                                                        const wchar_t* text) {
    if (figures.size() != kFigureNum) return;
    OggyDataValues values(kFigureNum + 1);
    for (int i = 0; i < kFigureNum; ++i) {
        values.SetInt64(i, figures[i].level);
    }
    values.SetWideString(kFigureNum, text);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetCom1FigureIconLevel], nullptr,
                                  values.GetCount(), values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetCom1Reward(unsigned int value, const wchar_t* text0, const wchar_t* text1) {
    if (!m_ui40) return;
    OggyDataValues values(3);
    values.SetInt64(0, value);
    values.SetWideString(1, text0);
    values.SetWideString(2, text1);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetCom1Reward], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetSpin(int value, int count, int is_shown) {
    wchar_t text[32];
    Common::FormatString(text, 32, L"%d/%d", value, count);
    DetailSetSpin(text, is_shown);
}

void TtlMenuQuestBattleUI::DetailSetSpin(const wchar_t* text, int is_shown) {
    if (!m_ui40) return;
    OggyDataValues values(2);
    values.SetWideString(0, text);
    values.SetInt64(1, is_shown);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetSpin], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailClearSpin() { DetailSetSpin(L"", 0); }

void TtlMenuQuestBattleUI::DetailSetStory1Base(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2) {
    if (!m_ui40) return;
    OggyDataValues values(3);
    values.SetWideString(0, text0);
    values.SetWideString(1, text1);
    values.SetWideString(2, text2);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory1Base], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory1Common(const wchar_t* text0, const wchar_t* text1, unsigned int value) {
    if (!m_ui40) return;
    OggyDataValues values(3);
    values.SetWideString(0, text0);
    values.SetWideString(1, text1);
    values.SetInt64(2, value);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory1Common], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory1EnemyImage(const wchar_t* image) {
    sub_1405dd890(kMethodDetailSetStory1EnemyImage, image);
}

void TtlMenuQuestBattleUI::DetailSetStory1EnemyName(const wchar_t* name) {
    sub_1405dd890(kMethodDetailSetStory1EnemyName, name);
}

void TtlMenuQuestBattleUI::DetailSetStory1FigureIconLevel(const std::vector<TtlQuestFigure>& figures,
                                                          const wchar_t* text) {
    if (figures.size() != kFigureNum) return;
    OggyDataValues values(kFigureNum + 1);
    for (int i = 0; i < kFigureNum; ++i) {
        values.SetInt64(i, figures[i].level);
    }
    values.SetWideString(kFigureNum, text);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory1FigureIconLevel], nullptr,
                                  values.GetCount(), values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory1Outline(const wchar_t* text) {
    sub_1405dd890(kMethodDetailSetStory1Outline, text);
}

void TtlMenuQuestBattleUI::DetailSetStory1PageNumber(const wchar_t* text, unsigned int page, unsigned int count) {
    OggyDataValues values(3);
    values.SetWideString(0, text);
    values.SetInt64(1, page);
    values.SetInt64(2, count);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory1PageNumber], nullptr,
                                  values.GetCount(), values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory1Reward(unsigned int value, const wchar_t* text0, const wchar_t* text1) {
    if (!m_ui40) return;
    OggyDataValues values(3);
    values.SetInt64(0, value);
    values.SetWideString(1, text0);
    values.SetWideString(2, text1);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory1Reward], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory2DispEnemy(unsigned int value) {
    sub_140462610(kMethodDetailSetStory2DispEnemy, value);
}

void TtlMenuQuestBattleUI::DetailSetStory2EnemyImage(unsigned int enemy, const wchar_t* image) {
    CallNumberText(kMethodDetailSetStory2EnemyImage, enemy, image);
}

void TtlMenuQuestBattleUI::DetailSetStory2EnemyName(unsigned int enemy, const wchar_t* name) {
    CallNumberText(kMethodDetailSetStory2EnemyName, enemy, name);
}

void TtlMenuQuestBattleUI::DetailSetStory2FigureIconLevel(unsigned int enemy,
                                                          const std::vector<TtlQuestFigure>& figures,
                                                          const wchar_t* text) {
    if (figures.size() != kFigureNum) return;
    OggyDataValues values(kFigureNum + 2);
    values.SetInt64(0, enemy);
    for (int i = 0; i < kFigureNum; ++i) {
        values.SetInt64(i + 1, figures[i].level);
    }
    values.SetWideString(kFigureNum + 1, text);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory2FigureIconLevel], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory2PageNumber(unsigned int enemy, const wchar_t* text, unsigned int page,
                                                     unsigned int count) {
    OggyDataValues values(4);
    values.SetInt64(0, enemy);
    values.SetWideString(1, text);
    values.SetInt64(2, page);
    values.SetInt64(3, count);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodDetailSetStory2PageNumber], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::Load() {
    ReleaseUiMovie();
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    sub_1402c8200();
    m_is_requested1f0 = 0;
    SetSourceCharacterFile(0, "data/ui/iggy/ttl/STORYSELE.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/ttl/STORYSELE.iggytex", 1, 1);
    SetFileIndices(0, 1);
    vf05();
    m_textures388->RequestTextures(15, 0, 0);
    m_is_requested1f0 = 1;
}

void TtlMenuQuestBattleUI::Unload() {
    ReleaseUiMovie();
    std::memset(m_methods1f8, 0, sizeof(m_methods1f8));
    sub_1402c8200();
    m_is_requested1f0 = 0;
}

int TtlMenuQuestBattleUI::ListIsEnded() { return sub_1405a9180(kMethodListIsEnded); }

void TtlMenuQuestBattleUI::ListSetContent(unsigned int row, const wchar_t* text, int value0, int value1, int flag) {
    if (!m_ui40) return;
    OggyDataValues values(5);
    values.SetInt64(0, row);
    values.SetWideString(1, text);
    values.SetInt64(2, value0);
    values.SetInt64(3, value1);
    values.SetInt(4, flag);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodListSetContent], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::ListSetCount(unsigned int count) { sub_140462610(kMethodListSetCount, count); }

void TtlMenuQuestBattleUI::ListSetNew(unsigned int row, int is_new) {
    if (!m_ui40) return;
    OggyDataValues values(2);
    values.SetInt64(0, row);
    values.SetInt(1, is_new);
    m_ui40->interface->set_member(m_ui40, m_methods1f8[kMethodListSetNew], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlMenuQuestBattleUI::ListSetNumber(int is_shown) { sub_1405a9230(kMethodListSetNumber, is_shown); }

void TtlMenuQuestBattleUI::ListSetScroll(unsigned int value0, unsigned int value1) {
    sub_1405a9520(kMethodListSetScroll, value0, value1);
}

void TtlMenuQuestBattleUI::ListSetState(unsigned int row, int state) { sub_1405a9520(kMethodListSetState, row, state); }

void TtlMenuQuestBattleUI::PlaySound3() { sub_1408a4a70(3); }

void TtlMenuQuestBattleUI::PlaySound1() { sub_1408a4a70(1); }

void TtlMenuQuestBattleUI::PlaySound2() { sub_1408a4a70(2); }

}}}  // namespace XG::Game::Menu
