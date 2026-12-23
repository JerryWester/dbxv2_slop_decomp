#include "XG/Heap.h"

#include <string.h>

#include <sstream>
#include <string>

#include "Game/Quest/QuestFiles.h"
#include "Game/Quest/QxdProc.h"

namespace std {
extern template void basic_string<char>::reserve(size_t);  // 0x1402aec60
extern template string operator+(string&&, char);          // 0x1407fc7d0
}  // namespace std

namespace XG {
namespace Game {

namespace Common {
void CopyString(char* destination, unsigned int size, const char* source);
}  // namespace Common

namespace Battle {
// GUESS: the state of a requested file, as GetQuestFile asks for it.
class CharacterFileHandle {
public:
    virtual int IsLoading() = 0;
    virtual void vf01() = 0;
    virtual int IsFailed() = 0;
};
}  // namespace Battle

namespace Quest {

void sub_140032a20(char* output, const char* format, ...);  // a sprintf
const char* sub_1402b9940();                                // language suffix
const char* sub_140814970(int type);                        // folder of a quest type
int sub_140819690();

// Further requests of the same table. Their bodies are not written here.
void sub_1407fe750(Battle::CharacterFileTable* files);
void sub_1407fff30(Battle::CharacterFileTable* files, int type, int id);
void sub_1407fda50(Battle::CharacterFileTable* files);
void sub_1407ff660(Battle::CharacterFileTable* files);
void sub_1407ff110(Battle::CharacterFileTable* files);
void sub_1407fd9e0(Battle::CharacterFileTable* files);  // RequestCharacterFiles

namespace {

struct QuestScriptName {
    char m_name[0x20];
};

// GUESS: names. The quest system (dat_1415681b8) as the requests see it.
struct QuestFileSystem {
    QxdFile* GetQxdFile(int type);  // sub_14080e340

    QxdQuest* GetQuest(int type, int index) {
        if (type >= 0 && index >= 0) {
            if (static_cast<unsigned int>(type) >= 0x13) {
                return nullptr;
            }
            QxdFile* file = GetQxdFile(type);
            if (file != nullptr && file->m_count08 > 0 && index < file->m_count08) {
                return reinterpret_cast<QxdQuest*>(reinterpret_cast<char*>(file) +
                                                   file->m_offset0c) + index;
            }
        }
        return nullptr;
    }
    int GetType() const {
        int type = m_typea0;
        if (type >= 0x13) {
            type = 0x12;
        }
        return type;
    }

