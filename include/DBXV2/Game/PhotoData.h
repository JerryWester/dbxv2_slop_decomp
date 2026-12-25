#pragma once
#include <map>
#include <vector>

#include "XG/Singleton.h"

namespace XG {
namespace Eva {
class EmTextureContainer;
}

namespace Game {
namespace Battle {
class CharacterFileHandle;
}

// Opaque elements of the three lists at the start of PhotoData; only the sizes are known.
struct PhotoOpaque16 {
    int unknown[4];
};
struct PhotoOpaque8 {
    int unknown[2];
};

// The files and textures of the photo mode: stamps, frames and filter presets.
// RTTI: XG::Game::PhotoData, vtable 0x141109030. GUESS: the names of all methods and members.
// The functions for the three lists at the start are not reviewed.
class PhotoData : public Singleton<PhotoData> {
public:
    // The files in the order of the path table.
    enum FileKind {
        kStampList,
        kFrameList,
        kFilterPresetList,
        kStampTextures,
        kSmallStampTextures,
        kStampSprites,
        kFrameTextures,
        kFrameSprites,
        kStreetNameParam,
        kFileCount
    };

    PhotoData();                          // 0x1407b1e60
    ~PhotoData() override { Release(); }  // deleting 0x1407b1fa0

    const void* GetFileData(int kind);            // 0x1407b2060 null: not there
    const void* GetFrames();                      // 0x1407b20b0
    const void* GetFilterPresets();               // 0x1407b2100
    const void* GetStamps();                      // 0x1407b2150
    const void* GetStreetNames();                 // 0x1407b21a0
    Eva::EmTextureContainer* GetFrameTextures();  // 0x1407b21f0 of the frame that was asked for last
    Eva::EmTextureContainer* GetUnk90();          // 0x1407b2250
    Eva::EmTextureContainer* GetUnk98();          // 0x1407b2260
    int AreFilesLoaded();                         // 0x1407b2760
    void RequestFiles();                          // 0x1407b27f0
    int RequestFrame(int frame);                  // 0x1407b2970 0: nothing to do
    void UpdateFrames();                          // 0x1407b2d80 makes the textures of the frames whose files are there
    void Release();                               // 0x1407b3050

private:
    typedef std::map<int, Battle::CharacterFileHandle*> FileMap;
    typedef std::map<int, Eva::EmTextureContainer*> TextureMap;

    // The content of a file that is used as a table.
    const void* GetTable(unsigned int kind);

    std::vector<PhotoOpaque16> m_unk08;                 // +0x08
    std::vector<PhotoOpaque16> m_unk20;                 // +0x20
    std::vector<PhotoOpaque8> m_unk38;                  // +0x38
    std::vector<Battle::CharacterFileHandle*> m_files;  // +0x50
    FileMap m_frame_files;                              // +0x68
    TextureMap m_frame_textures;                        // +0x78
    Eva::EmTextureContainer* m_unk88;                   // +0x88
    Eva::EmTextureContainer* m_unk90;                   // +0x90
    Eva::EmTextureContainer* m_unk98;                   // +0x98
    int m_frame_count;                                  // +0xa0
    int m_frame;                                        // +0xa4 the frame that is shown, -1: none
    int m_frame_range;                                  // +0xa8 frames kept on each side of it, -1: all
    int m_is_frame_loaded;                              // +0xac
    int m_are_frames_loaded;                            // +0xb0 also the ones on both sides
};
static_assert(sizeof(PhotoData) == 0xb8, "allocation size in PhotoArtEvent");

}  // namespace Game
}  // namespace XG
