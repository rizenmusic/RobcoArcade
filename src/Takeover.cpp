#include "Runtime.h"
#include "SectorView.h"
#include "Lucky21View.h"
#include "HordeView.h"
#include "ArcadeIntro.h"

namespace sth {

// The running arcade game's frame.
arcade::Frame ArcadeFrame(const Takeover& takeover)
{
    const auto& pauseHint = takeover.arcadePad ? config.pausePadText : config.pauseKeyText;
    // Pong and Decrypt keep the field's proportions; fullscreen centres their court on the surface.
    const auto place = [&](arcade::Frame frame, float courtWidth, float courtHeight) {
        arcade::Shift(frame, std::floor((takeover.width - courtWidth) / 2), std::floor((takeover.height - courtHeight) / 2));
        return frame;
    };
    if (takeover.show == Show::Pong) {
        const auto& game = takeover.pong;
        const pong::Chrome chrome{takeover.tiles.fullscreen, pauseHint, (takeover.width - game.court.width) / 2};
        return place(pong::Draw(game, pong::View(game, config.pongWinText, config.pongLoseText, Random), chrome),
                     game.court.width, game.court.height);
    }
    if (takeover.show == Show::Decrypt) {
        const auto& game = takeover.decrypt;
        const decrypt::Chrome chrome{takeover.tiles.fullscreen, pauseHint, (takeover.width - game.court.width) / 2};
        return place(decrypt::View(game, config.decryptProgressText, config.decryptWinText, config.decryptLoseText, Random, chrome),
                     game.court.width, game.court.height);
    }
    if (takeover.show == Show::Lucky21) {
        return lucky21::View(takeover.lucky, takeover.width, takeover.height, config.cardWinText, config.cardLoseText,
                             takeover.tiles.fullscreen, pauseHint, config.luckyBreakText);
    }
    if (takeover.show == Show::SectorZero) {
        return sector::View(takeover.sectorZero, takeover.width, takeover.height,
                            config.sectorWinText, config.sectorLoseText, pauseHint);
    }
    if (takeover.show == Show::FeralHorde) {
        return horde::View(takeover.feralHorde, takeover.width, takeover.height,
                           config.hordeWinText, config.hordeLoseText, pauseHint, takeover.arcadePad);
    }
    if (takeover.show == Show::Helios) {
        const auto& game = takeover.heliosGame;
        return helios::View(game, takeover.width, takeover.height, config.heliosWinText, config.heliosLoseText,
                            takeover.arcadePad, takeover.tiles.fullscreen, pauseHint,
                            game.fixedCount ? WithNumber(config.heliosRepairText, game.fixedCount) : "");
    }
    if (takeover.show == Show::Bankshot) {
        return bankshot::View(takeover.bankshotGame, takeover.width, takeover.height, config.bankshotWinText, config.bankshotLoseText);
    }
    return {};
}

static void DrawIntro(Takeover& game)
{
    DrawArcade(game, intro::Frame(game.show, game.width, game.height, game.input.choice,
                                 GetTickCount() - game.start, game.arcadePad, game.skill,
                                 config.pongPoints, config.intro, config.pauseText, game.tiles.fullscreen,
                                 config.sectorBossStart != 0));
}

// Saves the field's lines and hands the screen to a show. False when the lines cannot be read.
bool StartTakeover(Menu* menu, Show show)
{
    auto& takeover = session.takeover;
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        Tile* tile = nullptr;
        if (!GridLine(menu, row, &tile)) return false;
        takeover.saved[row] = std::string(GetString(tile));
        if (!IsRowText(takeover.saved[row])) return false;
    }
    if (session.ghostEnd) Unhaunt(menu);
    const DWORD now = GetTickCount();
    std::array<Tile*, hints::kRows> lines{};
    takeover.layered = LoadLayer(menu, lines);
    // The arcade games are drawn only on our layer.
    if (IsArcade(show)) {
        if (!takeover.layered || !FindArcade(menu, takeover.tiles)) return false;
        takeover.width = GetFloat(takeover.tiles.root, kWidth);
        takeover.height = GetFloat(takeover.tiles.root, kHeight);
        if (!std::isfinite(takeover.width) || !std::isfinite(takeover.height) ||
            takeover.width < 120 || takeover.height < 80) return false;
    }
    if (takeover.layered) ShowLayer(menu, show, true);
    if (IsArcade(show) && takeover.tiles.fullscreen) {
        takeover.width = GetFloat(takeover.tiles.root, kWidth);
        takeover.height = GetFloat(takeover.tiles.root, kHeight);
    }
    takeover.show = show;
    takeover.winSubmitted = false;
    takeover.start = now;
    takeover.drawn = 0;
    if (show == Show::Matrix) {
        takeover.matrix = hints::StartMatrix(hints::ScreenOfLines(takeover.saved), Random);
    } else {
        takeover.glyphKnown = takeover.inkKnown = false;
        const int level = LockLevel(menu);
        takeover.skill = level < 0 ? 2 : (std::min)(level, 4);
        if (show == Show::SectorZero && config.sectorBossStart > 0)
            takeover.skill = config.sectorBossStart - 1;
        takeover.input = {};
        takeover.input.screen = controls::Screen::Intro;
        takeover.cancelOnB = false;
        takeover.arcadePad = UsingPad();
        DrawIntro(takeover);
    }
    CallThis<void>(kClearEntry, menu);
    return true;
}

