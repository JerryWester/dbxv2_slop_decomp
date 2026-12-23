#pragma once
#include <array>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Job/Helper.h"
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Menu {
// The files of the digital art book: its ten tables and three message files.
// RTTI names Singleton<DArtBookResource> and Job::Helper as the parents.
// GUESS: method and member names.
class DArtBookResource : public Singleton<DArtBookResource>, public Job::Helper {
public:
    // In the order of the paths in the .cpp.
    enum DataFile {
        kSortChara, kSortGroup, kIllustDefine, kIllustGroup, kIllustSetting,
        kMovieDefine, kMovieGroup, kMovieSetting, kBgm, kBgmRandom, kDataFileCount
    };
    enum MessageFile { kMessageArtBook, kMessageOption, kMessageQuestReception, kMessageFileCount };

    DArtBookResource();             // 0x1404c1980
    virtual ~DArtBookResource();    // ??_G 0x1404c1ae0

    const void* GetData(unsigned int file) const;  // 0x1404c1b70
    // Null until the messages are set up.
    const Common::Message::File* GetMessage(unsigned int file) const;  // 0x1404c1b90
    int IsReady() const;            // 0x1404c1bd0
    void Load();                    // 0x1404c1c10
    // Hands the loaded message files to the message objects.
    void SetupMessages();           // 0x1404c1dc0

private:
    void Release();                 // 0x1404c1e70

    Battle::CharacterFileTable* m_data_files20;
    std::array<int, kDataFileCount> m_data_indices28;
    Battle::CharacterFileTable* m_message_files50;
    std::array<int, kMessageFileCount> m_message_indices58;
    std::array<Common::Message::File*, kMessageFileCount> m_messages68;
};
static_assert(sizeof(DArtBookResource) == 0x80, "end of the messages");

} } }
