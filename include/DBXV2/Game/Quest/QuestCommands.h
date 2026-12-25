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
    kCondCharaDefeats = 10,    // (char[4] character; count; costume, below 0 any): the casts with this character were
                               // defeated at least so often together; 13 is the same
    kCondCastOnStage = 11,     // (cast, 0 for the own one; stage; 1 also waits for the end of a demo): it has arrived
    kCondChance = 12,          // (percent): drawn once when the script is loaded
    kCondCharaDefeats13 = 13,
    kCondEnemiesOut = 14,      // (count): at least so many casts of side 2 are out
    kCondOtherEventRan = 15,   // no arguments: see EventTable::IsOtherEventRun
    kCondOwnLife = 16,         // (below, float percent): the cast of the player
    kCondTeamLife = 17,        // (below, team, float percent): 1 the players, 2 side 1, 3 side 2; else all
    kCondCastDefeats = 18,     // (cast, count): GUESS, the number at +4 of the statistics of the player; its writer
                               // was not found
    kCondDialogClosed = 19,    // no arguments: the dialog that an action opened is closed; players may move again
    kCondFlag = 20,            // (flag 0-63, on): one of the flags of the quest
    kCondLocalRaceSex = 21,    // (race, 6 any; sex, 2 any): the fighter of the local player
    kCondOnlineCount = 22,     // (below, count): GUESS, players in the room; 0x140805db0 not read (session)
    kCondStageCount = 23,      // (stage, side or 0, count): exactly so many casts are on the stage and not out
    kCondCastSkillRunning = 24,  // (cast, type 0-3 and index; type 4 is a transformation)
    kCondCastHitBySkill = 25,  // (cast, type, index): the last skill that hit the cast is this one, then forgets it.
                               // Only battles with crystals keep it
    kCondCastBeatenBySkill = 26,  // (cast, type, index): the cast can only be beaten with this skill: its life stays
                               // above a minimum until a hit with it. Holds when the cast is out
    kCondTalkFinished = 27,    // (conversation): a conversation is over
    kCondTeamDefeats = 28,     // (count; 0 all, 1 own side, 2 enemies; stage or -1): the casts of the side that are on
                               // the stage now were defeated at least so often together
    kCondAlways29 = 29,
    kCondPlayerTargets = 30,   // (cast): a player is aiming at the cast
    kCondAlways31 = 31,
    kCondCastPresent = 32,     // (cast): not out
    kCondCastDown = 33,        // (cast): knocked out
    kCondDemoClosed = 34,      // no arguments: no cutscene of action 59 is running; gives back the parts of the HUD
                               // that 59 has hidden. GUESS: that state 1 of the battle is such a cutscene
    kCondCastTargetsPlayer = 35,  // (cast): the target of the cast is a player who is still in the game
    kCondResultCount = 36,     // (type, id, count): an entry in one of two lists of the results; -1, -1 counts all
    kCondCastHasBall = 37,     // (cast): one of the seven dragon balls is with the team of the cast
    kCondObjectCount = 38,     // (count): at least so many objects (quest system +0x918)
    kCondAlways39 = 39,
    kCondFilesReady = 40,      // no arguments: the characters of the battle are loaded
    kCondTalkChoice = 41,      // (conversation): the choice of a conversation was made
    kCondTimer = 42,           // (three numbers for 0x14080eec0)
    kCondPlayerPresent = 43,   // (number of a player): the fighter of this player is in the battle. Only the leader asks
    // 44 and 45 are left out: save data
    kCondDemoFrame = 46,       // (frame): the cutscene has reached this frame
    kCondBallHolder = 47,      // (side): a player holds a dragon ball: 0 anyone, 1 or 2 same side, 3 other side
    kCondTimeLeft = 48,        // (below, float seconds): the time that is left in the battle
    kCondCastRevived = 49,     // (cast): it is in state 7; holds also when there is no such cast
    kCondCastOnScreen = 50,    // (cast): inside the picture and in front of the camera; only with camera 1 in use
    kCondHud34Done = 51,       // no arguments: the display HudSub_34 has ended
    kCondBattlePhase = 52,     // (number of 0x140181ba0)
    kCondPlayerInput = 53,     // (three numbers for 0x140101360, one for 0x14007d6e0)
    kCondHudResult = 54,       // (number of 0x1401b50d0): the answer of the display, taken once
    kCondCastStatus = 55,      // (cast; question, see CastQuestion; not 0 for the opposite)
    kCondVoiceFinished = 56,   // (line): a stock line of a character is over
    kCondCastDamage = 57,      // (cast, points): lost life, by the life of the giant or erosion where there is one
    kCondFlag23Clear = 58,     // no arguments: bit 23 of the flags of the quest is clear
    kCondPartner = 59,         // (character): the partner of the player is this one
    kCondOwnKind = 60,         // (0 own, 1 not own character, else both; race, 6 any; sex, 2 any)
    // 61 is left out: save data
    kCondCastKind = 62,        // (cast; the three of 60)
    kCondGbbValue = 63,        // (item, not 0; below; float number): battles with crystals only
    kCondCastBit1 = 64,        // (cast, on): bit 1 of its flags is on (1) or off (0)
    kCondListEntry = 65,       // (0-2 for the types 6, 7, 11; list 0 or 1; number): GUESS, the writer is not read
                               // (network)
    kCondSideState = 66,       // (0 asks for 1, else 0): GUESS, only when the kind of the lists of 65 is 2
    kCondShenronPhase = 67,    // (phase): StyleShenronBattle +0x10
    kCondErodeState = 68,      // (below, state): only in battle style 6
    kCondAsyncDone = 69,       // no arguments: a request of an action was answered, taken once
    kCondShenronStep = 70,     // (step): StyleShenronBattle +0x14
    kCondBattleValue24 = 71,   // (number): state of the battle +0x24
    kCondCastsDefeats = 72,    // (15 casts, count; each one byte): these casts were defeated at least so often
                               // together; a cast that is named twice counts once
    kCondValue = 73,           // (value 0-127, number): one of the numbers of the quest is this
};

