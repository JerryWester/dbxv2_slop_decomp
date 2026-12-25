#include "Game/Quest/QuestUtil.h"

#include <stdlib.h>

#include "Game/Common/CharaNames.h"

namespace XG {
namespace Game {
namespace Quest {

// The names of the quest types in the game's data.
extern const char* g_1414c1ed0[19];
extern const char* g_1414c1f70[19];

int WrapSeed(int seed, int count) {
    int value = abs(seed);
    if (value == count) {
        value = 0;
    }
    if (value != 0 && value > count) {
        value %= count;
    }
    return value;
}

int GetAreaPick(int pick, int area) {
    if (pick == 17 || pick == 45) {
        if (area == 1) {
            pick = 17;
        }
        if (area == 2) {
            pick = 45;
        }
    }
    return pick;
}

int GetCharaEffectKind(int chara) {
    if (CharCodeToId("CL4") == chara ||
        CharCodeToId("BUS") == chara ||
        CharCodeToId("BRL") == chara) {
        return 2;
    }
    if (CharCodeToId("FR5") == chara) {
        return 3;
    }
    if (CharCodeToId("GFR") == chara ||
        CharCodeToId("SD1") == chara ||
        CharCodeToId("MIR") == chara) {
        return 1;
    }
    if (CharCodeToId("COL") == chara) {
        return 2;
    }
    if (CharCodeToId("JNG") == chara) {
        return 0;
    }
    if (CharCodeToId("YMC") == chara) {
        return 2;
    }
    if (CharCodeToId("GHL") == chara) {
        return 4;
    }
    if (CharCodeToId("VGT") == chara) {
        return 13;
    }
    if (CharCodeToId("TRX") == chara) {
        return 8;
    }
    if (CharCodeToId("GTX") == chara) {
        return 1;
    }
    return -1;
}

const char* GetTypeFilePath(int type) {
    if (static_cast<unsigned int>(type) >= 19) {
        return nullptr;
    }
    return g_1414c1f70[type];
}

const char* GetTypeFolder(int type) {
    if (type >= 0 && static_cast<unsigned int>(type) < 19) {
        return g_1414c1ed0[type];
    }
    return "";
}

int FormToFace(int form) {
    switch (form) {
    case 0:
        return 100;
    case 1:
        return 101;
    case 2:
        return 102;
    case 4:
        return 200;
    case 7:
        return 300;
    case 8:
        return 301;
    case 9:
        return 302;
    case 15:
        return 400;
    case 16:
        return 401;
    case 17:
        return 402;
    case 18:
        return 403;
    case 19:
        return 400;
    case 20:
        return 500;
    case 21:
        return 501;
    case 22:
        return 600;
    case 23:
        return 601;
    case 27:
        return 700;
    case 29:
        return 800;
    case 32:
        return 900;
    case 33:
        return 901;
    case 34:
        return 902;
    case 31:
        return 1000;
    case 36:
        return 1100;
    default:
        return form;
    }
}

int FaceToTalkFace(int face) {
    switch (face) {
    case 3:
        return 4;
    case 100:
        return 1;
    case 101:
        return 2;
    case 102:
        return 3;
    case 200:
        return 5;
    case 500:
        return 6;
    case 501:
        return 7;
    case 600:
        return 8;
    case 601:
        return 9;
    case 700:
        return 10;
    case 800:
        return 11;
    case 1000:
        return 12;
    case 1100:
        return 13;
    default:
        return 0;
    }
}

int GetRemarkLine(int situation) {
    switch (situation) {
    case -1:
        return -1;
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 4:
        return 3;
    case 6:
        return 4;
    case 7:
        return 5;
    case 8:
        return 6;
    case 9:
        return 7;
    case 10:
        return 8;
    case 11:
        return 9;
    case 12:
        return 10;
    case 13:
        return 11;
    case 14:
        return 12;
    case 15:
        return 13;
    case 16:
        return 14;
    case 18:
        return 15;
    case 19:
        return 16;
    case 20:
        return 18;
    case 21:
        return 17;
    default:
        return -1;
    }
}

int FaceToForm(int face) {
    switch (face) {
    case 100:
        return 0;
    case 101:
        return 1;
    case 102:
        return 2;
    case 200:
        return 4;
    case 301:
        return 8;
    case 302:
        return 9;
    case 300:
    case 530:
        return 7;
    case 400:
        return 15;
    case 401:
        return 16;
    case 402:
        return 17;
    case 403:
        return 18;
    case 500:
        return 20;
    case 501:
        return 21;
    case 600:
        return 22;
    case 601:
        return 23;
    case 700:
        return 27;
    case 800:
        return 29;
    case 900:
        return 32;
    case 901:
        return 33;
    case 902:
        return 34;
    case 1000:
        return 31;
    case 1100:
        return 36;
    default:
        return face;
    }
}

int TalkFaceToFace(int talkFace) {
    switch (talkFace) {
    case 0:
        return -1;
    case 1:
        return 100;
    case 2:
        return 101;
    case 3:
        return 102;
    case 4:
        return 3;
    case 5:
        return 200;
    case 6:
        return 500;
    case 7:
        return 501;
    case 8:
        return 600;
    case 9:
        return 601;
    case 10:
        return 700;
    case 11:
        return 800;
    case 12:
        return 1000;
    case 13:
        return 1100;
    default:
        return -1;
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
