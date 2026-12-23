#pragma once
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

#include "XG/Singleton.h"

namespace XG {
namespace GE {
class Texture2D;
}
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Movie {

struct MovieInfo;

// How the picture is put on the screen. GUESS: the names of the bits.
struct DrawFlags {
    unsigned int alpha : 1;             // blends with the alpha texture even if the film has none
    unsigned int keepAlphaTexture : 1;  // the caller has set texture 3
    unsigned int keepAlphaSampler : 1;  // the caller has set sampler 3
};

// Plays the movie files. RTTI name, instance at 0x1415681c8. It is a layer
// above the movie library (CRI Mana), which is only declared here: two players
// share two sets of textures, so one film can be prepared while the other runs.
// GUESS: all names except the class. The player -1 is the current one, for
// sub_1403001a0 it is all of them.
class MainSystem : public Singleton<MainSystem> {
public:
    MainSystem();
    virtual ~MainSystem();

    void sub_1402ff680();                              // lets the library run in the next Update
    void Finalize();                                   // 0x1402ff6a0, waits until all have stopped
    double GetFrameSeconds() const;                    // 0x1402ff800, how long the last frame is shown
    unsigned int GetFrameNumber() const;               // 0x1402ff830
    unsigned int GetFrameNumberInFile() const;         // 0x1402ff860
    double GetFrameRate() const;                       // 0x1402ff890
    unsigned int GetFrameCount() const;                // 0x1402ff8c0
    int IsAtEnd() const;                               // 0x1402ff8f0
    int sub_1402ff920();                               // sets the library up; 0 ready for a file, -3 not yet
    int IsPaused(int player);                          // 0x1402ffb10
    int sub_1402ffb50(int player);                     // whether the file is loaded
    int HasError(int player);                          // 0x1402ffba0
    int sub_1402ffc10(int player);                     // whether the movie is over
    void Update();                                     // 0x1402ffc50
    void sub_1402ffe40(int pause, int player);
    void sub_1402ffe80(int player);                    // starts it
    void Play(const char* path);                       // 0x1402ffec0, stops all, loads and starts
    void sub_1402fffa0(const char* path, int player);  // loads a file, sub_1402ffe80 starts it
    void Draw(Eva::EmDrawContext* context);            // 0x140300020, the whole screen
    // 0x140300060 and 0x140300100: a rectangle, arguments of RenderPass::DrawRectangleBase
    void Draw(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width, float height, float x,
              float y);
    void Draw(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width, float height, float x,
              float y, const DrawFlags& flags);
    void sub_140300140();                              // closes the library in the next Updates
    void SetLoop(int loop, int player);                // 0x140300160
    void sub_1403001a0(int player);                    // stops it
    void sub_140300250();                              // lets the next Update take a frame

private:
    enum { PLAYER_NUM = 2, BUFFER_NUM = 2 };

    enum State {
        STATE_IDLE = 0,
        STATE_REQUESTED = 1,
        STATE_HEADER = 2,
        STATE_PLAYING = 3,
        STATE_STOPPING = 4
    };

    struct Player {
        Player();
        void Reset();

        int m_index;                       // +0x00
        void* m_handle;                    // +0x08, player of the library
        int m_status;                      // +0x10, status of the library
        int m_state;                       // +0x14, State
        std::string m_path;                // +0x18
        int m_isHeld;                      // +0x38, loaded but not to be started yet
        int m_isFirstFrame;                // +0x3c
        int m_isActive;                    // +0x40
        int m_hasError;                    // +0x44
        unsigned int m_frameNumber;        // +0x48
        unsigned int m_frameNumberInFile;  // +0x4c
        unsigned int m_frameCount;         // +0x50
        unsigned long long m_time;         // +0x58
        double m_frameSeconds;             // +0x60
        double m_frameRate;                // +0x68
    };

    // The planes of one picture.
    struct Buffer {
        GE::Texture2D* alpha;  // +0x00, only if the film has one
        GE::Texture2D* y;      // +0x08
        GE::Texture2D* u;      // +0x10, u and v together with m_isInterleaved
        GE::Texture2D* v;      // +0x18
    };

    static void* Allocate(void* context, unsigned int size);                 // 0x140300430
    static void Free(void* context, void* memory);                           // 0x140300470
    static void SetupSubScene(Eva::EmDrawContext* context);                  // 0x140300cc0

    Player* GetPlayer(int player);
    const Player* GetPlayer(int player) const;
    void StopPlayer(int player);
    int AreAllStopped() const;
    int CreateBuffer(Buffer* buffer, const MovieInfo& info);

    void ClearBuffer(Buffer* buffer);                                        // 0x140300270, black
    void ReleaseBuffer(Buffer* buffer);                                      // 0x1403004a0
    void DrawFullScreen(Eva::EmDrawContext* context);                        // 0x140300550
    void DrawRectangle(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width, float height,
                       float x, float y, const DrawFlags& flags);            // 0x1403007f0
    void UpdatePlayers();                                                    // 0x140300f30
    void TakeFrame(int decode);                                              // 0x1403013f0

    int m_isInitialized;            // +0x08
    Player m_players[PLAYER_NUM];   // +0x10
    int m_current;                  // +0xf0
    Buffer m_buffers[BUFFER_NUM];   // +0xf8
    int m_bufferIndex;              // +0x138, the one shown
    unsigned int m_sampler;         // +0x13c
    int m_hasAlpha;                 // +0x140
    int m_isInterleaved;            // +0x144, never set in this class
    int m_hasTextures;              // +0x148
    unsigned int m_clearColor;      // +0x14c, alpha in the upper byte; never set in this class
    int m_isUpdateWanted;           // +0x150
    int m_isFrameWanted;            // +0x154
    int m_closing;                  // +0x158, -1 not closing, 0 requested, 2 waits for the players
};

static_assert(sizeof(MainSystem) == 0x160, "allocated by its creator");

}  // namespace Movie
}  // namespace Game
}  // namespace XG
