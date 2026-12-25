#include "XG/Heap.h"
#include "Game/Menu/TtlMenuQuestBattleUI.h"
#include "Game/Common/StringUtil.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Menu/FesReceptionState.h"
#include "XG/OggyDataValues.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
int sub_1401db030(const FesReceptionState* state);  // whether the pictures are loaded

// Indices into g_ttl_menu_quest_battle_ui_methods, as far as this file uses them.
enum TtlMenuQuestBattleMethod {
    kMethodBuild,
    kMethodListIsEnded = 5,
    kMethodListSetScroll,
    kMethodListSetNumber,
    kMethodListSetCount,
    kMethodListSetState,
    kMethodListSetNew,
    kMethodListSetContent,
    kMethodDetailIsStarted = 13,
    kMethodDetailEnd,
    kMethodDetailIsEnded,
    kMethodDetailIn,
    kMethodDetailIsInEnded = 18,
    kMethodDetailSetSpin = 22,
    kMethodDetailSetCom1_Base = 25,
    kMethodDetailSetCom1_Common,
    kMethodDetailSetCom1_Reward,
    kMethodDetailSetCom1_EnemyImage,
    kMethodDetailSetCom1_EnemyName,
    kMethodDetailSetCom1_FigureIconLevel = 31,
    kMethodDetailSetStory1_PageNumber = 33,
    kMethodDetailSetStory1_Base,
    kMethodDetailSetStory1_Common,
    kMethodDetailSetStory1_Reward,
    kMethodDetailSetStory1_EnemyImage,
    kMethodDetailSetStory1_EnemyName,
    kMethodDetailSetStory1_FigureIconLevel = 40,
    kMethodDetailSetStory1_Outline = 42,
    kMethodDetailSetStory2_DispEnemy,
    kMethodDetailSetStory2_PageNumber,
    kMethodDetailSetStory2_EnemyImage,
    kMethodDetailSetStory2_EnemyName,
    kMethodDetailSetStory2_FigureIconLevel = 48,
};

enum {
    kFigureCount = 5,   // figures of one enemy
    kTextureKind = 15,  // see FesReceptionState
};

// dat_1414c4270: the names of the 50 movie methods.
extern const char* g_ttl_menu_quest_battle_ui_methods[];

TtlMenuQuestBattleUI::TtlMenuQuestBattleUI() : OggyBaseSe(2, 10), m_textures(nullptr) {
    OggyBase::vf03();
    m_loading = 0;
    std::memset(m_methods, 0, sizeof(m_methods));
    m_textures = XG_NEW FesReceptionState();
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void TtlMenuQuestBattleUI::UnloadImpl() {
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline TtlMenuQuestBattleUI::~TtlMenuQuestBattleUI() {
    UnloadImpl();
    if (m_textures != nullptr) {
        delete m_textures;
        m_textures = nullptr;
    }
    OggyBase::vf04();
}

int TtlMenuQuestBattleUI::IsLoaded() {
    if (m_loading && vf07() && (m_textures == nullptr || sub_1401db030(m_textures))) {
        return 1;
    }
    return 0;
}

void TtlMenuQuestBattleUI::Build(long long value) {
    Create();
    CallNumber(kMethodBuild, value);
}

void TtlMenuQuestBattleUI::CallNumberText(int method, long long number, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetInt64(0, number);
        arguments.SetWideString(1, text);
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::Create() {
    ReleaseUiMovie();
    std::memset(m_methods, 0, sizeof(m_methods));
    vf08(0, -1, kTextureKind);
    m_textures->Register(kTextureKind, nullptr);
    const char* const* name = g_ttl_menu_quest_battle_ui_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

inline void TtlMenuQuestBattleUI::Invoke(int method) {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, 0, nullptr);
    }
}

void TtlMenuQuestBattleUI::DetailEnd() {
    Invoke(kMethodDetailEnd);
}

void TtlMenuQuestBattleUI::DetailIn() {
    Invoke(kMethodDetailIn);
}

int TtlMenuQuestBattleUI::DetailIsEnded() {
    return Query(kMethodDetailIsEnded);
}

int TtlMenuQuestBattleUI::DetailIsInEnded() {
    return Query(kMethodDetailIsInEnded);
}

int TtlMenuQuestBattleUI::DetailIsStarted() {
    return Query(kMethodDetailIsStarted);
}

void TtlMenuQuestBattleUI::DetailSetCom1_Base(const wchar_t* first, const wchar_t* second,
                                              const wchar_t* third, const wchar_t* fourth) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(4);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        arguments.SetWideString(2, third);
        arguments.SetWideString(3, fourth);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetCom1_Base], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetCom1_Common(const wchar_t* first, const wchar_t* second,
                                                int number) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(3);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        arguments.SetInt64(2, number);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetCom1_Common], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetCom1_EnemyImage(const wchar_t* name) {
    CallText(kMethodDetailSetCom1_EnemyImage, name);
}