// What condition 55 asks about a cast. Holds when there is no such cast. When a
// quest is not of the kind that a question needs, the answer is no, also for the
// opposite. "Boss quest": kinds 4, 5, 12, 13, 14 and 16. GUESS: names.
enum CastQuestion {
    kCastEntersStyleStage = 0,  // it has come to the stage of the battle style; opposite: it has left that stage.
                               // Holds until its next change of stage. Styles 3 to 5, not during a cutscene
    kCastHypnoStarts = 1,      // style 3: it is being hypnotized (state 0x30)
    kCastHypnoEnds = 2,        // style 3: it recovers from the hypnosis (state 0x32)
    kCastHypnotized = 3,       // style 3
    kCastBossShotOut = 4,      // boss quest: the large shot of the boss is out; the cast does not matter
    kCastReceives = 5,         // boss quest: its fighter is in the state 0x18 (MOB_STATE_RECEIVE)
    kCastBossHitByShot = 6,    // boss quest: a large shot has hit the boss, it falls; the cast does not matter
    kCastGuardActive = 7,      // styles 4 and 5: the guard of its stage is still in the battle (see StyleRisanBattle).
                               // GUESS: with one, slot 67 of the cast decides for both forms
    kCastWayOpen = 8,          // styles 4 and 5, begun: the guard of its stage is beaten and the gate from there to the
                               // stage of the boss is open; opposite: the guard is there
    kCastGuardsGone = 9,       // styles 4 and 5, begun: no stage has a guard left; the cast does not matter. GUESS
    kCastCombiStarter = 10,    // it has started a combination skill; 10 to 12 have no opposite
    kCastCombiPartner = 11,    // it is the partner in one
    kCastCombiEnded = 12       // it was in one and is no longer
};

