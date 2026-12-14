#pragma once

#include "nvse/prefix.h"
#include "nvse/PluginAPI.h"
#include "HintRules.h"
#include "Decrypt.h"
#include "Pong.h"
#include "TileShaderPatch.h"

#include <d3d9.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <random>
#include <string>
#include <vector>

namespace sth {

static_assert(sizeof(void*) == 4, "Fallout New Vegas requires a 32-bit plugin.");

constexpr char kPluginName[] = "RobCoArcade";
struct Menu;
struct Tile;

constexpr std::uintptr_t kHackingMenu = 0x011D95B8;
constexpr std::uintptr_t kHackingInterface = 0x011D95BC;  // HackingMenu::pim, the InterfaceManager.
constexpr std::size_t kOverTileTargetOffset = 0xCC;       // InterfaceManager::pOverTileTarget
constexpr std::size_t kCursorTileOffset = 0x28;           // InterfaceManager::pCursor
constexpr std::size_t kCursorPosOffset = 0x2C;            // InterfaceManager::sCursorPos: x, depth, z (up)
constexpr std::size_t kShowMouseOffset = 0x7D;           // InterfaceManager::bShowMouse
constexpr std::uintptr_t kInputGlobals = 0x011F35CC;     // OSInputGlobals*, xNVSE 6.4.9
constexpr std::size_t kMouseDeltaX = 0x1B24;             // GetMouseAxis(1), 0x00A239E0
constexpr std::size_t kMouseDeltaY = 0x1B28;             // GetMouseAxis(2)
// NiAVObject::m_kWorld: rotate (3x3, rows), translate, scale; NiGeometryData vertices.
constexpr std::size_t kWorldRotateOffset = 0x68;
constexpr std::size_t kWorldTranslateOffset = 0x8C;
constexpr std::size_t kWorldScaleOffset = 0x98;
constexpr std::size_t kVerticesOffset = 0x20;
constexpr std::uintptr_t kPlayer = 0x011DEA3C;
constexpr std::uintptr_t kRenderer = 0x011F4748;
constexpr std::uintptr_t kGetClampedActorFloatValue = 0x0066EF50;
constexpr std::uintptr_t kAllocate = 0x00401000;
constexpr std::uintptr_t kScissorTriShapeVtable = 0x010C2E7C;
constexpr std::uintptr_t kTileShaderPropertyVtable = 0x010B9D28;
constexpr std::uintptr_t kImageStart = 0x00400000;
constexpr std::uintptr_t kImageEnd = 0x01300000;

// NiGeometry::m_spShader, TileShader::spTilePixelShader[2] (the "VC" program),
// NiD3DPixelShader::m_hShader and its GetShaderHandle slot. Each one is checked at run time.
constexpr std::size_t kGeometryShaderOffset = 0xC0;
constexpr std::size_t kVertexColorProgramOffset = 0x84;
constexpr std::size_t kShaderHandleOffset = 0x2C;
constexpr std::size_t kGetShaderHandleSlot = 0x7C;

// TileShaderProperty members.
constexpr std::size_t kTintOffset = 0x68;
// A text tile's shape (NiGeometry): its local translate and scale, and its geometry data's vertex
// count and vertices, to find where the glyphs' ink sits in the tile.
constexpr std::size_t kLocalTranslateOffset = 0x58;
constexpr std::size_t kLocalScaleOffset = 0x64;
constexpr std::size_t kGeometryDataOffset = 0xB8;
constexpr std::size_t kVertexCountOffset = 0x08;
constexpr std::size_t kUseVertexColorsOffset = 0x92;

constexpr std::size_t kFadeStateOffset = 0x24;
constexpr std::size_t kFirstGridLineOffset = 0x38;  // HackingMenu::IOLines[4]
// HackingMenu::TerminalIO starts with its HackingText: strText (BSStringT: chars, u16 length),
// then pCurrentlyDisplayedText and bIsTextRemaining (set once the line is fully typed).
constexpr std::size_t kLineTextOffset = 0x00;
constexpr std::size_t kLineLengthOffset = 0x04;
constexpr std::size_t kLineDisplayedOffset = 0x24;
constexpr std::size_t kLineTypedOffset = 0x29;
constexpr std::size_t kLineTextTileOffset = 0x2C;
constexpr std::size_t kHeaderRectOffset = 0x110;   // pTiles[1], parent of IOLines[2] and attempt squares.
constexpr std::size_t kPasswordRectOffset = 0x114;
constexpr std::size_t kLogRectOffset = 0x118;      // pTiles[3], hacking_password_log_rect.
constexpr std::size_t kCursorRectOffset = 0x11C;   // pTiles[4], hacking_cursor (blinking square).
constexpr std::size_t kLogHeadOffset = 0x168;     // xLogTiles: head, tail, count.
constexpr std::size_t kLogTailOffset = 0x16C;
constexpr std::size_t kGuessTilesOffset = 0x174;  // xGuessTiles: the attempt squares (count at 0x17C).
constexpr std::size_t kWordListOffset = 0x180;     // wordList: BSSimpleList<char*>, head node inline.
constexpr std::size_t kUsedBonusesOffset = 0x188;
constexpr std::size_t kTerminalOffset = 0x194;     // BGSTerminal*
constexpr std::size_t kTerminalRefOffset = 0x198;  // TESObjectREFR*
constexpr std::size_t kFormIdOffset = 0x0C;
constexpr std::size_t kPasswordOffset = 0x19C;
constexpr std::size_t kAttemptsOffset = 0x1A0;
constexpr std::size_t kWordsRemainingOffset = 0x1A8;
constexpr std::size_t kWordLengthOffset = 0x1AC;
constexpr std::size_t kBufferPosOffset = 0x1B0;    // iBufferPos: each word's slot, in wordList order.
constexpr std::size_t kStageOffset = 0x1C4;
constexpr std::size_t kPlayerActorValueOwnerOffset = 0xA4;
constexpr unsigned kRepairActorValue = 0x27;
constexpr unsigned kScienceActorValue = 0x28;
constexpr unsigned kPerceptionActorValue = 0x06;
constexpr unsigned kEnduranceActorValue = 0x07;
constexpr unsigned kIntelligenceActorValue = 0x09;
constexpr unsigned kAgilityActorValue = 0x0A;
constexpr unsigned kLuckActorValue = 0x0B;
// HackingMenu members (xFNV HackingMenu.h): IOLines at 0x28, xEntryText, pTiles, Sounds.
constexpr std::size_t kIoLinesOffset = 0x28;
constexpr std::size_t kEntryTextOffset = 0xE0;     // HackingText; its strText chars come first.
constexpr std::size_t kEnterSoundOffset = 0x15C;   // Sounds[4], UIHackingCharEnter.
constexpr std::size_t kSoundsOffset = 0x12C;       // BSSoundHandle Sounds[5], 12 bytes each.
constexpr unsigned kSoundPassGood = 1;
constexpr unsigned kSoundPassBad = 2;
constexpr unsigned kSoundCharScroll = 3;
constexpr unsigned kSoundCharEnter = 4;
constexpr std::size_t kTotalAttemptsOffset = 0x1A4;
constexpr std::size_t kLastTargetOffset = 0x1C0;   // pLastTarget: DoInGame redoes the entry when it changes.
constexpr std::size_t kOverTileOffset = 0x1C8;
constexpr std::size_t kSuppressEntryOffset = 0x1D8;
constexpr std::size_t kTileParentOffset = 0x28;

// FalloutNV.exe 1.4.0.525 (addresses from fnv_decomp, logic from xFNV HackingMenu.cpp).
constexpr std::uintptr_t kDoClickSlot = 0x010728F4 + 3 * 4;  // HackingMenu vtable, DoClick.
constexpr std::uintptr_t kStockDoClick = 0x00766B80;
constexpr std::uintptr_t kDoIdleSlot = 0x010728F4 + 11 * 4;  // HackingMenu vtable, DoIdle.
constexpr std::uintptr_t kStockDoIdle = 0x00767C90;
constexpr std::uintptr_t kPadDownSlot = 0x010728F4 + 14 * 4;
constexpr std::uintptr_t kStockPadDown = 0x00767610;
constexpr std::uintptr_t kPadUpSlot = 0x010728F4 + 15 * 4;
constexpr std::uintptr_t kStockPadUp = 0x00767B80;
constexpr std::uintptr_t kTerminalPickSlot = 0x0106EBE4 + 6 * 4;
constexpr std::uintptr_t kStockTerminalPick = 0x007FFBA0;
constexpr std::uintptr_t kIsTopMenu = 0x00702450;
constexpr std::uintptr_t kRealHeight = 0x00706E20;
constexpr std::uintptr_t kTileRealX = 0x00A013D0;
constexpr std::uintptr_t kTileRealY = 0x00A01440;
constexpr std::size_t kMenuRoot = 4;
constexpr std::size_t kOverRendered = 0x170;
constexpr std::size_t kRenderedX = 0x4AC, kRenderedY = 0x4B0;
// UpdateInterface (0x70C4A0) copies 11D8A6C to 11D8A54, then polls
// XInput into 11D8A6C. The current XINPUT_GAMEPAD follows its packet number.
constexpr std::uintptr_t kCurrentPad = 0x011D8A70;
inline bool HackingOnTop() { return reinterpret_cast<bool (__cdecl*)(int)>(kIsTopMenu)(0x41F); }
// FORenderedTerminal::Draw, slot 3 (fnv_decomp forenderedterminal.cpp,
// JIP class_vtbls.h). The same renderer gets a new pMenuTile after the hack.
constexpr std::uintptr_t kTerminalDrawSlot = 0x0106EBE4 + 3 * 4;
constexpr std::uintptr_t kStockTerminalDraw = 0x007FF7C0;
constexpr std::size_t kRenderedMenuTile = 0x18;
constexpr std::uintptr_t kTileImageVtable = 0x0106F01C;
constexpr std::size_t kTileModel = 0x2C;
constexpr std::size_t kImageShaderProperty = 0x40;
constexpr std::size_t kShaderTileTexture = 0x60;
constexpr std::size_t kNiObjectFlags = 0x30;
constexpr unsigned kAppCulled = 1;
constexpr std::uintptr_t kRemoveDud = 0x0076A730;
constexpr std::uintptr_t kScrollLog = 0x00767EF0;
constexpr std::uintptr_t kAddAttemptSquare = 0x0076AD50;
constexpr std::uintptr_t kListRemoveTail = 0x004EDF00;  // NiTPointerListBase::RemoveTail
constexpr std::uintptr_t kClearEntry = 0x00768020;
constexpr std::uintptr_t kGetSelectedTileIndex = 0x00769700;
constexpr std::uintptr_t kAddUsedBonus = 0x0076B660;
constexpr std::uintptr_t kTextAssign = 0x00759F20;       // HackingText::operator=(const char*)
constexpr std::uintptr_t kTextForceFinish = 0x00700110;
constexpr std::uintptr_t kTextSetBlink = 0x00726D50;
constexpr std::uintptr_t kAudio = 0x011F6D98;                // BSAudio* singleton (fnv_decomp bssoundhandle.cpp)
constexpr std::uintptr_t kAudioGetHandleByFormId = 0x00AD73B0;  // BSAudio::GetSoundHandleByNumericID
constexpr std::uintptr_t kSoundPlay = 0x00AD8830;            // BSSoundHandle::Play(bool loop)
constexpr std::uintptr_t kSoundStop = 0x00AD88F0;            // BSSoundHandle::Stop()
constexpr std::uintptr_t kSoundSetStaticAttenuation = 0x00AD89B0;  // BSSoundHandle::SetStaticAttenuation(uint16_t)
constexpr std::uintptr_t kSoundSetModFrequency = 0x00AD8A90; // BSSoundHandle::SetModFrequency(float)
constexpr std::uintptr_t kSoundSetVolume = 0x00AD89E0;       // BSSoundHandle::SetVolume(float)
constexpr std::uintptr_t kSoundRelease = 0x00AD8D10;         // BSSoundHandle::Release()
// BSGameSound::SoundFlags: IS_2D (0x1) | SYSTEM_SOUND (0x20), plus ONE_SHOT (0x100) or LOOP (0x10).
constexpr std::uint32_t kSoundFlagsUiOneShot = 0x121u;
constexpr std::uint32_t kSoundFlagsUiLoop = 0x31u;

struct SoundHandle {
    std::int32_t id = -1;
    bool assumeSuccess = false;
    std::uint8_t pad[3]{};
    std::uint32_t state = 0;