void TtlMenuQuestBattleUI::DetailSetCom1_EnemyName(const wchar_t* name) {
    CallText(kMethodDetailSetCom1_EnemyName, name);
}

void TtlMenuQuestBattleUI::DetailSetCom1_FigureIconLevel(
    const std::vector<TtlMenuQuestBattleFigure>& figures, const wchar_t* text) {
    if (figures.size() == kFigureCount) {
        OggyDataValues arguments(kFigureCount + 1);
        for (int i = 0; i < kFigureCount; ++i) {
            arguments.SetInt64(i, figures[i].m_level22);
        }
        arguments.SetWideString(kFigureCount, text);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetCom1_FigureIconLevel], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetCom1_Reward(unsigned int number, const wchar_t* first,
                                                const wchar_t* second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(3);
        arguments.SetInt64(0, number);
        arguments.SetWideString(1, first);
        arguments.SetWideString(2, second);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetCom1_Reward], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetSpin(int page, int count, int number) {
    wchar_t text[32];
    Common::FormatString(text, 32, L"%d/%d", page, count);
    DetailSetSpin(text, number);
}

void TtlMenuQuestBattleUI::DetailSetSpin(const wchar_t* text, int number) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetWideString(0, text);
        arguments.SetInt64(1, number);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetSpin], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetSpin() {
    DetailSetSpin(L"", 0);
}

void TtlMenuQuestBattleUI::DetailSetStory1_Base(const wchar_t* first, const wchar_t* second,
                                                const wchar_t* third) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(3);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        arguments.SetWideString(2, third);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory1_Base], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetStory1_Common(const wchar_t* first, const wchar_t* second,
                                                  unsigned int number) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(3);
        arguments.SetWideString(0, first);
        arguments.SetWideString(1, second);
        arguments.SetInt64(2, number);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory1_Common], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetStory1_EnemyImage(const wchar_t* name) {
    CallText(kMethodDetailSetStory1_EnemyImage, name);
}

void TtlMenuQuestBattleUI::DetailSetStory1_EnemyName(const wchar_t* name) {
    CallText(kMethodDetailSetStory1_EnemyName, name);
}

void TtlMenuQuestBattleUI::DetailSetStory1_FigureIconLevel(
    const std::vector<TtlMenuQuestBattleFigure>& figures, const wchar_t* text) {
    if (figures.size() == kFigureCount) {
        OggyDataValues arguments(kFigureCount + 1);
        for (int i = 0; i < kFigureCount; ++i) {
            arguments.SetInt64(i, figures[i].m_level22);
        }
        arguments.SetWideString(kFigureCount, text);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory1_FigureIconLevel], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetStory1_Outline(const wchar_t* text) {
    CallText(kMethodDetailSetStory1_Outline, text);
}

void TtlMenuQuestBattleUI::DetailSetStory1_PageNumber(const wchar_t* text, unsigned int page,
                                                      unsigned int count) {
    OggyDataValues arguments(3);
    arguments.SetWideString(0, text);
    arguments.SetInt64(1, page);
    arguments.SetInt64(2, count);
    m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory1_PageNumber], nullptr,
                                  arguments.GetCount(), arguments.GetData());
}