// Only Play can create a round. Reading the rules costs no time or random rolls.
static void StartRound(Menu* menu, Takeover& takeover)
{
    const auto show = takeover.show;
    const DWORD now = GetTickCount();
    takeover.start = now;
    const int skill = takeover.skill;
    const float width = takeover.width, height = takeover.height;
    LogLines welcome;
    SpendArcadeToken(menu, show, welcome);
    MeasureGrid(menu, takeover, width, height);
    // Fullscreen Pong and Decrypt play on a court of the field's proportions (same balance).
    const auto field = takeover.tiles.fullscreen ? arcade::FitField(width, height) : arcade::Fitted{width, height, 0, 0};
    if (show == Show::Pong) {
        welcome.Say(WithNumber(config.pongStartText, config.pongPoints));
        takeover.pong = pong::Start(now, pong::CourtOf(field.width, field.height), pong::SkillFor(skill), config.pongPoints);
        const auto& court = takeover.pong.court;
        const float margin = court.wall + court.paddleHeight / 2;
        BeginInput(takeover, {court.youX, takeover.pong.you},
                   {0, margin, court.width, court.height - margin}, court.height);
    } else if (show == Show::Helios || show == Show::Bankshot) {
        const float sx = width / 665.f, sy = height / 476.f;
        if (show == Show::Helios) {
            welcome.Say(config.heliosStartText);
            auto& game = takeover.heliosGame;
            game = helios::Start(now, skill, static_cast<int>(ActorValue(kRepairActorValue)), Random);
            const auto start = game.Centre(game.inlet);
            BeginInput(takeover, start, {helios::left, helios::top, helios::left + helios::size - 1,
                                         helios::top + helios::size - 1}, height);
            game.feedback.Flush(now, config.arcadeVolume, PlayArcadeSound);
            if (game.fixedCount > 0) {
                welcome.Say(WithNumber(config.heliosRepairText, game.fixedCount));
            }
        } else {
            welcome.Say(config.bankshotStartText);
            auto& game = takeover.bankshotGame;
            const bankshot::Special stats{
                static_cast<int>(std::lround(ActorValue(kPerceptionActorValue))),
                static_cast<int>(std::lround(ActorValue(kIntelligenceActorValue))),
                static_cast<int>(std::lround(ActorValue(kLuckActorValue)))
            };
            game = bankshot::Start(now, skill, Random, nullptr, stats);
            BeginInput(takeover, {game.aim.x*sx, game.aim.y*sy},
                       {21*sx, 58*sy, 644*sx, 391*sy}, height);
            game.feedback.Flush(now, config.arcadeVolume, PlayArcadeSound);
            if (stats.perception >= 10) welcome.Say(config.bankshotPer10Text);
            else if (stats.perception >= 9) welcome.Say(config.bankshotPer9Text);
            if (stats.intelligence >= 9) welcome.Say(WithNumber(config.bankshotIntText, stats.intelligence));
            if (game.ExplosiveChance() > 0) {
                welcome.Say(WithNumber(WithNumber(config.bankshotLuckText, stats.luck), game.ExplosiveChance()));
            }
        }
    } else if (show == Show::Lucky21) {
        welcome.Say(config.cardStartText);
        auto& game = takeover.lucky;
        game = lucky21::Start(now, skill, static_cast<int>(std::lround(ActorValue(kLuckActorValue))), Random);
        game.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        BeginInput(takeover, {width / 2, 0}, {0, 0, width, 0}, height);
        welcome.Say(lucky21::Quip(game.level, lucky21::Line::Welcome));
    } else if (show == Show::SectorZero) {
        const bool bossOnly = config.sectorBossStart != 0;
        welcome.Say(bossOnly ? config.sectorBossText : config.sectorStartText);
        const auto boss = sector::PickBoss(config.forceSectorBoss, config.sectorBossWeights, Random);
        takeover.sectorZero = sector::Start(now, skill, boss, Random, bossOnly);
        const float margin = sector::kMargin * width / sector::kWidth;
        BeginInput(takeover, {width / 2, 0}, {margin, 0, width - margin, 0}, height);
        if (!bossOnly) takeover.sectorZero.feedback.Sound(arcade::sfx::wave);
        takeover.sectorZero.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
    } else if (show == Show::FeralHorde) {
        welcome.Say(takeover.arcadePad ? config.hordePadText : config.hordeStartText);
        const auto formId = TerminalFormId(menu);
        const int luck = static_cast<int>(std::lround(ActorValue(kLuckActorValue)));
        const horde::Special special{
            static_cast<int>(std::lround(ActorValue(kEnduranceActorValue))),
            static_cast<int>(std::lround(ActorValue(kAgilityActorValue))),
            static_cast<int>(std::lround(ActorValue(kIntelligenceActorValue)))
        };
        const std::uint32_t weaponSeed = config.hordeRandomWeapon
            ? (static_cast<std::uint32_t>(Random(0x7FFFFFFFu)) ^ static_cast<std::uint32_t>(now))
            : formId;
        takeover.feralHorde = horde::Start(now, skill, weaponSeed, luck, config.forceHordeWeapon, special);
        StopLoopSound(takeover.hordeLoop);
        takeover.hordeLoopForm = 0;
        takeover.hordeLastHitSfx = takeover.hordeLastDeathSfx = takeover.hordeLastTelegraphSfx = 0;
        takeover.hordeLastGeigerSfx = takeover.hordeLastShotSfx = takeover.hordeLastTurretSfx = 0;
        PlayFormSound(horde::sfx::kSlotPull, 0.72f * config.arcadeVolume);
        const float sx = width / horde::kWidth, sy = height / horde::kHeight;
        BeginInput(takeover, {(horde::kWidth / 2.0f + 100.0f) * sx, ((horde::kHudY + horde::kHeight) * 0.5f) * sy},
                   {8.0f * sx, (horde::kHudY + 8.0f) * sy, (horde::kWidth - 8.0f) * sx, (horde::kHeight - 8.0f) * sy},
                   height);
    } else {
        welcome.Say(config.decryptStartText);
        const auto court = decrypt::CourtOf(field.width, field.height, static_cast<float>(hints::kRowsPerColumn),
                                            takeover.glyphWidth);
        takeover.decrypt = decrypt::Start(now, court, decrypt::SkillFor(skill));
        takeover.decrypt.feedback.Sound(arcade::sfx::decrypt);
        takeover.decrypt.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        const float r = court.Radius();
        BeginInput(takeover, {takeover.decrypt.coreX, takeover.decrypt.coreY},
                   {r, court.Top() + r, court.width - r, court.height - r}, court.height);
    }
    welcome.Send(menu);
    DrawArcade(takeover, ArcadeFrame(takeover));
}