    unsigned char m_unknown000[0xa0];
    int m_typea0;
    int m_ida4;
    unsigned char m_unknown0a8[0x900 - 0xa8];
    Battle::CharacterFileTable* m_files900;
};

}  // namespace

extern QuestFileSystem* g_1415681b8;

void RequestDemoMovieList(Battle::CharacterFileTable* files) {
    char path[0x40];
    sub_140032a20(path, "data/system/demo_movie_list.dml");
    Battle::SetCharacterFile(files, kQuestFileDemoList, path, 1, 0x80);
}

void RequestQuestScript(Battle::CharacterFileTable* files, const char* folder, const char* name,
                        int type, int id, int slot) {
    std::string typeFolder(sub_140814970(type));
    typeFolder += "/";
    std::string path("data/quest/");
    path += typeFolder + folder + '/' + name + ".qed";
    Battle::SetCharacterFile(files, slot, path.c_str(), 1, 0x80);
}

void RequestQuestCast(Battle::CharacterFileTable* files, const char* folder, int type) {
    std::ostringstream path;
    std::string typeFolder(sub_140814970(type));
    path << "data/quest/" << typeFolder << '/' << folder << '/' << folder << ".qml";
    Battle::SetCharacterFile(files, kQuestFileCast, path.str().c_str(), 1, 0x80);
}

void RequestQuestTalk(Battle::CharacterFileTable* files, const char* folder, int type) {
    std::string typeFolder(sub_140814970(type));
    typeFolder += "/";
    std::string path("data/quest/");
    path += typeFolder + folder + '/' + folder + ".qbt";
    Battle::SetCharacterFile(files, kQuestFileTalk, path.c_str(), 1, 0x80);
}

void RequestQuestHudMessage(Battle::CharacterFileTable* files) {
    char path[0x40];
    sub_140032a20(path, "data/msg/quest_btlhud_%s.msg", sub_1402b9940());
    Battle::SetCharacterFile(files, kQuestFileHudMessage, path, 1, 0x80);
}

void RequestCutsceneMessage(Battle::CharacterFileTable* files, const char* name) {
    const char* language = sub_1402b9940();
    char path[0x100] = "data/msg/cp_";
    strcat(path, name);
    strcat(path, "_");
    strcat(path, language);
    strcat(path, ".msg");
    Battle::SetCharacterFile(files, kQuestFileCutsceneMessage, path, 0, 0x80);
}

void RequestQuestMessage(Battle::CharacterFileTable* files, const char* name) {
    const char* language = sub_1402b9940();
    {
        char path[0x100] = "data/msg/";
        strcat(path, name);
        strcat(path, "_");
        strcat(path, language);
        strcat(path, ".msg");
        Battle::SetCharacterFile(files, kQuestFileMessage, path, 0, 0x80);
    }
    if (!sub_140819690()) {
        char path[0x100] = "data/msg/";
        strcat(path, name);
        strcat(path, "_voice");
        strcat(path, ".msg");
        Battle::SetCharacterFile(files, kQuestFileMessageVoice, path, 0, 0x80);
    }
}

void RequestQuestTitles(Battle::CharacterFileTable* files, int type) {
    std::string name;
    switch (type) {
        case 0:
            name = "qs_title";
            break;
        case 2:
            name = "qb_title";
            break;
        case 3:
            name = "qt_title";
            break;
        case 4:
            name = "qh_title";
            break;
        case 5:
            name = "qr_title";
            break;
        case 0xe:
            name = "qrd_title";
            break;
        case 6:
            name = "qch_title";
            break;
        case 7:
            name = "ql_title";
            break;
        case 8:
            name = "ttq_title";
            break;
        case 9:
            name = "tfb_title";
            break;
        case 0xa:
            name = "tnb_title";
            break;
        case 0xb:
            name = "qo_title";
            break;
        case 0xc:
            name = "prb_title";
            break;
        case 0xd:
            name = "prd_title";
            break;
        case 0xf:
            name = "qrs_title";
            break;
        case 0x10:
            name = "gbb_title";
            break;
        case 0x11:
            name = "qet_title";
            break;
        case 0x12:
            name = "qf_title";
            break;
        case 0x13:
            name = "qe_title";
            break;
        case 1:
        default:
            name = "qe_title";
            break;
    }
    const char* language = sub_1402b9940();
    char path[0x40];
    sub_140032a20(path, "data/msg/%s_%s.msg", name.c_str(), language);
    Battle::SetCharacterFile(files, kQuestFileTitles, path, 1, 0x80);
}

const void* GetQuestFile(Battle::CharacterFileTable* files, int slot) {
    Battle::CharacterFileHandle* handle = Battle::GetCharacterFileHandle(files, slot);
    if (handle != nullptr && !handle->IsLoading() && !handle->IsFailed()) {
        return Battle::GetLoadedCharacterFile(files, slot);
    }
    return nullptr;
}

int QxdProc::RequestQuestFiles(int type, int index) {
    QuestFileSystem* system = g_1415681b8;
    Battle::CharacterFileTable* files = system->m_files900;
    QxdQuest* quest = system->GetQuest(type, index);
    if (quest == nullptr) {
        return 0;
    }
    int slot = 0;
    if (files != nullptr && quest->m_scriptCount78 > 0) {
        for (int i = 0; i < quest->m_scriptCount78; ++i) {
            int id = system->m_ida4;
            int questType = system->GetType();
            RequestQuestScript(files, static_cast<const char*>(quest->GetData7c()),
                               static_cast<QuestScriptName*>(quest->GetData7c())[i].m_name,
                               questType, id, slot);
            ++slot;
        }
        RequestQuestTalk(files, static_cast<const char*>(quest->GetData7c()), system->GetType());
        RequestQuestHudMessage(files);
        sub_1407fe750(files);

        char name[0x40];
        switch (system->GetType()) {
            case 0: {
                unsigned int episode = quest->m_episode14;
                if (episode <= 0xd) {
                    sub_140032a20(name, "qs_ep%02d", episode);
                } else if (episode == 0x29) {
                    sub_140032a20(name, "qs_fep00");
                } else if (episode == 0x2a) {
                    sub_140032a20(name, "qs_cep50");
                } else if (episode - 0x13 <= 0x50) {
                    sub_140032a20(name, "qs_cep%02d", episode == 0x63 ? 0x63 : episode - 0x13);
                }
                RequestCutsceneMessage(files, name);
                RequestQuestMessage(files, name);
                RequestDemoMovieList(files);
                break;
            }
            case 1: {
                unsigned int episode = quest->m_episode14;
                if (episode == 0) {
                    Common::CopyString(name, sizeof(name), "qe_athor");
                } else if (episode <= 0xd) {
                    sub_140032a20(name, "qe_ep%02d", episode);
                } else if (episode - 0x13 <= 0x50) {
                    sub_140032a20(name, "qe_cep%02d", episode == 0x63 ? 0x63 : episode - 0x13);
                }
                RequestQuestMessage(files, name);
                break;
            }
            case 4:
            case 0xc:
            case 0xd:
                Common::CopyString(name, sizeof(name), "qh_battle");
                RequestQuestMessage(files, name);
                break;
            case 2:
                Common::CopyString(name, sizeof(name), "qb_battle");
                RequestQuestMessage(files, name);
                break;
            case 3:
                Common::CopyString(name, sizeof(name), "qt_battle");
                RequestQuestMessage(files, name);
                break;
            case 6:
                Common::CopyString(name, sizeof(name), "qch_battle");
                RequestQuestMessage(files, name);
                break;
            case 5:
                Common::CopyString(name, sizeof(name), "qr_battle");
                RequestQuestMessage(files, name);
                break;
            case 0xe:
                Common::CopyString(name, sizeof(name), "qrd_battle");
                RequestQuestMessage(files, name);
                break;
            case 0xf:
                Common::CopyString(name, sizeof(name), "qrs_battle");
                RequestQuestMessage(files, name);
                break;
            case 7:
                Common::CopyString(name, sizeof(name), "ql_battle");
                RequestQuestMessage(files, name);
                break;
            case 8:
                Common::CopyString(name, sizeof(name), "ttq_battle");
                RequestQuestMessage(files, name);
                break;
            case 9:
                Common::CopyString(name, sizeof(name), "tfb_battle");
                RequestQuestMessage(files, name);
                break;
            case 0xa:
                Common::CopyString(name, sizeof(name), "tnb_battle");
                RequestQuestMessage(files, name);
                break;
            case 0xb: {
                {
                    std::string code("qo_");
                    code += quest->m_name00;
                    Common::CopyString(name, sizeof(name), code.c_str());
                }
                RequestQuestMessage(files, name);
                RequestDemoMovieList(files);
                break;
            }
            case 0x10:
                Common::CopyString(name, sizeof(name), "gbb_battle");
                RequestQuestMessage(files, name);
                break;
            case 0x11:
                Common::CopyString(name, sizeof(name), "qet_battle");
                RequestQuestMessage(files, name);
                break;
            case 0x12: {
                {
                    std::string code("qf_");
                    code += quest->m_name00;
                    Common::CopyString(name, sizeof(name), code.c_str());
                }
                RequestQuestMessage(files, name);
                break;
            }
        }
        RequestQuestTitles(files, system->GetType());
        sub_1407fff30(files, system->GetType(), system->m_ida4);
        sub_1407fda50(files);
        sub_1407ff660(files);
        sub_1407ff110(files);
        sub_1407fd9e0(files);
    }
    return slot;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
