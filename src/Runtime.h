#pragma once

#include "State.h"

namespace sth {

// Engine.cpp
extern std::mt19937 rng;
std::size_t Random(std::size_t count);
const TileValue* FindValue(const Tile* tile, Trait trait);
float GetFloat(const Tile* tile, Trait trait);
std::string_view GetString(const Tile* tile);
const Tile* FindRowText(const Tile* row);
float ActorValue(unsigned actorValue);
const void* At(const void* object, std::size_t offset);
const char* SettingText(std::uintptr_t setting);
std::string_view EntryText(const Menu* menu);
void PlaySound(const Menu* menu, unsigned sound);
void PlayFormSound(std::uint32_t formId, float volume = 1.0f, int staticAtten = -1);
void PlayArcadeSound(std::uint32_t formId, float volume, int staticAtten, float pitch);
void StartLoopSound(SoundHandle& handle, std::uint32_t formId, float volume = 1.0f);
void StopLoopSound(SoundHandle& handle);
void SetFloat(const Tile* tile, Trait trait, float value);

// Board.cpp
hints::Positions UsedBonuses(const Menu* menu);
bool IsRowText(std::string_view text);
void* GridLine(const Menu* menu, std::size_t row, Tile** tileOut = nullptr);
bool ReadBoard(const Menu* menu, std::array<Tile*, hints::kRows>& rows, hints::Board& board);
std::uint32_t TerminalFormId(const Menu* menu);
bool LayerFileThere();
hints::Anomaly AnomalyFor(const Menu* menu);
int LockLevel(const Menu* menu);
void PrepareBoard(const Menu* menu);
void PlantTokens(const Menu* menu);
std::string ReadPassword(const Menu* menu, const hints::Snapshot& field);
void ObserveGuesses(const Menu* menu);

// Glyphs.cpp
bool InImage(const void* pointer);
ColorMode ResolveColorMode(const void* shape);
void* TextShape(const Tile* text);
void* RowShape(const Tile* row);
int ToByte(float channel);
void ColorRow(const Tile* text, const hints::RowStyles& styles, RenderedRow& previous, ColorMode mode,
              hints::Look look, hints::Sweep sweep, const hints::FullRowStyles* full = nullptr);
void RestoreRows(const Menu* menu);

// Animations.cpp
bool ShowFrame(const Menu* menu, std::size_t index, std::string_view wanted, bool rebuildNow = true);
bool ShowFace(const Menu* menu, std::size_t index, bool grimace, bool rebuildNow = true);
hints::Cursor CursorOn(const Menu* menu);
void RefreshEntry(Menu* menu);
void WriteRow(Tile* tile, const hints::Snapshot& field, std::size_t row);
void RebuildTiles();
hints::Positions BugDirt(DWORD now);
void SetEyesMoods(const Menu* menu);
void EyesReact(const Menu* menu, unsigned attemptsBefore, unsigned wordsBefore);
bool AnimateTokens(const Menu* menu, bool live, const hints::Positions& asleep, hints::Cursor cursor);
void Unhaunt(Menu* menu, bool rebuildNow = true);
bool Haunt(Menu* menu, hints::Cursor cursor);

// Actions.cpp
bool RiskArmed(const Menu* menu);
void RewardExperience(int amount);
void RemoveDuds(Menu* menu, int count, LogLines& log);
void SpendArcadeToken(Menu* menu, Show show, LogLines& log);
bool HandleTokenClick(Menu* menu, int id, Tile* target);
void Quip(Menu* menu, unsigned attemptsBefore, unsigned stageAfter);
bool Abduct(Menu* menu);
void PurgePeek(const Menu* menu);

// Hooks.cpp
void PayBonus(Menu* menu, bool guessedWord);
void InstallClickHook();
void ExitTerminal(Menu* menu);

// Layer.cpp
Tile* FindChild(const Tile* parent, const char* name);
bool LoadLayer(const Menu* menu, std::array<Tile*, hints::kRows>& lines);
bool FindArcade(const Menu* menu, ArcadeTiles& tiles);
void ShowGrid(const Menu* menu, bool visible);
void ShowLayer(const Menu* menu, Show show, bool on);
void DrawArcade(Takeover& takeover, const arcade::Frame& frame);
void MeasureGrid(const Menu* menu, Takeover& takeover, float width, float height);
void DrawScreen(const Menu* menu, const hints::Screen& screen);

// Input.cpp
unsigned ArcadeTick();
bool UsingPad();
void BeginInput(Takeover& game, arcade::Point centre, arcade::Bounds bounds, float height);
controls::Result PollInput(Menu* menu, Takeover& game);
lucky21::Action PollCards(Takeover& game);
void HideCursor(bool hide);

// Takeover.cpp
bool StartTakeover(Menu* menu, Show show);
void EndTakeover(Menu* menu);
bool RunTakeover(Menu* menu);

// Update.cpp
void Update();

} // namespace sth