// Hides our layer and shows the field again (or puts its lines back as they were, when the show
// drew over them) and lets the entry follow the cursor again.
void EndTakeover(Menu* menu)
{
    auto& takeover = session.takeover;
    if (takeover.show == Show::None) return;
    StopLoopSound(takeover.hordeLoop);
    takeover.hordeLoopForm = 0;
    const auto show = takeover.show;
    if (IsArcade(show)) HideCursor(false);
    takeover.show = Show::None;
    takeover.winSubmitted = false;
    if (takeover.layered) {
        ShowLayer(menu, show, false);
        takeover.tiles = {};
    } else {
        for (std::size_t row = 0; row < hints::kRows; ++row) {
            Tile* tile = nullptr;
            if (!GridLine(menu, row, &tile) || takeover.saved[row].empty()) continue;
            CallThis<void>(kTileSetString, tile, static_cast<unsigned>(kString), takeover.saved[row].c_str(), true);
        }
        reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
    }
    CallThis<void>(kClearEntry, menu);
    Write(menu, kSuppressEntryOffset, false);
    RefreshEntry(menu);
}

// The arcade game is won: the terminal types its password and the stock click lets the player in,
// with its own log, sound, reward and unlock. Without a readable password every dud goes instead.
void WinTerminal(Menu* menu)
{
    if (session.password.empty()) {
        LogLines log;
        RemoveDuds(menu, static_cast<int>(hints::kSlots), log);
        log.Send(menu);
        return;
    }
    Tile* row = nullptr;
    if (!GridLine(menu, 0, &row)) return;
    CallThis<void>(kTextAssign, At(menu, kEntryTextOffset), session.password.c_str());
    // With a gamepad the stock click takes the tile under the gamepad cursor instead.
    const auto over = Read<Tile*>(menu, kOverTileOffset);
    Write<Tile*>(menu, kOverTileOffset, row);
    stockDoClick(menu, -1, row);
    Write<Tile*>(menu, kOverTileOffset, over);
    if (Read<unsigned>(menu, kStageOffset) == kStageFinished) PayBonus(menu, false);
}