void TtlMenuQuestBattleUI::DetailSetStory1_Reward(unsigned int number, const wchar_t* first,
                                                  const wchar_t* second) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(3);
        arguments.SetInt64(0, number);
        arguments.SetWideString(1, first);
        arguments.SetWideString(2, second);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory1_Reward], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetStory2_DispEnemy(unsigned int count) {
    CallNumber(kMethodDetailSetStory2_DispEnemy, count);
}

void TtlMenuQuestBattleUI::DetailSetStory2_EnemyImage(unsigned int enemy, const wchar_t* name) {
    CallNumberText(kMethodDetailSetStory2_EnemyImage, enemy, name);
}

void TtlMenuQuestBattleUI::DetailSetStory2_EnemyName(unsigned int enemy, const wchar_t* name) {
    CallNumberText(kMethodDetailSetStory2_EnemyName, enemy, name);
}

void TtlMenuQuestBattleUI::DetailSetStory2_FigureIconLevel(
    unsigned int enemy, const std::vector<TtlMenuQuestBattleFigure>& figures, const wchar_t* text) {
    if (figures.size() == kFigureCount) {
        OggyDataValues arguments(kFigureCount + 2);
        arguments.SetInt64(0, enemy);
        for (int i = 0; i < kFigureCount; ++i) {
            arguments.SetInt64(i + 1, figures[i].m_level22);
        }
        arguments.SetWideString(kFigureCount + 1, text);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory2_FigureIconLevel], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::DetailSetStory2_PageNumber(unsigned int enemy, const wchar_t* text,
                                                      unsigned int page, unsigned int count) {
    OggyDataValues arguments(4);
    arguments.SetInt64(0, enemy);
    arguments.SetWideString(1, text);
    arguments.SetInt64(2, page);
    arguments.SetInt64(3, count);
    m_ui40->interface->set_member(m_ui40, m_methods[kMethodDetailSetStory2_PageNumber], nullptr,
                                  arguments.GetCount(), arguments.GetData());
}

void TtlMenuQuestBattleUI::Load() {
    UnloadImpl();
    SetSourceCharacterFile(0, "data/ui/iggy/ttl/STORYSELE.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/ttl/STORYSELE.iggytex", 1, 1);
    SetFileIndices(0, 1);
    vf05();
    m_textures->RequestTextures(kTextureKind, 0, 0);
    m_loading = 1;
}

void TtlMenuQuestBattleUI::Unload() {
    UnloadImpl();
}

int TtlMenuQuestBattleUI::ListIsEnded() {
    return Query(kMethodListIsEnded);
}

void TtlMenuQuestBattleUI::ListSetContent(unsigned int index, const wchar_t* text, int first,
                                          int second, int flag) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(5);
        arguments.SetInt64(0, index);
        arguments.SetWideString(1, text);
        arguments.SetInt64(2, first);
        arguments.SetInt64(3, second);
        arguments.SetInt(4, flag);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodListSetContent], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::ListSetCount(unsigned int count) {
    CallNumber(kMethodListSetCount, count);
}

void TtlMenuQuestBattleUI::ListSetNew(unsigned int index, int is_new) {
    if (m_ui40 != nullptr) {
        OggyDataValues arguments(2);
        arguments.SetInt64(0, index);
        arguments.SetInt(1, is_new);
        m_ui40->interface->set_member(m_ui40, m_methods[kMethodListSetNew], nullptr,
                                      arguments.GetCount(), arguments.GetData());
    }
}

void TtlMenuQuestBattleUI::ListSetNumber(int flag) {
    CallFlag(kMethodListSetNumber, flag);
}

void TtlMenuQuestBattleUI::ListSetScroll(unsigned int first, unsigned int second) {
    CallNumbers(kMethodListSetScroll, first, second);
}

void TtlMenuQuestBattleUI::ListSetState(unsigned int index, int state) {
    CallNumbers(kMethodListSetState, index, state);
}

void TtlMenuQuestBattleUI::PlaySound3() {
    sub_1408a4a70(3);
}

void TtlMenuQuestBattleUI::PlaySound1() {
    sub_1408a4a70(1);
}

void TtlMenuQuestBattleUI::PlaySound2() {
    sub_1408a4a70(2);
}
}}}  // namespace XG::Game::Menu