// The actions of a quest script. GUESS marks names and arguments that are not
// certain. "stage" is the number of a stage of the game; -1 is any stage where
// that is said.
enum QuestAction {
    kActSetB0 = 1,          // no arguments: from now on each change of the stage puts the objects and NPCs of the
                            // quest on the new stage (+0xb0)
    kActFadeIn = 2,         // (float seconds; 0 white, else black; 0 hides the HUD, else shows it; 1 lets the players
                            // act, 0 holds them): the picture comes back
    kActFadeOut = 3,        // the same arguments: the picture goes. Does not wait for its
                            // end, see condition 7
    kActPlayBgm = 4,        // (0 music of the quest, 1 bank 2; cue; int milliseconds to fade in); waits for the fade.
                            // Nothing when the player has chosen own music, the same for 5
    kActStopBgm = 5,        // (0 music, 1 cue 0x19a; not used; int milliseconds to fade out)
    kActLoadDemo = 6,       // (char[20] name; loading screen 1 black, 2 none, 3 nothing, else white): loads the
                            // cutscene "name/name" with the actors of 7; "TITLE_00" has no loading screen
    kActAddDemoActor = 7,   // (cast): the next actor of the cutscene, up to seven
    kActStartDemo = 8,      // no arguments: starts the cutscene that 6 has loaded; nothing while 116 plays
    kActEndDemo = 9,        // (not used; let act; short show, short value): ends the cutscene and puts the battle
                            // back. let act: 1 lets the players act, 0 holds them; show 1: the HUD again.
                            // The last number goes to the setup of the stage
    kActResetCast = 10,     // (cast, not used): the cast gets state 1 and its fighter stands idle again
    kActSetFace = 11,       // (cast, face)
    kActRemoveCast = 12,    // (cast; 1 also resets the motion of the casts linked to it): takes a cast out of the
                            // battle at once; also 16
    kActMoveCast = 13,      // (char[20] place; cast; 1 fights at once, else waits; fade 1-3): a cast comes to a
                            // place, behind a fade if it is on this stage; also 17
    kActSetFighting = 14,   // (cast; 1 on, else off): lets a waiting cast take part in the fight, or takes it out
                            // ("EnemyDraw"); also 18
    kActHeal = 15,          // (cast, float percent of the maximum): gives life
    kActRemoveCast16 = 16,  // like 12
    kActMoveCast17 = 17,    // like 13
    kActSetFighting18 = 18, // like 14
    kActLockGates = 19,     // no arguments: locks all open gates of the quest
    kActShowHud = 20,       // no arguments: shows all usual parts of the HUD, a fighter of the own side makes remark
                            // 8, clears flag 0x20000
    kActAction21 = 21,      // no arguments: clears flag 4, sets flag 0x100 of the quest, resets the HUD
    kActLetPlayersAct = 22, // (1 on, else off): lets the players act or holds them
    kActChangeState = 23,   // (state): the script goes to another state; 69 is the same
    kActSetGate = 25,       // (stage, target stage, open, demo): opens (above 0) or closes a warp gate; with demo not 0
                            // a cutscene shows it. The result of the gate says when the action has ended
    kActTalk = 26,          // (conversation, priority, stage or -1): a line of dialogue, only if on this stage
    kActTrespass = 27,      // (cast; point; conversation, -1 none, -2 a remark; scene; stage, -1 or 72 for the one of
                            // the cast; 1 no title): a cast comes into the battle. Title of the HUD and cutscene,
                            // the gates of the stage are locked until its end. point: where on the map, the object
                            // TRESPASS_n, from 1000 on MSTSPASS_(n - 1000), -1 none; also in 28, 44, 45, 54, 83
    kActPlayCastDemo = 28,  // (cast, scene, conversation, point as in 27): cutscene with a cast who speaks, only for
                            // players on its stage
    kActShowResult = 29,    // (1 or other; 1 at once, else with a question): ends the mission with the result.
                            // GUESS: the first one is success
    kActShowTheme = 30,     // no arguments: holds the cutscene and shows the theme of the quest until it is closed
    kActSetSkin = 31,       // (cast, skin)
    kActSetValue3e8 = 32,   // (number): GUESS, stored with flag 2; no reader in the quest code
    kActShowTitle = 33,     // (0-3): a title text, 1.6 seconds; 3 sets only a flag
    kActWaitPlayers = 35,   // no arguments: GUESS, waits for the other players, then the start text; what it waits for
                            // is not read (network)
    kActSetClock = 36,      // (0 back by, 1 forward by, 2 set to; float seconds): the clock of the battle
    kActSetLeastLife = 37,  // (1 on, else off; cast; float percent, at least 0.1): life does not go below this
    kActStopTalk = 38,      // no arguments: stops all dialogue
    kActSetStat = 39,       // sets a stat of a cast; helper 0x1407f3040 not read (save data behind it)
    kActSetBit16 = 40,      // (cast, 1 on, else off): bit 16 of the flags of the cast
    kActSetGoal = 41,       // (cast; 0-6 kind; 1 for good): what the AI of the cast is after
    kActSetTarget = 42,     // (cast; target cast; 1 only this one): whom the AI of the cast fights
    kActSetActive = 43,     // (cast; 1 on, else off; 1 also resets its motion): puts the cast into the battle
                            // or takes it out
    kActTrespassTwo = 44,   // (2 casts, point, conversation, stage, 1 no title): like 27, scene 14
    kActTrespassThree = 45, // (3 casts, point, conversation, stage, 1 no title): like 27, scene 15
    kActExitWithDemo = 46,  // (cast; flags; line; cutscene; 1 leaves the battle as in 12, else goes to a stage;
                            // stage, -1 its own): leaves with a cutscene
    kActSetNpcTalk = 47,    // (cast; conversation, below 0 none): what the NPC says when a player speaks to it; also
                            // turns its mark on or off
    kActHelper48 = 48,      // (int, int, int, float): helper 0x1407f58e0 not read (save data behind it)
    kActPowerUp = 49,       // (cast; line, -2 a remark; cutscene): "PowerUpDemo", a cutscene; fills up a value of the
                            // cast first
    kActMarkStage = 50,     // (stage; 1 on, else off): the gates to this stage get the mark in the HUD that they have
                            // while an opponent is there
    kActSendEvent6 = 51,    // (cast, number): sends event 6 to attachment 2 of the cast
    kActSwapCast = 52,      // (char[24] name, cast): another character file for the cast; the local player
                            // loses the target
    kActSetMark = 53,       // (cast; 1 on, else off): the effect over an NPC and its name when a player is near;
                            // other casts ignore it
    kActChangeModel = 54,   // (cast, new cast, point, conversation, scene): the new cast takes the place of the other,
                            // with a cutscene; the first one speaks
    kActAppear = 55,        // (cast): appears, with those that belong to it; waits until they are there
    kActClearBit12 = 56,    // (cast): clears bit 12 of the flags of the cast
    kActWait = 57,          // (float seconds): waits
    kActChangeStage = 58,   // (stage, fade): 1 black, 2 no picture, 3 no fade, else white. Moves the player there and
                            // waits until the stage has changed
    kActPlayDemoOfCasts = 59, // (number; seven casts): plays a cutscene of kind 1 with these casts and waits for its
                            // end; not with music of 116
    kActDamage = 60,        // (cast, float percent of the maximum; 100 and more: 101): damage, only on the side that
                            // runs the quest
    kActSetRemark = 61,     // (cast, kind of remark, number, number): what the cast says of the players on an occasion
    kActAllowSkill = 62,    // (cast; 0-3 super 1-4, 4-5 ultimate 1-2, 6 evasive; 0 forbids, else allows): one skill
                            // of a cast
    kActSetSightDistance = 63, // (cast, float distance, stored as int): how near an opponent must be for the AI of
                               // the cast; none within it for 5 seconds and it gives up
    kActAddPair = 64,       // (number, number): adds a pair to the state of the battle, cleared at the end of a
                            // cutscene. GUESS: files to load; the likely reader 0x1401886a0 is not read (network)
    kActPlaceBall = 65,     // (place, below 0 random; ball 0-6, below 0 a random unused one; first place; end of
                            // places): puts down a Dragon Ball
    kActSetMobFlag4 = 66,   // (cast; 1 clears, else sets): flag 4 of the fighter
    kActSetText67 = 67,     // (char[] text): goes to the state of the battle
    kActSetCollision = 68,  // (cast; 1 off, else on): whether others bump into the fighter ("Atari")
    kActChangeState69 = 69,
    kActSkipTalkGroup = 70, // (kind 0-2 or 3 for all kinds; three casts): marks the exchange between the casts as
                            // done, so that it does not come; only if all are there
    kActOpenTutorial = 71,  // (page): opens the tutorial window, stops the battle until it is closed
    kActGiveBall = 72,      // (cast, dragon ball): gives a dragon ball to a fighter; waits for flag 4 (see 66)
    kActHelper73 = 73,      // (cast): function 0x1407efdb0 with 0
    kActSlot28 = 74,        // (cast): vf28 of the cast
    kActSetFlag4 = 75,      // (1 "PLAY" clears, else "STOP" sets): flag 4 of the quest; the log calls only 0 "STOP"
    kActCopyLife = 76,      // (from cast, to cast): the same life
    kActSetStatePair = 80,  // (number, number): two numbers in the state of the battle (+0x310)
    kActHelper81 = 81,      // (cast; 1 on, else off): function 0x1407efdb0
    kActTalkCast = 82,      // (conversation, priority, stage or -1, not used, cast): like 26 with the looks of the cast
    kActChangeModel83 = 83, // the same arguments; the new one speaks
    kActSetMasterStage = 84,  // (stage): the stage where a master may come to help the player
    kActAddTime = 85,       // (0, float seconds): more time, shown by the HUD; other kinds do nothing
    kActShowCount = 86,     // (0 hide, else show; number to compare with): a counter of the HUD
    kActShowParts11 = 87,   // (0 hide, else show): two parts of the HUD
    kActUseSecondSkills = 88,  // (cast; 1 on, else off; mask): loads skill slots from the second set of the setup
                            // of the fighter. Bit 0 all, bits 1-9 one slot each, bits 30 and 31 also tell the HUD.
                            // GUESS: what the slots 7 and 8 do
    kActSetBit11 = 89,      // (cast; 1 clears, else sets): bit 11 of the flags of the cast
    kActShowCombo = 90,     // (1 to be done, else to be shown; combo or -1 to hide; cast): the combo list of the HUD
    kActShowPart35 = 91,    // (1 0x1401b2c70, else 0x1401b28c0): a part of the HUD
    kActLetCastAct = 92,    // (1 on, else off; cast): for one cast what 22 does for the players
    kActHelper93 = 93,      // starts what 102 waits for; helper 0x1407f2df0 not read (save data behind it)
    kActToggleBit30 = 94,   // no arguments: turns bit 30 of the quest over
    kActShowText27 = 96,    // (char[20] text, 1 show, else hide): a text of the HUD
    kActStyleCommand = 97,  // (4 numbers): a command for the quest styles 4 and 5; waits for its end
    kActSetInput = 99,      // (number): 0x1401014d0 of the input of the battle
    kActStockLine = 100,    // (line): a stock line, "CAT_<character>_<number>"
    kActSetBreak = 101,     // (1 on, else off): GUESS, flag 14 of the battle, with a message when on. Without the flag
                            // the HUD gets four amounts from 0x1408564f0, not read (items)
    kActWaitObject18 = 102, // no arguments: waits for the end of what 93 has started and deletes it
    kActClear414 = 103,     // (cast): clears two numbers of the cast (+0x414)
    kActResetCamera = 104,  // no arguments: puts the camera back
    kActShowMapObject = 105, // (char[24] name; bit 0 shows, else hides; bit 1 also ends its effects): an object of the
                            // map
    kActSwapBodies = 106,   // (cast, cast): the two change bodies; not while the stage changes
    kActSetCastNumbers = 107, // (7 numbers, the last below 0 for 16): numbers of the list of casts; sets flags 0x100,
                            // 0x40000 and 0x800000 of the quest
    kActSetHudParts = 108,  // (0 all usual parts of the HUD, 1 only messages and dialogue; 0 sets, else clears flag 1
                            // of the HUD)
    kActSetCastFlags3e0 = 109, // (cast; 0 off, else on; mask of 1, 2, 4; float): vf102 of the cast
    kActShowHint = 110,     // (char[20] text, must be 0): the hint of the HUD
    kActHelper111 = 111,    // (int, int, int, int, float): like 48, with one more number; not read (save data behind
                            // it)
    kActPowerUpWithText = 112, // (cast; line; cutscene; text variable): like 49, with a text for the cutscene
    kActSetVar = 113,       // (char[24] text, index): a text variable of the script, 0x1407e9600
    kActHelper114 = 114,    // helper 0x1407f3530 not read (save data behind it)
    kActCastTalk = 115,     // (line; priority; stage, -1 any; cast): a line of dialogue, only if on this stage.
                            // GUESS: the cast
    kActStartCustomBgm = 116, // (cue, int milliseconds to fade in): music that 4, 5, 128 and 138 cannot change
    kActStopCustomBgm = 117, // no arguments: ends the music of 116
    kActReloadCast = 118,   // (cast): sets the cast up again, vf19; not with other players
    kActSetMobValue6630 = 119, // (cast; 0 off, else on): a number of the fighter (+0x6630)
    kActCalculate = 120,    // (value 0-127; 0 =, 1 +, 2 -, 3 *, 4 /, 5 %; kind of operand, operand): changes
                            // a value of the quest
    kActSetStatFromValue = 121, // (cast, stat, value 0-127): a stat of the cast from a value of the quest
    kActLimitLife = 122,    // (cast, value 0-127): life is at most this percentage, which is held to 1-100
    kActShareLife = 124,    // (from cast, to cast, float percent): gives away a part of the life and of the maximum
    kActAddCrystals = 125,  // (side of the player, GUESS; 0 add, 1 take; float number): mission points of the local
                            // player in a battle with crystals
    kActSendEvent126 = 126, // (event): stops the testing of the conditions of this script and tells the other players
                            // (network, not read)
    kActSetCrystalMission = 127, // (0 or 1 kind; 0 adds, 1 removes; char[12] name; char[12] name): a mission of a
                                 // battle with crystals for side 1 and side 2 (GUESS: sides), looked up by name
    kActPlayMusic = 128,    // (0-3 bank, cue, int milliseconds to fade in): like 4
    kActSetErodeMode = 129, // (mode): of the eroded dragon (StyleShenronBattle), also 130 to 134
    kActCountErode = 130,   // no arguments: counts one up and shows it
    kActStartErode = 131,   // (int, int, int, float percent, more): 0x140821290
    kActShowErode = 132,    // (1 or 0)
    kActSetShenronPoints = 133, // (char[21] name; char[7] name; 1 on, else off): the points of the dragon in the Shenron
                            // battle
    kActSetErodePhase = 134, // (phase)
    kActPlayShenronEvent = 135, // (number): plays an event cutscene of the kind 2 and waits for its end
    kActPlayToolDemo = 136, // (short[7] casts; short end; cutscene; line; flags): "PlayEToolEvent", a cutscene with
                            // up to seven casts
    kActPlayMusicWithBeat = 138, // (0-3 bank; cue; int block; int milliseconds to fade in): like 128, and the quest
                                 // hears of the events in the music. GUESS: block, it goes to CRI code
    kActSetMusicBlock = 139, // (0-3 bank, number): SetCuePlaybackFlag for the bank
    kActPlayVfx = 140,      // (kind, id, effect): an effect
    kActStopVfx = 141,      // (kind, id, effect): ends it
    kActShowErodeGauge = 143, // (1 or 2 for a change, else none; not 0: also set up for the mode of 129): the HUD
    kActText144 = 144,      // (char[] text): 0x14082c650, not read (save data)
    kActEndEvent = 145,     // no arguments: waits for the end of all dialogue. GUESS: then tells the other players;
                            // 0x140806f80 is not read (network)
    kActChooseBuffs = 146,  // (number; short[4] effects; int percent; short[4] effects): All-Star battle, shows one
                            // or, with this chance, two sets of effects to choose
    kActSlot56 = 147,       // (cast; 1 on, else off): vf56 of a cast from the list of the quest
    kActStartForm = 148,    // (cast, form): the fighter transforms
    kActSetBattlePart4ef0 = 149, // (1 or 2): 0x14016e2e0
    kActStartHide = 150,    // (packed, see HideArgs): only for fighters of the kind 3, 0x1400bb170
    kActCallHelp = 151,     // (int, int): 0x140063ce0
    kActKind3First = 152,   // (cast, int): only for fighters of the kind 3, 0x1400bb0d0
    kActHelper153 = 153,    // function 0x1407f2c60, not read (save data)
    kActLoadVoices = 154,   // no arguments: loads sound banks for the casts and waits for them. GUESS: voices; the
                            // loader is not read (save data behind it)
    kActMobObjectA00 = 155, // (cast): 0x140102810 of the fighter
    kActKind3Second = 156,  // (cast, float): only for fighters of the kind 3, 0x1400bb160
    kActKind3Third = 157,   // (cast): only for fighters of the kind 3, 0x1400bb280
    // 34 (drops), 78, 79, 98, 137 and 142 (save data) are left out
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