// One frame of the show on screen. False once it is over and the field is back.
bool RunTakeover(Menu* menu)
{
    auto& takeover = session.takeover;
    // The entry stays clear: the stock hover would show the words that lie under the show.
    Write(menu, kSuppressEntryOffset, true);
    if (takeover.show == Show::Matrix) {
        const DWORD now = GetTickCount();
        const auto elapsed = now - takeover.start;
        if (elapsed >= hints::MatrixEnd(takeover.matrix)) {
            const bool quit = takeover.matrix.quit;
            EndTakeover(menu);
            LogLines log;
            if (!quit && !config.matrixText.empty()) log.Say(config.matrixText);
            log.Send(menu);
            return false;
        }
        // The rain moves at 20 steps a second (40 in a quick wash); the colours are kept up every frame.
        if (now - takeover.drawn >= (takeover.matrix.quit ? 25u : 50u)) {
            takeover.screen = hints::MatrixFrame(takeover.matrix, elapsed, Random);
            takeover.drawn = now;
        }
        DrawScreen(menu, takeover.screen);
        return true;
    }
    switch (PollInput(menu, takeover)) {
    case controls::Result::Wait: return true;
    case controls::Result::Menu:
        if (takeover.input.screen == controls::Screen::Intro) DrawIntro(takeover);
        else DrawArcade(takeover, controls::MenuFrame(takeover.width, takeover.height, takeover.input.choice, config.pauseText));
        return true;
    case controls::Result::Start:
        StartRound(menu, takeover);
        return true;
    case controls::Result::Resume:
        DrawArcade(takeover, ArcadeFrame(takeover));
        return true;
    case controls::Result::Words:
        EndTakeover(menu);
        return false;
    case controls::Result::Exit:
        EndTakeover(menu);
        ExitTerminal(menu);
        return true;
    case controls::Result::Play: break;
    }
    const auto now = takeover.clock.now;
    const auto aim = takeover.pointer.aim;
    LogLines log;
    bool won = false;
    bool finished = false;
    if (takeover.show == Show::Pong) {
        auto& game = takeover.pong;
        const auto event = pong::Step(game, now, aim.y, Random);
        game.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        if (event == pong::Event::PointYou || event == pong::Event::PointCpu || event == pong::Event::Over) {
            log.Say(WithNumber(WithNumber(config.pongScoreText, game.scoreYou), game.scoreCpu));
        }
        finished = pong::Finished(game);
        won = game.winner == 1;
    } else if (takeover.show == Show::Helios || takeover.show == Show::Bankshot) {
        const auto p = takeover.show == Show::Helios ? aim :
            arcade::Point{aim.x * 665.f / takeover.width, aim.y * 476.f / takeover.height};
        const bool confirm = (takeover.input.pressed & (controls::Mouse | controls::Accept)) != 0;
        const auto run = [&](auto& game) {
            Step(game, now, p, confirm, Random);
            game.feedback.Flush(now, config.arcadeVolume, PlayArcadeSound);
            won = game.winner == 1;
            finished = game.winner && now - game.since >= (won ? 3000u : 1800u);
        };
        if (takeover.show == Show::Helios) run(takeover.heliosGame);
        else run(takeover.bankshotGame);
    } else if (takeover.show == Show::Lucky21) {
        auto& game = takeover.lucky;
        const auto line = lucky21::Step(game, now, PollCards(takeover), Random);
        game.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        if (line != lucky21::Line::None) log.Say(lucky21::Quip(game.level, line));
        if (line == lucky21::Line::Scan && game.freeScan) log.Say(config.luckyBreakText);
        finished = lucky21::Finished(game);
        won = game.winner == 1;
    } else if (takeover.show == Show::SectorZero) {
        auto& game = takeover.sectorZero;
        const auto event = takeover.arcadePad
            ? sector::Step(game, now, aim.x * sector::kWidth / takeover.width, Random)
            : sector::StepMouse(game, now, takeover.sectorMouseDx, Random);
        if (!takeover.arcadePad) takeover.pointer.aim.x = game.ship * takeover.width / sector::kWidth;
        if (event.boss) log.Say(config.sectorBossText);
        game.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        finished = sector::Finished(game);
        won = game.winner == 1;
    } else if (takeover.show == Show::FeralHorde) {
        auto& game = takeover.feralHorde;
        const horde::Point aimPt{aim.x * horde::kWidth / takeover.width, aim.y * horde::kHeight / takeover.height};
        const horde::Point prevAim = game.aim;
        const unsigned pressed = takeover.input.pressed;
        horde::Events event{};
        if (game.perkConfirming) {
            event = horde::Step(game, now, {}, aimPt, Random, false);
        } else if (game.perkPicker && !game.winner) {
            event = horde::Step(game, now, {}, aimPt, Random, false);
            const int cardCount = std::clamp(game.perkChoiceCount, 3, horde::kMaxPerkChoices);
            const bool mouseMoved = !takeover.arcadePad &&
                (std::fabs(aimPt.x - prevAim.x) > 0.5f || std::fabs(aimPt.y - prevAim.y) > 0.5f);
            const int hover = !takeover.arcadePad
                ? horde::PerkCardAt(aimPt, cardCount, game.perkLift, game.now - game.perkOpenedAt) : -1;
            if (mouseMoved && hover >= 0) game.perkSelected = hover;
            if (pressed & controls::PerkLeft) game.perkSelected = (game.perkSelected + cardCount - 1) % cardCount;
            if (pressed & controls::PerkRight) game.perkSelected = (game.perkSelected + 1) % cardCount;
            int chosen = -1;
            for (int i = 0; i < cardCount; ++i) {
                if (pressed & (controls::First << i)) { chosen = i; break; }
            }
            if (chosen < 0 && (pressed & controls::Mouse) && hover >= 0) chosen = hover;
            if (chosen < 0 && (pressed & controls::Accept)) chosen = game.perkSelected;
            if (chosen >= 0) horde::ConfirmPerk(game, chosen);
        } else {
            const bool dashPressed = (pressed & controls::Dash) != 0;
            event = horde::Step(game, now, takeover.input.move, aimPt, Random, dashPressed);
        }
        const auto& spec = horde::SpecOf(game.weapon);
        const unsigned elapsed = game.now - game.start;
        const float av = config.arcadeVolume;
        if (event.lock) {
            log.Say(spec.name);
            const bool jackpot = game.weapon == horde::Weapon::FatMan ||
                                 game.weapon == horde::Weapon::AntiMateriel ||
                                 game.weapon == horde::Weapon::TeslaBeaton ||
                                 game.weapon == horde::Weapon::GatlingLaser;
            PlayFormSound(jackpot ? horde::sfx::kSlotJackpot : horde::sfx::kSlotWin, 0.78f * av);
        }
        if (event.weaponChanged) {
            log.Say(spec.name);
        }
        if (event.levelUp) {
            PlayFormSound(horde::sfx::kSlotWin, 0.72f * av);
        }
        if (event.perkPicked) {
            PlayFormSound(horde::sfx::kWeaponUp, 0.72f * av);
        }
        if (event.dash) {
            PlayFormSound(horde::sfx::kJet, 0.56f * av);
        }
        if (event.edeShot) {
            PlayFormSound(horde::sfx::kLaserRifle, 0.28f * av);
        }
        if (event.booneShot) {
            PlayFormSound(horde::sfx::kSniperRifle, 0.52f * av);
        }
        if (event.teslaCoil) {
            PlayFormSound(horde::sfx::kTeslaBeaton, 0.36f * av);
        }
        if (event.victorShot) {
            PlayFormSound(horde::sfx::kLaserRifle, 0.34f * av);
        }
        if (event.victorDown) {
            PlayFormSound(horde::sfx::kExploEmp, 0.32f * av);
        }
        if (event.boomerBlast) {
            PlayFormSound(horde::sfx::kExploFrag, 0.34f * av);
        }
        if (event.mineBlast) {
            PlayFormSound(horde::sfx::kExploFrag, 0.32f * av);
        }
        if (event.empBlast) {
            PlayFormSound(horde::sfx::kExploEmp, 0.34f * av);
        }
        if (event.regenHeal) {
            PlayFormSound(horde::sfx::kStimpak, 0.55f * av);
        }
        if (event.dashHit) {
            PlayFormSound(horde::sfx::kExploPulse, 0.28f * av);
        }

        // Looping weapon audio (Minigun / Flamer / Gatling Laser) while combat is active.
        const bool inCombat = !game.winner && !game.perkPicker && elapsed >= horde::kSlotMs;
        if (inCombat && spec.loopSound && av > 0.0f) {
            if (takeover.hordeLoopForm != spec.soundForm || !takeover.hordeLoop.Valid()) {
                const float loopVol = game.weapon == horde::Weapon::GatlingLaser ? 0.24f
                                    : game.weapon == horde::Weapon::Minigun ? 0.34f : 0.42f;
                StartLoopSound(takeover.hordeLoop, spec.soundForm, loopVol * av);
                takeover.hordeLoopForm = spec.soundForm;
            }
        } else if (takeover.hordeLoop.Valid()) {
            StopLoopSound(takeover.hordeLoop);
            takeover.hordeLoopForm = 0;
        }

        // One-shot weapon fire sound (throttled lightly for rapid-fire SMG).
        if (event.shot && !spec.loopSound && (now - takeover.hordeLastShotSfx >= 65u)) {
            takeover.hordeLastShotSfx = now;
            float vol = 0.55f;
            if (game.weapon == horde::Weapon::FatMan) vol = 0.38f;
            else if (game.weapon == horde::Weapon::MissileLauncher) vol = 0.48f;
            else if (game.weapon == horde::Weapon::GrenadeRifle) vol = 0.48f;
            else if (game.weapon == horde::Weapon::TeslaBeaton) vol = 0.48f;
            else if (game.weapon == horde::Weapon::AntiMateriel) vol = 0.55f;
            else if (game.weapon == horde::Weapon::Plasma) vol = 0.32f;
            else if (game.weapon == horde::Weapon::Smg) vol = 0.42f;
            PlayFormSound(spec.soundForm, vol * av);
        }
        if (event.turretShot && (now - takeover.hordeLastTurretSfx >= 160u)) {
            takeover.hordeLastTurretSfx = now;
            PlayFormSound(horde::sfx::kSmg9mm, 0.28f * av);
        }

        // Arcade hit tick (rate-limited so 50 hits never stack) + authentic ghoul death & telegraph cues.
        if (event.hitGhoul && (now - takeover.hordeLastHitSfx >= 80u)) {
            takeover.hordeLastHitSfx = now;
            PlaySound(menu, kSoundCharScroll);
        }
        if (event.kill && (now - takeover.hordeLastDeathSfx >= 210u)) {
            takeover.hordeLastDeathSfx = now;
            PlayFormSound(horde::sfx::kGhoulDeath, 0.48f * av);
        }
        if (event.telegraph && (now - takeover.hordeLastTelegraphSfx >= 380u)) {
            takeover.hordeLastTelegraphSfx = now;
            PlayFormSound(horde::sfx::kGhoulAttack, 0.44f * av);
        }
        if (event.geiger && (now - takeover.hordeLastGeigerSfx >= 270u)) {
            takeover.hordeLastGeigerSfx = now;
            constexpr std::uint32_t kGeigers[3] = {horde::sfx::kGeigerA, horde::sfx::kGeigerB, horde::sfx::kGeigerC};
            PlayFormSound(kGeigers[Random(3)], 0.50f * av);
        }

        // Explosions (kept well below clipping; plasma rifle hits use crisp impact instead of 5s grenade boom).
        if (event.nukeBlast) PlayFormSound(horde::sfx::kExploNuke, 0.26f * av);
        if (event.missileBlast) PlayFormSound(horde::sfx::kExploFrag, 0.30f * av);
        if (event.fragBlast) PlayFormSound(horde::sfx::kExploFrag, 0.25f * av);
        if (event.teslaBlast) PlayFormSound(horde::sfx::kExploEmp, 0.28f * av);
        if (event.plasmaBlast) PlayFormSound(horde::sfx::kPlasmaImpact, 0.48f * av);
        if (event.pulseBlast) PlayFormSound(horde::sfx::kExploEmp, 0.30f * av);
        if (event.reaverBlast) PlayFormSound(horde::sfx::kExploPlasma, 0.24f * av);
        if (event.volatileBlast) {
            PlayFormSound(horde::sfx::kGhoulRadiate, 0.26f * av);
            PlayFormSound(horde::sfx::kExploFrag, 0.24f * av);
        }

        // Pickups.
        if (event.pickup) {
            switch (event.pickupKind) {
            case horde::PickupKind::Stimpak:    PlayFormSound(horde::sfx::kStimpak, 0.70f * av); break;
            case horde::PickupKind::Turbo:
            case horde::PickupKind::Psycho:     PlayFormSound(horde::sfx::kJet, 0.68f * av); break;
            case horde::PickupKind::Cryo:       PlayFormSound(horde::sfx::kExploPulse, 0.50f * av); break;
            case horde::PickupKind::WeaponDrop: PlayFormSound(horde::sfx::kWeaponUp, 0.78f * av); break;
            case horde::PickupKind::Turret:     PlayFormSound(horde::sfx::kTurretPlace, 0.72f * av); break;
            case horde::PickupKind::StealthBoy: PlayFormSound(horde::sfx::kStealthOn, 0.70f * av); break;
            case horde::PickupKind::Quantum:    PlayFormSound(horde::sfx::kQuantumOn, 0.72f * av); break;
            case horde::PickupKind::Pulse:      break;  // Covered by event.pulseBlast.
            }
        }

        if (event.shieldBreak) PlayFormSound(horde::sfx::kExploPulse, 0.45f * av);
        if (event.hit || (event.over && game.winner == 2)) PlaySound(menu, kSoundPassBad);
        else if (event.over && game.winner == 1) PlaySound(menu, kSoundCharEnter);
        finished = horde::Finished(game);
        won = game.winner == 1;
    } else {
        auto& game = takeover.decrypt;
        const auto event = decrypt::Step(game, now, aim.x, aim.y, Random);
        game.feedback.Flush(now, config.arcadeVolume, PlayFormSound);
        if (event == decrypt::Event::Hit || (event == decrypt::Event::Over && game.winner == 2)) {
            log.Say(WithNumber(config.decryptHitText, game.shields));
        }
        finished = decrypt::Finished(game);
        won = game.winner == 1;
    }
    log.Send(menu);
    // Submit once at the start of the victory animation. The engine spends three
    // seconds in HMS_FINISHED before switching menus. Keep the board hidden throughout.
    if ((won && !takeover.winSubmitted) || (finished && !won)) {
        const auto show = takeover.show;
        LogLines end;
        if (show == Show::Pong) end.Say(won ? config.pongWinText : config.pongLoseText);
        else if (show == Show::Lucky21) end.Say(won ? config.cardWinText : config.cardLoseText);
        else if (show == Show::SectorZero) end.Say(won ? config.sectorWinText : config.sectorLoseText);
        else if (show == Show::Helios) end.Say(won ? config.heliosWinText : config.heliosLoseText);
        else if (show == Show::Bankshot) end.Say(won ? config.bankshotWinText : config.bankshotLoseText);
        else if (show == Show::FeralHorde) end.Say(won ? config.hordeWinText : config.hordeLoseText);
        else end.Say(won ? config.decryptWinText : config.decryptLoseText);
        end.Send(menu);
        if (won) {
            takeover.winSubmitted = true;
            WinTerminal(menu);
        }
    }
    // Losing or failing to open the terminal (e.g. an unreadable password) returns
    // control to the original board after the result banner.
    if (finished && Read<unsigned>(menu, kStageOffset) != kStageFinished) {
        EndTakeover(menu);
        return false;
    }
    DrawArcade(takeover, ArcadeFrame(takeover));
    return true;
}

} // namespace sth