    bool Valid() const { return id != -1; }
};
static_assert(sizeof(SoundHandle) == 12, "BSSoundHandle must be 12 bytes.");
constexpr std::uintptr_t kInterfaceInstance = 0x004B7210;
constexpr std::uintptr_t kHas360Controller = 0x004B71D0;
constexpr std::uintptr_t kTileSetString = 0x00A01350;
constexpr std::uintptr_t kTileUpdateAll = 0x00A04200;        // Tile::UpdateAll(bool doNiUpdate)
constexpr std::uintptr_t kTileSetFloat = 0x00A012D0;         // Tile::Set(trait, float, bool clearActions)
constexpr std::uintptr_t kTileReadFile = 0x00A01B00;         // Tile::ReadFile: a menu XML file's tiles under this one
// Our layer for whole-screen shows, 34 lines laid out exactly as the field's.
constexpr char kLayerFile[] = "Data\\Menus\\RobCoArcade\\takeover.xml";
constexpr char kLayerName[] = "sth_takeover";
constexpr char kLayerLinePrefix[] = "sth_line_";
constexpr std::uintptr_t kGetExperiencePoints = 0x006705B0;  // ExperiencePoints::GetExperiencePoints
constexpr std::uintptr_t kHackDifficulty = 0x005011A0;       // BGSTerminal::GetHackDifficultyLockLevel
constexpr int kActivityHackComputer = 2;
constexpr std::uintptr_t kDudRemovedSetting = 0x011D1E78;  // sHackingDudRemoved
constexpr std::uintptr_t kHeader2Setting = 0x011D430C;     // sHackingHeader2
constexpr std::uintptr_t kHeader3Setting = 0x011D2E20;     // sHackingHeader3
constexpr std::uintptr_t kWarningSetting = 0x011D1F74;     // sHackingWarning (last attempt)
constexpr std::size_t kRewardExperienceSlot = 0x488;       // PlayerCharacter::RewardExperience
constexpr std::size_t kGetPerkRankSlot = 0x4A0;            // Actor::GetPerkRank(BGSPerk*, bool), slot 0x128
constexpr std::uintptr_t kLookupFormById = 0x004839C0;     // TESForm::GetFormByNumericID
// The engine's own Wild Wasteland perk (xFNV TESDataHandler: kPerkWildWasteland; the credits
// and the script command that plays them check it the same way).
constexpr std::uint32_t kPerkWildWasteland = 0x000ED568;
constexpr std::uint8_t kFormTypePerk = 0x56;
constexpr std::size_t kFormTypeOffset = 0x04;

constexpr unsigned kStageIntro = 0;
constexpr unsigned kStagePregame = 1;
constexpr unsigned kStageInGame = 2;
constexpr unsigned kStageFinished = 4;
constexpr unsigned kFadeShown = 1;

enum Trait : unsigned {
    kX = 4001,
    kY = 4002,
    kVisible = 4003,
    kAlpha = 4009,
    kDepth = 4013,
    kHeight = 4016,
    kWidth = 4017,
    kRed = 4018,
    kGreen = 4019,
    kBlue = 4020,
    kFont = 4025,       // 0xFB9, kTileValue_Font
    kUser1 = 4101,  // hacking_password_file_rect: x of the floating word, -1 when it is hidden.
    kUser4 = 4104,  // And of its second half, when the word wraps to the next line.
    kListIndex = 4012,
    kString = 4036,
    kUser0 = 4100,
    kColumn = kUser0,
    kRotateAngle = 4090,  // Radians; the shape turns about (rotateaxisx, rotateaxisy) of the tile.
    kRotateAxisX = 4091,
    kRotateAxisY = 4092
};

struct TileValue {
    unsigned id;
    const Tile* parent;
    float number;
    const char* string;
};

template <class Value>
struct ListNode {
    const ListNode* next;
    const ListNode* previous;
    Value value;
};

using BonusNode = ListNode<unsigned>;
using LogNode = ListNode<const Tile*>;

template <class T>
T Read(const void* object, std::size_t offset)
{
    T value;
    std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
    return value;
}

template <class T>
void Write(void* object, std::size_t offset, const T& value)
{
    std::memcpy(static_cast<std::byte*>(object) + offset, &value, sizeof(value));
}

template <class Result, class... Args>
Result CallThis(std::uintptr_t address, const void* object, Args... args)
{
    using Function = Result (__thiscall*)(const void*, Args...);
    return reinterpret_cast<Function>(address)(object, args...);
}

} // namespace sth
