#pragma once

#include "Game/Quest/EventRuntimeData.h"

namespace XG {
namespace Game {
namespace Quest {

// An argument of a condition or an action. The number m_param of the command
// is the offset from the start of the .qed file to the first of them; they
// follow each other, four bytes each.
union QuestArg {
    int i;
    float f;
};

inline const QuestArg* GetArgs(const QuestScript* script, const EventContext* context) {
    return reinterpret_cast<const QuestArg*>(reinterpret_cast<const char*>(script->m_file10) + context->m_param);
}

// The conditions of a quest script. The names are not in the game: they say
// what the code does; GUESS marks where that is not certain.
//
// "cast" is a character of the quest. Where a cast is an argument it is the
// index of its record in the quest's .qml file. "life" is in percent of the
// maximum where nothing else is said. `below` 0 asks for "at least", any
// other value for "at most".
enum QuestCondition {
    kCondNever = 0,
    kCondAlways1 = 1,          // no arguments; 29, 31 and 39 are the same
    kCondStageOut = 2,         // (stage or -1 for all): every opponent there is out
    kCondCastArrived = 3,      // (cast, spawned): the cast is ready; with spawned 1 also bit 7 of its flags
    kCondEventTime = 4,        // (float frames): time since the condition was first asked; one clock per event
    kCondDemoReady = 5,        // no arguments: a cutscene is loaded. Tells the gates to wait ten frames
    kCondDemoFinished = 6,     // no arguments
    kCondFade = 7,             // (in): the screen has finished to fade out (0) or in (1)
    kCondBattleTime = 8,       // (below, float seconds): the clock of the battle
    kCondCastLife = 9,         // (below, cast, float percent)
    kCondHelper10 = 10,        // helper 0x1407f4af0 (not read): a cast and its numbers in the statistics; 13 is the same
    kCondCastOnStage = 11,     // (cast, 0 for the own one; stage; 1 also waits for the end of a demo): it has arrived
    kCondChance = 12,          // (percent): drawn once when the script is loaded
    kCondHelper13 = 13,
    kCondEnemiesOut = 14,      // (count): at least so many casts of side 2 are out
    kCondOtherEventRan = 15,   // no arguments: see EventTable::IsOtherEventRun
    kCondOwnLife = 16,         // (below, float percent): the cast of the player
    kCondTeamLife = 17,        // (below, team, float percent): 1 leaving casts, 2 side 1, 3 side 2; else all
    kCondCastDefeats = 18,     // (cast, count): GUESS, the first number of the statistics of the player
    kCondDialogClosed = 19,    // no arguments: the dialog that an action opened is closed; players may move again
    kCondFlag = 20,            // (flag 0-63, on): one of the flags of the quest
    kCondLocalRaceSex = 21,    // (race, 6 any; sex, 2 any): the local player. GUESS
    kCondOnlineCount = 22,     // (below, count): 0x140805db0 of the flow. GUESS: players in the room
    kCondStageCount = 23,      // (stage, side or 0, count): exactly so many casts are on the stage and not out
    kCondCastSkillRunning = 24,  // (cast, type 0-3 and index; type 4 is a transformation)
    kCondCastSkillUsed = 25,   // (cast, type, index): GUESS, then forgets it
    kCondCastUseSkill = 26,    // (cast, type, index): makes the cast use the skill and waits for the end. GUESS
    kCondTalkFinished = 27,    // (conversation): a conversation is over
    kCondHelper28 = 28,        // helper 0x1407f5340
    kCondAlways29 = 29,
    kCondPlayerTargets = 30,   // (cast): a player character is aiming at the cast. GUESS
    kCondAlways31 = 31,
    kCondCastPresent = 32,     // (cast): not out
    kCondCastDown = 33,        // (cast): knocked out
    kCondNoticeClosed = 34,    // no arguments: waits for the battle and hides the message of an action. GUESS
    kCondCastTargetsPlayer = 35,  // (cast): the target of the cast leaves with it. GUESS
    kCondResultCount = 36,     // (type, id, count): an entry in one of two lists of the results; -1, -1 counts all
    kCondCastHasBall = 37,     // (cast): one of the seven dragon balls is with the team of the cast
    kCondObjectCount = 38,     // (count): at least so many objects (quest system +0x918)
    kCondAlways39 = 39,
    kCondFilesReady = 40,      // no arguments: the characters of the battle are loaded
    kCondTalkChoice = 41,      // (conversation): the choice of a conversation was made
    kCondTimer = 42,           // (three numbers for 0x14080eec0)
    kCondNearNpc = 43,         // (id for 0x140813f80): only for the leader. GUESS
    // 44 and 45 are left out: save data
    kCondDemoFrame = 46,       // (frame): the cutscene has reached this frame
    kCondBallHolder = 47,      // (side): a player holds a dragon ball: 0 anyone, 1 or 2 same side, 3 other side
    kCondTimeLeft = 48,        // (below, float seconds): the time that is left in the battle
    kCondCastRevived = 49,     // (cast): it is in state 7; holds also when there is no such cast
    kCondHelper50 = 50,        // helper 0x1407f5090. GUESS: a cast is on the screen
    kCondHud34Done = 51,       // no arguments: the display HudSub_34 has ended
    kCondBattlePhase = 52,     // (number of 0x140181ba0)
    kCondPlayerInput = 53,     // (three numbers for 0x140101360, one for 0x14007d6e0)
    kCondHudResult = 54,       // (number of 0x1401b50d0): the answer of the display, taken once
    kCondCastStatus = 55,      // helper 0x1407f4c50: one of many questions about a cast
    kCondVoiceFinished = 56,   // (line): a stock line of a character is over
    kCondCastDamage = 57,      // (cast, points): lost life, by the life of the giant or erosion where there is one
    kCondFlag23Clear = 58,     // no arguments: bit 23 of the flags of the quest is clear
    kCondPartner = 59,         // (character): the partner of the player is this one
    kCondOwnKind = 60,         // (0 own, 1 not own character, else both; race, 6 any; sex, 2 any)
    // 61 is left out: save data
    kCondCastKind = 62,        // (cast; the three of 60)
    kCondGbbValue = 63,        // (item, not 0; below; float number): battles with crystals only
    kCondCastBit1 = 64,        // (cast, on): bit 1 of its flags is on (1) or off (0)
    kCondListEntry = 65,       // (0-2; list; number): GUESS
    kCondSideState = 66,       // (0 asks for 1, else 0): GUESS
    kCondShenronPhase = 67,    // (phase): StyleShenronBattle +0x10
    kCondErodeState = 68,      // (below, state): only in battle style 6
    kCondAsyncDone = 69,       // no arguments: a request of an action was answered, taken once
    kCondShenronStep = 70,     // (step): StyleShenronBattle +0x14
    kCondBattleValue24 = 71,   // (number): state of the battle +0x24
    kCondHelper72 = 72,        // helper 0x1407f4770. GUESS: numbers of the statistics of several casts
    kCondValue = 73,           // (value 0-127, number): one of the numbers of the quest is this
};

// The actions of a quest script. GUESS marks names and arguments that are not
// certain. "stage" is the number of a stage of the game; -1 is any stage where
// that is said.
enum QuestAction {
    kActSetB0 = 1,          // no arguments: sets a number of the quest (+0xb0) to 1. GUESS: the mission has started
    kActHelper2 = 2,        // function 0x1407f1f30 with 1, 3 the same with 0
    kActHelper3 = 3,
    kActPlayBgm = 4,        // (0 music of the quest, 1 bank 2; cue; int milliseconds to fade in); waits for the fade.
                            // Nothing when the player has chosen own music, the same for 5
    kActStopBgm = 5,        // (0 music, 1 cue 0x19a; not used; int milliseconds to fade out)
    kActLoadDemo = 6,       // function 0x1407f1250: loads a cutscene, with the actors of 7
    kActAddDemoActor = 7,   // (cast): the next actor of the cutscene, up to seven
    kActStartDemo = 8,      // function 0x1407f1590: starts the cutscene that 6 has loaded
    kActEndDemo = 9,        // (not used; hidden; short show, short value): ends the cutscene and puts the battle
                            // back. hidden: goes to vf29 of all casts of the players; show 1: the HUD again.
                            // The last number goes to the setup of the stage
    kActResetCast = 10,     // (cast, not used): back to state 1 and to standing. GUESS
    kActSetFace = 11,       // (cast, face)
    kActHelper12 = 12,      // function 0x1407f1b80, also 16
    kActHelper13 = 13,      // function 0x1407f1920, also 17
    kActHelper14 = 14,      // function 0x1407f1810, also 18
    kActHeal = 15,          // (cast, float percent of the maximum): gives life
    kActHelper16 = 16,
    kActHelper17 = 17,
    kActHelper18 = 18,
    kActLockGates = 19,     // no arguments: locks all open gates of the quest
    kActHideStart = 20,     // no arguments: a remark of any speaker, hides a message, clears flag 0x20000. GUESS
    kActAction21 = 21,      // no arguments: clears flag 4, sets flag 0x100 of the quest, resets the HUD
    kActHidePlayers = 22,   // (1 on, else off): vf29 of all casts of the players. GUESS
    kActChangeState = 23,   // (state): the script goes to another state; 69 is the same
    kActSetGate = 25,       // (stage, target stage, open, demo): opens (above 0) or closes a warp gate; with demo not 0
                            // a cutscene shows it. The result of the gate says when the action has ended
    kActTalk = 26,          // (conversation, priority, stage or -1): a line of dialogue, only if on this stage
    kActAppear1 = 27,       // function 0x1407f3fd0 with 1, 44 with 2, 45 with 3: a cast appears, with a cutscene
    kActLeaveDemo = 28,     // function 0x1407f2410: another cutscene of a cast. GUESS
    kActShowResult = 29,    // (1 or other; 1 at once, else with a question): ends the mission with the result.
                            // GUESS: the first one is success
    kActShowTheme = 30,     // function 0x1407f2910: stops the cutscene and shows the theme of the quest
    kActSetSkin = 31,       // (cast, skin)
    kActSetValue3e8 = 32,   // (number): GUESS, stored with flag 2
    kActShowTitle = 33,     // (0-3): a title text, 1.6 seconds; 3 sets only a flag
    kActWaitPlayers = 35,   // no arguments: waits for the other players, then the start text. GUESS
    kActSetClock = 36,      // (0 back by, 1 forward by, 2 set to; float seconds): the clock of the battle
    kActSetInvincible = 37,  // (1 on, else off; cast; float): vf30 of the cast. GUESS: no damage below this life
    kActStopTalk = 38,      // no arguments: stops all dialogue
    kActSetStat = 39,       // function 0x1407f3040: sets a stat of a cast
    kActSetBit16 = 40,      // (cast, 1 on, else off): bit 16 of the flags of the cast
    kActSetGoal = 41,       // (cast; 0-6 kind; 1 for good): what the AI of the cast is after
    kActSetTarget = 42,     // (cast; target cast; 1 only this one): whom the AI of the cast fights
    kActSetActive = 43,     // (cast; 1 on, else off; 1 also resets its motion): lets the cast act. GUESS
    kActAppear2 = 44,
    kActAppear3 = 45,
    kActHelper46 = 46,      // function 0x1407f1c20
    kActSetNpcTalk = 47,    // (cast, number or below 0 for none): what the NPC says when spoken to. GUESS
    kActHelper48 = 48,      // (int, int, int, float): function 0x1407f58e0
    kActHelper49 = 49,      // (int, int, int): function 0x1407f55d0
    kActSetMember = 50,     // (id, 1 on, else off): 0x14080bb20 or 0x1408138c0. GUESS
    kActSendEvent6 = 51,    // (cast, number): sends event 6 to attachment 2 of the cast
    kActSwapCast = 52,      // (char[24] name, cast): another character file for the cast; the local player
                            // loses the target
    kActSetMark = 53,       // (cast; 1 on, else off): mark of an object or NPC. GUESS
    kActHelper54 = 54,      // function 0x1407f20b0 with 1, 83 with 0: a cutscene with speech of a cast. GUESS
    kActAppear = 55,        // (cast): appears, with those that belong to it; waits until they are there
    kActClearBit12 = 56,    // (cast): clears bit 12 of the flags of the cast
    kActWait = 57,          // (float seconds): waits
    kActChangeStage = 58,   // (stage, fade): 1 black, 2 no picture, 3 no fade, else white. Moves the player there and
                            // waits until the stage has changed
    kActHelper59 = 59,      // function 0x1407f3a60
    kActDamage = 60,        // (cast, float percent of the maximum; 100 and more: 101): damage, only on the side that
                            // runs the quest
    kActSetRemark = 61,     // (cast, kind of remark, number, number): what the cast says of the players on an occasion
    kActHelper62 = 62,      // function 0x1407f0230
    kActSetValue404 = 63,   // (cast, float number): GUESS, stored as int
    kActAddPair = 64,       // (number, number): adds a pair to the state of the battle. GUESS: files to load
    kActHelper65 = 65,      // function 0x1407f0d10: one of several objects at random. GUESS
    kActSetMobFlag4 = 66,   // (cast; 1 clears, else sets): flag 4 of the fighter
    kActSetText67 = 67,     // (char[] text): goes to the state of the battle
    kActSetCollision = 68,  // (cast; 1 off, else on): whether others bump into the fighter ("Atari")
    kActChangeState69 = 69,
    kActTalkGroup = 70,     // (0-2 who begins or 3 for all; three casts): an exchange between the
                            // casts, if all are there
    kActHelper71 = 71,      // function 0x1407f4590: the tutorial window
    kActGiveObject = 72,    // (cast, id): hands an object to a fighter; waits for flag 4 (see 66). GUESS
    kActHelper73 = 73,      // (cast): function 0x1407efdb0 with 0
    kActSlot28 = 74,        // (cast): vf28 of the cast
    kActSetFlag4 = 75,      // (1 "PLAY" clears, else "STOP" sets): flag 4 of the quest; the log calls only 0 "STOP"
    kActCopyLife = 76,      // (from cast, to cast): the same life
    kActSetStatePair = 80,  // (number, number): two numbers in the state of the battle (+0x310)
    kActHelper81 = 81,      // (cast; 1 on, else off): function 0x1407efdb0
    kActTalkCast = 82,      // (conversation, priority, stage or -1, not used, cast): like 26 with the looks of the cast
    kActHelper83 = 83,
    kActSendEvent0 = 84,    // (number): sends event 0 to attachment 3 of the own cast. GUESS
    kActAddTime = 85,       // (0, float seconds): more time, shown by the HUD; other kinds do nothing
    kActShowPart9 = 86,     // (0 hide, else show; number): the score part of the HUD. GUESS
    kActShowParts11 = 87,   // (0 hide, else show): two parts of the HUD
    kActSetSkillLock = 88,  // (cast; 1 on, else off; mask): vf55 of the cast. Bit 0 all, bits 1-9 one slot each,
                            // bits 30 and 31 also tell the HUD. GUESS
    kActSetBit11 = 89,      // (cast; 1 clears, else sets): bit 11 of the flags of the cast
    kActShowCombo = 90,     // (1 to be done, else to be shown; combo or -1 to hide; cast): the combo list of the HUD
    kActShowPart35 = 91,    // (1 0x1401b2c70, else 0x1401b28c0): a part of the HUD
    kActHideCast = 92,      // (1 on, else off; cast): vf29, for one cast what 22 does for the players
    kActHelper93 = 93,      // function 0x1407f2df0: starts what 102 waits for
    kActToggleBit30 = 94,   // no arguments: turns bit 30 of the quest over
    kActShowText27 = 96,    // (char[20] text, 1 show, else hide): a text of the HUD
    kActStyleCommand = 97,  // (4 numbers): a command for the quest styles 4 and 5; waits for its end
    kActSetInput = 99,      // (number): 0x1401014d0 of the input of the battle
    kActStockLine = 100,    // (line): a stock line, "CAT_<character>_<number>"
    kActSetBreak = 101,     // (1 on, else off): flag 14 of the battle, with a message when on. GUESS
    kActWaitObject18 = 102, // no arguments: waits for the end of what 93 has started and deletes it
    kActClear414 = 103,     // (cast): clears two numbers of the cast (+0x414)
    kActResetCamera = 104,  // no arguments: puts the camera back
    // 34 (drops), 78, 79, 98, 137 and 142 (save data) are left out
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
