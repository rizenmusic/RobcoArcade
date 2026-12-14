#pragma once

#include "HordeView.h"
#include "SectorState.h"

#include <cassert>
#include <random>

inline void TestFeralHorde()
{
    using namespace horde;

    // Measure the corners of every rotated stroke. A card must fit even
    // while animated and leave the neighbouring icon slots untouched.
    for (std::size_t i=0; i<kPerkCount; ++i) {
        const auto perk=static_cast<Perk>(i);
        std::size_t strokeCount=0;
        for (unsigned age : {0u,450u,1350u,2800u}) for (bool selected : {false,true}) {
            arcade::Frame icon{};
            constexpr float scale=.72f;
            constexpr int slot=3;
            perks::Icon(icon,slot,perk,796,305,scale,selected,age);
            std::size_t strokes=0;
            float left=100, right=-100;
            for (std::size_t j=0;j<icon.beams.size();++j) {
                const auto& b=icon.beams[j];
                if (!b.on) continue;
                assert(j/perks::iconBeams==slot && b.length>0 && b.thick>=2);
                assert(!b.rgb || (selected && b.rgb==perks::gold));
                assert(b.alpha==1.f && b.white<0.f && b.white>-.5f);
                const float c=std::abs(std::cos(b.angle)), s=std::abs(std::sin(b.angle));
                const float dx=(b.length*c + b.thick*s)/2, dy=(b.length*s + b.thick*c)/2;
                assert(std::abs(b.x-796)+dx<49*scale && std::abs(b.y-305)+dy<45*scale);
                left=(std::min)(left,b.x-796-dx);
                right=(std::max)(right,b.x-796+dx);
                ++strokes;
            }
            assert(strokes && (!strokeCount || strokes==strokeCount));
            strokeCount=strokes;
            if (perk==Perk::Victor || perk==Perk::Mk2Os || perk==Perk::CryoAura ||
                perk==Perk::Spotter || perk==Perk::ForceField || perk==Perk::EdeMyLove)
                assert(std::abs(left+right)<.01f);
        }
    }
    {
        auto g=Start(0,4,1,10,1);
        g.now=4000;
        g.perkChoiceCount=4;
        g.shakeUntil=5000;
        g.shakeMag=7;
        for (auto& gh:g.ghouls) gh.alive=true;
        auto random=[](std::size_t){return std::size_t{0};};
        Events event{};
        OpenPerkPicker(g,event,random);
        g.perkChoices={Perk::RadChild,Perk::Ghoulish,Perk::BloodyMess,Perk::Toughness};
        assert(!ConfirmPerk(g,3));
        g.perkSelected=2;
        Step(g,4055,{},{},random);
        assert(g.perkLift[0]==.5f && g.perkLift[2]==.5f);
        for (int i=0;i<4;++i) {
            const auto c=CardLayout(i,4,g.perkLift[i],55);
            assert(PerkCardAt({c.x,c.y-c.h/2-12},4,g.perkLift,55)==i);
            assert(PerkCardAt({c.x,c.y+c.h/2+1},4,g.perkLift,55)==-1);
        }
        Step(g,4250,{},{},random);
        assert(g.perkLift[2]==1 && g.perkLift[0]==0);
        assert(!ConfirmPerk(g,4) && ConfirmPerk(g,3) && !ConfirmPerk(g,0));
        const auto ack=View(g,920,630,"W","L");
        assert(!ack.shakeX && !ack.shakeY && !ack.boxes.back().on && !ack.beams.back().on);
        assert(ack.front[12].text=="PERK ACQUIRED" && !ack.back[6].on && ack.back[7].on);
        const auto before=Step(g,4250+kConfirmMs-1,{},{},random);
        assert(g.perkPicker && !before.perkPicked && !HasPerk(g,Perk::Toughness));
        const auto picked=Step(g,4250+kConfirmMs,{},{},random);
        assert(!g.perkPicker && !g.perkConfirming && picked.perkPicked && HasPerk(g,Perk::Toughness));
        assert(g.now-g.start==4000 && !HasPerk(g,Perk::BloodyMess));
    }

    // Fit the longest readouts and every perk, including four-card layouts.
    for (float width : {665.f, 920.f, 1200.f}) {
        const float sx = width / kWidth;
        const float height = width < kWidth ? 476.f : kHeight;
        auto g = Start(0,4,1,10,1);
        g.now = 4000;
        g.locked = true;
        g.maxHp = g.hp = 6;
        g.shield = 1;
        g.kills = 999;
        g.perkLevel = 4;
        g.wavesSpawned = g.skill.waveCount-1;
        Events event{};
        auto random=[](std::size_t){return std::size_t{0};};
        StartNextWave(g,g.now,event,random);
        g.wavePending = 0;
        const auto hud = View(g,width,height,"W","L","[BACK] PAUSE",true);
        assert(hud.front[0].text=="Clear: 0 left" && hud.front[1].text=="Kills 999  Lv4");
        assert(hud.front[2].text=="Final Wave // Encirclement!");
        float right = 0.f;
        for (int i=0;i<4;++i) {
            const auto& s = hud.front[i];
            assert(s.on && s.fit.width>0 && s.x-s.fit.width/2>right);
            assert(s.y-s.fit.height/2>0 && s.y+s.fit.height/2<kHudY*height/kHeight);
            right = s.x+s.fit.width/2;
        }
        assert(hud.front[2].text==g.bannerText && right<hud.boxes[0].x-hud.boxes[0].width/2);
        g.perkPicker = true;
        for (int n : {3,4}) for (std::size_t j=0; j<kPerkCount; j+=n) {
            g.perkChoiceCount = n;
            for (int i=0;i<n;++i) g.perkChoices[i]=static_cast<Perk>((j+i)%kPerkCount);
            const auto f = View(g,width,height,"W","L");
            for (int i=0;i<3*n;++i) {
                const auto& s = f.front[i];
                const float card = (n==4 ? 212.f : 266.f)*sx;
                assert(s.on && s.font==3 && s.fit.width>0 && s.fit.width<=card-20*sx);
                assert(s.fit.height>0 && s.fit.height<=28 && s.fit.Scale(100,10)<=1);
                const float scale = s.fit.Scale(320,31);
                assert(scale>0 && 320*scale<=s.fit.width+.01f && 31*scale<=s.fit.height+.01f);
                if (i%3) assert(s.fit.height<f.front[i-i%3].fit.height);
            }
        }
    }

    // 1. Deterministic weapon roll: same (formId, luck) always gives the exact same weapon;
    // changing luck can reroll; higher luck skews strongly toward heavier weapons.
    {
        int diffOnLuckChange = 0;
        int lowLuckHeavy = 0;
        int highLuckHeavy = 0;
        for (std::uint32_t formId = 1; formId <= 300; ++formId) {
            const auto w1 = RollWeapon(formId, 3);
            assert(w1 == RollWeapon(formId, 3));
            const auto w2 = RollWeapon(formId, 9);
            assert(w2 == RollWeapon(formId, 9));
            if (w1 != w2) ++diffOnLuckChange;
            if (static_cast<std::size_t>(w1) >= static_cast<std::size_t>(Weapon::Plasma)) ++lowLuckHeavy;
            if (static_cast<std::size_t>(w2) >= static_cast<std::size_t>(Weapon::Plasma)) ++highLuckHeavy;
            // Forced weapon override always wins.
            for (int forced = 1; forced <= static_cast<int>(kWeaponCount); ++forced) {
                assert(RollWeapon(formId, 1, forced) == static_cast<Weapon>(forced - 1));
            }
        }
        assert(diffOnLuckChange > 180);
        assert(highLuckHeavy > lowLuckHeavy * 4);
    }

    // 2. Sector Zero weighted boss selection: weight 0 disables a boss; single weight forces it.
    {
        std::mt19937 rng(777);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        for (int i = 0; i < 60; ++i) {
            assert(sector::PickBoss(0, sector::BossWeights{0, 0, 1, 0, 0, 0}, rand) == sector::Boss::Coil);
            const auto b = sector::PickBoss(0, sector::BossWeights{1, 0, 0, 0, 1, 0}, rand);
            assert(b == sector::Boss::Sentry || b == sector::Boss::Glitch);
        }
    }

    // 3. Slot machine lock, WASD movement, combat, victory transition, and defeat.
    {
        std::mt19937 rng(42);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        auto g = Start(1000, 0, 0x1234u, 10, static_cast<int>(Weapon::Minigun) + 1);
        assert(g.weapon == Weapon::Minigun);
        assert(!g.locked);

        // Spin intro -> lock at kSlotSpinMs.
        bool sawLock = false;
        for (unsigned t = 1000; t <= 1000 + kSlotMs; t += 20) {
            const auto ev = Step(g, t, {1.0f, 0.0f}, {600.0f, 335.0f}, rand);
            if (ev.lock) sawLock = true;
            const auto frame = View(g, 920.0f, 630.0f, "HORDE CLEARED", "OVERRUN");
            if (t < 1000 + kSlotMs) assert(frame.labels[0].on);
        }
        assert(sawLock && g.locked);
        const float startX = g.player.x;

        // WASD movement moves the player right and stays clamped to arena.
        Step(g, g.now + 200, {1.0f, 0.0f}, {600.0f, 335.0f}, rand);
        assert(g.player.x > startX + 20.0f);

        // Aim at nearest alive ghoul and kite until all waves + last ghoul are cleared.
        for (int step = 0; step < 5000 && !g.winner; ++step) {
            Point target{kWidth / 2.0f + 100.0f, 335.0f};
            float best = 1e9f;
            Point move{0.0f, 0.0f};
            for (const auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float d = std::hypot(gh.x - g.player.x, gh.y - g.player.y);
                if (d < best) {
                    best = d;
                    target = {gh.x, gh.y};
                    if (d < 150.0f) {
                        move = {g.player.x - gh.x, g.player.y - gh.y};
                    }
                }
            }
            Step(g, g.now + 16, move, target, rand);
            if (g.perkPicker) {
                Events pev{};
                assert(PickPerk(g, 0, pev, rand));
                assert(pev.perkPicked && !g.perkPicker);
            }
        }
        assert(g.winner == 1);
        assert(g.perkLevel >= 1 && g.perkLevel <= kMaxPerkLevel);
        assert(g.wavesSpawned == g.skill.waveCount && g.wavePending == 0 && ActiveGhoulCount(g) == 0);
        const auto winEarly = View(g, 920.0f, 630.0f, "HORDE CLEARED", "OVERRUN");
        assert(winEarly.labels[0].on && winEarly.labels[0].text == "HORDE CLEARED");
        assert(winEarly.front[0].on && winEarly.front[0].text == "CONNECTING...");
        g.now = g.overAt + 2400;
        const auto winLate = View(g, 920.0f, 630.0f, "HORDE CLEARED", "OVERRUN");
        assert(winLate.front[0].on && winLate.front[0].text == "ACCESS GRANTED");
        assert(Finished(g));
    }

    // 4. Shared DrawConnectTransition on Pong, Decrypt, Sector Zero.
    {
        arcade::Frame frame{};
        arcade::Painter painter{frame};
        arcade::DrawConnectTransition(painter, 665.0f, 476.0f, 1000, "YOU WIN.");
        assert(frame.labels[0].on && frame.labels[0].text == "YOU WIN.");
        assert(frame.front[0].on && frame.front[0].text == "CONNECTING...");
        assert(painter.boxes == 22);
    }

    // 5. Sniper Rifle (pierces 2 ghouls -> hits 3, long sight line) and Anti-Materiel Rifle
    //    (pierces ALL ghouls, wider slug hits slightly offset ghouls, slower cadence).
    {
        std::mt19937 rng(101);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };

        auto placeFeral = [](Game& g, std::size_t idx, float x, float y, int hp) {
            Ghoul gh{};
            gh.alive = true;
            gh.kind = GhoulKind::Feral;
            gh.x = x;
            gh.y = y;
            gh.hp = gh.maxHp = hp;
            gh.speed = 0.0f;
            gh.radius = 12.0f;
            g.ghouls[idx] = gh;
        };

        // Sniper: 4 ghouls lined up -> bullet pierces 2 and stops on the 3rd (4th untouched).
        auto gs = Start(1000, 0, 1u, 5, static_cast<int>(Weapon::Sniper) + 1);
        gs.locked = true;
        gs.now = 1000 + kSlotMs;
        gs.nextSpawn = 999999;
        gs.nextWaveAt = 999999;
        gs.nextShot = kSlotMs;
        gs.player = {120.0f, 240.0f};
        placeFeral(gs, 0, 210.0f, 240.0f, 5);
        placeFeral(gs, 1, 260.0f, 240.0f, 5);
        placeFeral(gs, 2, 310.0f, 240.0f, 5);
        placeFeral(gs, 3, 360.0f, 240.0f, 5);
        const auto sFrame = View(gs, 665.0f, 476.0f, "WIN", "LOSE");
        assert(sFrame.beams[8].on);  // Corner markers (8) + sniper sight line beam.
        for (int i = 0; i < 45; ++i) Step(gs, gs.now + 8, {0.0f, 0.0f}, {500.0f, 240.0f}, rand);
        assert(gs.ghouls[0].hp < 5 && gs.ghouls[1].hp < 5 && gs.ghouls[2].hp < 5);
        assert(gs.ghouls[3].hp == 5);  // 4th ghoul behind 3rd was not hit.

        // Blood droplets spawned behind hit ghouls and moving rightward (+x).
        int activeBlood = 0;
        for (const auto& d : gs.blood) if (d.on && d.vx > 0.0f) ++activeBlood;
        assert(activeBlood >= 6);

        // Anti-Materiel: pierces ALL 5 ghouls including one offset laterally by 20px, slower than Sniper.
        assert(SpecOf(Weapon::AntiMateriel).fireMs > SpecOf(Weapon::Sniper).fireMs * 2);
        auto ga = Start(1000, 0, 1u, 5, static_cast<int>(Weapon::AntiMateriel) + 1);
        ga.locked = true;
        ga.now = 1000 + kSlotMs;
        ga.nextSpawn = 999999;
        ga.nextWaveAt = 999999;
        ga.nextShot = kSlotMs;
        ga.player = {120.0f, 240.0f};
        for (std::size_t i = 0; i < 5; ++i) {
            placeFeral(ga, i, 200.0f + static_cast<float>(i) * 45.0f, 240.0f + (i == 2 ? 20.0f : 0.0f), 10);
        }
        for (int i = 0; i < 50; ++i) Step(ga, ga.now + 8, {0.0f, 0.0f}, {550.0f, 240.0f}, rand);
        for (std::size_t i = 0; i < 5; ++i) assert(ga.ghouls[i].hp <= 4);
    }

    // 6. New enemies: Glowing slow aura + Geiger, Gargantua 2 HP damage & Quantum shield absorb,
    //    Leaper straight-line lunge, Volatile explosion, Reaver bomb throw & detonation.
    {
        std::mt19937 rng(202);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };

        auto g = Start(1000, 2, 1u, 5, static_cast<int>(Weapon::Pistol) + 1);
        g.locked = true;
        g.now = 1000 + kSlotMs;
        g.nextSpawn = 999999;
        g.nextWaveAt = 999999;
        g.nextShot = 999999;
        g.player = {300.0f, 250.0f};

        // Glowing One slows player and triggers Geiger event.
        Ghoul gl{};
        gl.alive = true;
        gl.kind = GhoulKind::Glowing;
        gl.x = 340.0f;
        gl.y = 250.0f;
        gl.hp = gl.maxHp = 3;
        gl.speed = 0.0f;
        gl.radius = 13.5f;
        g.ghouls[0] = gl;
        const auto evRad = Step(g, g.now + 100, {-1.0f, 0.0f}, {500.0f, 250.0f}, rand);
        assert(evRad.geiger && g.radSlowed);
        assert(g.player.x > 300.0f - kPlayerSpeed * 0.1f * 0.8f);  // Slower than normal speed.

        // Gargantua deals 2 HP; Quantum shield absorbs first hit cleanly.
        g.ghouls = {};
        g.player = {300.0f, 250.0f};
        g.hp = kMaxHp;
        g.shield = 1;
        Ghoul gar{};
        gar.alive = true;
        gar.kind = GhoulKind::Gargantua;
        gar.x = 315.0f;
        gar.y = 250.0f;
        gar.hp = gar.maxHp = 9;
        gar.contactDamage = 2;
        gar.speed = 40.0f;
        gar.radius = 21.5f;
        g.ghouls[0] = gar;
        const auto evShield = Step(g, g.now + 16, {0.0f, 0.0f}, {500.0f, 250.0f}, rand);
        assert(evShield.shieldBreak && g.shield == 0 && g.hp == kMaxHp);

        g.safeUntil = 0;
        g.ghouls[0].x = 315.0f;
        g.ghouls[0].y = 250.0f;
        const auto evGar = Step(g, g.now + 16, {0.0f, 0.0f}, {500.0f, 250.0f}, rand);
        assert(evGar.hit && g.hp == kMaxHp - 2);

        // Volatile ghoul primes and explodes, damaging nearby feral ghoul too.
        g.ghouls = {};
        g.safeUntil = 999999;
        g.player = {300.0f, 250.0f};
        Ghoul vol{};
        vol.alive = true;
        vol.kind = GhoulKind::Volatile;
        vol.x = 340.0f;
        vol.y = 250.0f;
        vol.hp = vol.maxHp = 2;
        vol.speed = 60.0f;
        vol.radius = 13.5f;
        Ghoul bystander{};
        bystander.alive = true;
        bystander.kind = GhoulKind::Feral;
        bystander.x = 370.0f;
        bystander.y = 250.0f;
        bystander.hp = bystander.maxHp = 2;
        bystander.speed = 0.0f;
        bystander.radius = 12.0f;
        g.ghouls[0] = vol;
        g.ghouls[1] = bystander;
        bool sawVolatileBlast = false;
        for (int i = 0; i < 60; ++i) {
            const auto ev = Step(g, g.now + 20, {0.0f, 0.0f}, {500.0f, 250.0f}, rand);
            if (ev.volatileBlast) sawVolatileBlast = true;
        }
        assert(sawVolatileBlast && !g.ghouls[0].alive && !g.ghouls[1].alive);

        // Reaver throws bomb -> ground indicator -> explodes.
        g.ghouls = {};
        g.bombs = {};
        Ghoul rv{};
        rv.alive = true;
        rv.kind = GhoulKind::Reaver;
        rv.x = 480.0f;
        rv.y = 250.0f;
        rv.hp = rv.maxHp = 5;
        rv.speed = 0.0f;
        rv.radius = 15.0f;
        rv.actionAt = g.now - g.start;
        g.ghouls[0] = rv;
        bool sawBomb = false, sawReaverBlast = false;
        for (int i = 0; i < 110; ++i) {
            const auto ev = Step(g, g.now + 20, {0.0f, 0.0f}, {500.0f, 250.0f}, rand);
            if (g.bombs[0].on) sawBomb = true;
            if (ev.reaverBlast) sawReaverBlast = true;
        }
        assert(sawBomb && sawReaverBlast);

        // Leaper telegraphs and lunges in a straight line.
        g.ghouls = {};
        Ghoul lp{};
        lp.alive = true;
        lp.kind = GhoulKind::Leaper;
        lp.x = 450.0f;
        lp.y = 250.0f;
        lp.hp = lp.maxHp = 2;
        lp.speed = 80.0f;
        lp.radius = 11.5f;
        lp.actionAt = g.now - g.start;
        g.ghouls[0] = lp;
        bool sawTelegraph = false;
        for (int i = 0; i < 45; ++i) {
            const auto ev = Step(g, g.now + 20, {0.0f, 0.0f}, {500.0f, 250.0f}, rand);
            if (ev.telegraph) sawTelegraph = true;
        }
        assert(sawTelegraph && g.ghouls[0].x < 390.0f);
    }

    // 7. New pickups: Psycho, Cryo, Turret, StealthBoy, Quantum, WeaponDrop.
    {
        std::mt19937 rng(303);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        auto g = Start(1000, 1, 1u, 5, static_cast<int>(Weapon::Pistol) + 1);
        g.locked = true;
        g.now = 1000 + kSlotMs;
        g.nextSpawn = 999999;
        g.nextWaveAt = 999999;
        g.nextShot = 999999;
        g.player = {300.0f, 250.0f};

        const PickupKind kinds[] = {
            PickupKind::Psycho, PickupKind::Cryo, PickupKind::Turret,
            PickupKind::StealthBoy, PickupKind::Quantum, PickupKind::WeaponDrop
        };
        for (auto pk : kinds) {
            g.pickups[0] = {true, pk, g.player.x, g.player.y, g.now - g.start};
            const auto ev = Step(g, g.now + 16, {0.0f, 0.0f}, {450.0f, 250.0f}, rand);
            assert(ev.pickup && ev.pickupKind == pk);
        }
        const unsigned el = g.now - g.start;
        assert(el < g.psychoUntil && el < g.cryoUntil && el < g.stealthUntil);
        assert(g.turret.on && g.shield == 1 && g.weapon != Weapon::Pistol);
        // Vector pickup icons render cleanly without overflowing the box pool.
        g.pickups[0] = {true, PickupKind::Stimpak, 120.0f, 180.0f, el};
        g.pickups[1] = {true, PickupKind::WeaponDrop, 220.0f, 180.0f, el};
        g.pickups[2] = {true, PickupKind::Turret, 320.0f, 180.0f, el};
        g.pickups[3] = {true, PickupKind::Quantum, 420.0f, 180.0f, el};
        const auto pkFrame = View(g, 665.0f, 476.0f, "WIN", "LOSE");
        assert(!pkFrame.boxes.back().on && !pkFrame.beams.back().on);
    }

    // 8. Volatile primed by gunshot cannot be cancelled by follow-up shots; still explodes.
    {
        std::mt19937 rng(404);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        auto g = Start(1000, 2, 1u, 10, static_cast<int>(Weapon::Minigun) + 1);
        g.locked = true;
        g.now = 1000 + kSlotMs;
        g.nextSpawn = 999999;
        g.nextWaveAt = 999999;
        g.nextShot = kSlotMs;
        g.player = {150.0f, 250.0f};
        Ghoul vol{};
        vol.alive = true;
        vol.kind = GhoulKind::Volatile;
        vol.x = 260.0f;
        vol.y = 250.0f;
        vol.hp = vol.maxHp = 2;
        vol.speed = 0.0f;
        vol.radius = 13.5f;
        g.ghouls[0] = vol;
        bool sawVolatileBlast = false;
        for (int i = 0; i < 65; ++i) {
            const auto ev = Step(g, g.now + 16, {0.0f, 0.0f}, {400.0f, 250.0f}, rand);
            if (ev.volatileBlast) sawVolatileBlast = true;
        }
        assert(sawVolatileBlast && !g.ghouls[0].alive);
    }

    // 9. Weapon balance (Laser Rifle nerf, Gatling Laser vs Minigun, Tesla-Beaton DoT),
    //    pure Luck-based pickup drops, and new enemies (Flanker, Spitter, Armored, Matriarch).
    {
        assert(SpecOf(Weapon::GatlingLaser).fireMs > SpecOf(Weapon::Minigun).fireMs);
        assert(SpecOf(Weapon::GatlingLaser).damage > SpecOf(Weapon::Minigun).damage);
        assert(SpecOf(Weapon::Laser).fireMs >= 450u);
        assert(SpecOf(Weapon::Laser).pierce == 1);
        assert(PickupChancePermille(10, false) > PickupChancePermille(1, false));
        assert(PickupChancePermille(5, true) > PickupChancePermille(5, false));

        std::mt19937 rng(505);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        auto g = Start(1000, 3, 1u, 10, static_cast<int>(Weapon::TeslaBeaton) + 1);
        g.locked = true;
        g.now = 1000 + kSlotMs;
        g.nextSpawn = 999999;
        g.nextWaveAt = 999999;
        g.nextShot = kSlotMs;
        g.player = {120.0f, 250.0f};
        Ghoul gar{};
        gar.alive = true;
        gar.kind = GhoulKind::Gargantua;
        gar.x = 260.0f;
        gar.y = 250.0f;
        gar.hp = gar.maxHp = 9;
        gar.speed = 0.0f;
        gar.radius = 22.0f;
        g.ghouls[0] = gar;
        const auto evFire = Step(g, g.now + 16, {0.0f, 0.0f}, {400.0f, 250.0f}, rand);
        assert(evFire.teslaBlast && g.ghouls[0].hp == 6 && g.ghouls[0].teslaTicks == 2);
        g.nextShot = 999999;
        for (int i = 0; i < 80; ++i) Step(g, g.now + 20, {0.0f, 0.0f}, {400.0f, 250.0f}, rand);
        assert(g.ghouls[0].hp == 4 && g.ghouls[0].teslaTicks == 0);

        // Spitter launches acid glob that creates a RadPuddle.
        g.ghouls = {};
        g.spits = {};
        g.puddles = {};
        g.player = {200.0f, 300.0f};
        SpawnGhoulAt(g, GhoulKind::Spitter, 450.0f, 300.0f, g.now - g.start, rand, false);
        g.ghouls[0].actionAt = g.now - g.start;
        bool sawPuddle = false;
        for (int i = 0; i < 100; ++i) {
            Step(g, g.now + 20, {0.0f, 0.0f}, {450.0f, 300.0f}, rand);
            if (g.puddles[0].on) sawPuddle = true;
        }
        assert(sawPuddle);

        // Matriarch summons Swarmers.
        g.ghouls = {};
        g.puddles = {};
        SpawnGhoulAt(g, GhoulKind::Matriarch, 450.0f, 300.0f, g.now - g.start, rand, false);
        g.ghouls[0].actionAt = g.now - g.start;
        for (int i = 0; i < 40; ++i) {
            Step(g, g.now + 20, {0.0f, 0.0f}, {450.0f, 300.0f}, rand);
        }
        assert(ActiveGhoulCount(g) >= 3);

        // Full 40-ghoul horde renders without overflowing the expanded tile pools.
        for (std::size_t i = 0; i < kMaxGhouls; ++i) {
            const auto kind = static_cast<GhoulKind>(i % 12);
            SpawnGhoulAt(g, kind, 100.0f + static_cast<float>(i % 8) * 90.0f,
                         100.0f + static_cast<float>(i / 8) * 90.0f, g.now - g.start, rand, false);
        }
        const auto stressFrame = View(g, 920.0f, 630.0f, "WIN", "LOSE");
        assert(!stressFrame.boxes.back().on && !stressFrame.beams.back().on);
    }

    // 10. Hazard balance caps, XP & 1-of-3 perk picker (mouse + gamepad), and perk effects.
    {
        assert(kMaxPuddles == 4);
        assert(kMaxBombs == 3);
        assert(kGlowingAuraRadius < 70.0f);
        assert(PerkCardAt({172.0f, 338.0f}) == 0);
        assert(PerkCardAt({460.0f, 338.0f}) == 1);
        assert(PerkCardAt({748.0f, 338.0f}) == 2);
        assert(PerkCardAt({10.0f, 10.0f}) == -1);

        std::mt19937 rng(909);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };
        auto g = Start(1000, 4, 1u, 10, static_cast<int>(Weapon::Pistol) + 1);
        g.locked = true;
        g.now = 1000 + kSlotMs;
        g.nextSpawn = 999999;
        g.nextWaveAt = 999999;
        g.nextShot = 999999;

        // Adding 10 puddles caps simultaneous puddles at kMaxPuddles (4).
        for (int i = 0; i < 10; ++i) {
            AddPuddle(g, 100.0f + static_cast<float>(i) * 40.0f, 200.0f, g.now - g.start + static_cast<unsigned>(i * 10));
        }
        int activePuddles = 0;
        for (const auto& pd : g.puddles) if (pd.on) ++activePuddles;
        assert(activePuddles == static_cast<int>(kMaxPuddles));

        // XP level-up freezes combat and opens three numbered cards.
        Events ev{};
        for (int i = 0; i < 20; ++i) AwardXp(g, GhoulKind::Feral, g.now - g.start, ev, rand);
        assert(ev.levelUp && g.perkPicker && g.perkLevel == 1);
        assert(g.perkChoices[0] != g.perkChoices[1] &&
               g.perkChoices[1] != g.perkChoices[2] &&
               g.perkChoices[0] != g.perkChoices[2]);
        const unsigned frozenElapsed = g.now - g.start;
        Step(g, g.now + 500, {1.0f, 0.0f}, {460.0f, 338.0f}, rand, false);
        assert(g.now - g.start == frozenElapsed);  // Combat clock stayed frozen while picking.
        const auto modalKb = View(g, 920.0f, 630.0f, "WIN", "LOSE", "[P] PAUSE", false);
        const auto modalPad = View(g, 920.0f, 630.0f, "WIN", "LOSE", "[BACK]", true);
        assert(modalKb.labels[0].on && modalKb.front[10].text=="LEVEL 1");
        for (std::size_t fi = 0; fi < 11; ++fi) assert(modalKb.front[fi].font == 3);
        assert(modalPad.front[9].text.find("[A]") != std::string::npos);

        // Pick Toughness -> +1 maxHp and +1 hp.
        g.hp = 2;
        g.perkChoices[0] = Perk::Toughness;
        Events pickEv{};
        assert(PickPerk(g, 0, pickEv, rand));
        assert(pickEv.perkPicked && !g.perkPicker && g.maxHp == 4 && g.hp == 3 && HasPerk(g, Perk::Toughness));

        // Jet Dash burst moves rapidly and triggers cooldown.
        g.perkMask |= (1u << static_cast<std::size_t>(Perk::JetDash));
        const float px0 = g.player.x;
        const auto dashEv = Step(g, g.now + 100, {1.0f, 0.0f}, {600.0f, 300.0f}, rand, true);
        assert(dashEv.dash && g.player.x > px0 + 50.0f && g.dashReadyAt > (g.now - g.start));

        // ED-E My Love zaps nearby ghoul.
        g.perkMask |= (1u << static_cast<std::size_t>(Perk::EdeMyLove));
        g.ede = {g.player.x - 30.0f, g.player.y};
        g.edeNextShot = g.now - g.start;
        SpawnGhoulAt(g, GhoulKind::Feral, g.ede.x + 80.0f, g.ede.y, g.now - g.start, rand, false);
        const auto edeEv = Step(g, g.now + 16, {0.0f, 0.0f}, {600.0f, 300.0f}, rand, false);
        assert(edeEv.edeShot && !g.ghouls[0].alive);

        // Max level cap at 5.
        for (int lv = g.perkLevel; lv < kMaxPerkLevel; ++lv) {
            g.xp = kXpThresholds[static_cast<std::size_t>(lv)];
            Events lev{};
            AwardXp(g, GhoulKind::Feral, g.now - g.start, lev, rand);
            assert(g.perkPicker);
            PickPerk(g, 0, lev, rand);
        }
        assert(g.perkLevel == kMaxPerkLevel);
        g.xp = 9999;
        Events extra{};
        AwardXp(g, GhoulKind::Gargantua, g.now - g.start, extra, rand);
        assert(!g.perkPicker && g.perkLevel == kMaxPerkLevel);
    }

    // 11. New perks: Fickle Luck (weapon reroll), Victor (aggro, attack > ED-E, HP, 12s respawn),
    //     and Boomers (5 distinct random airstrikes dealing 5 AoE dmg each).
    {
        std::mt19937 rng(1212);
        auto rand = [&](std::size_t n) -> std::size_t { return rng() % n; };

        // Fickle Luck always swaps to a different weapon.
        for (std::size_t wi = 0; wi < kWeaponCount; ++wi) {
            auto g = Start(1000, 2, 1u, 6, static_cast<int>(wi) + 1);
            g.locked = true;
            g.now = 1000 + kSlotMs;
            g.perkPicker = true;
            g.perkChoices[0] = Perk::FickleLuck;
            Events ev{};
            assert(PickPerk(g, 0, ev, rand));
            assert(ev.weaponChanged && g.weapon != static_cast<Weapon>(wi));
        }

        // Victor: spawns with 6 HP, shoots for 3 dmg, draws aggro, dies, and respawns after 12s.
        {
            auto g = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1);
            g.locked = true;
            g.now = 1000 + kSlotMs;
            g.nextSpawn = 999999;
            g.nextWaveAt = 999999;
            g.nextShot = 999999;
            g.player = {150.0f, 300.0f};
            g.perkPicker = true;
            g.perkChoices[1] = Perk::Victor;
            Events ev{};
            assert(PickPerk(g, 1, ev, rand));
            assert(g.victor.alive && g.victor.hp == kVictorMaxHp);
            g.victor.x = 500.0f;
            g.victor.y = 300.0f;
            g.victor.nextShot = g.now - g.start;
            g.victor.safeUntil = 0;

            // Place a 5-HP ghoul closer to Victor than player: Victor shoots for 3 dmg (leaves 2 HP),
            // and the ghoul moves toward Victor (+x) rather than player (-x).
            Ghoul gh{};
            gh.alive = true;
            gh.kind = GhoulKind::Armored;
            gh.x = 420.0f;
            gh.y = 300.0f;
            gh.hp = gh.maxHp = 5;
            gh.speed = 90.0f;
            gh.radius = 15.0f;
            gh.knockResist = 0.0f;
            g.ghouls[0] = gh;
            const auto vEv = Step(g, g.now + 32, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
            assert(vEv.victorShot && g.ghouls[0].hp == 5 - kVictorDamage);
            assert(g.ghouls[0].x > 420.0f);  // Aggroed toward Victor at x=500, away from player at x=150.

            // Killing Victor puts him on 12s respawn timer, then brings him back at full HP.
            g.ghouls = {};
            g.victor.hp = 1;
            g.victor.safeUntil = 0;
            Events dieEv{};
            HurtVictor(g, 1, g.now - g.start, dieEv, rand);
            assert(dieEv.victorDown && !g.victor.alive);
            Step(g, g.now + kVictorRespawnMs - 500u, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
            assert(!g.victor.alive);
            Step(g, g.now + 600u, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
            assert(g.victor.alive && g.victor.hp == kVictorMaxHp);
            const auto vf = View(g, 920.0f, 630.0f, "WIN", "LOSE");
            assert(vf.boxes[0].on);
        }

        // Boomers: 5 distinct airstrike points, each deals 5 AoE dmg on detonation.
        {
            auto g = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1);
            g.locked = true;
            g.now = 1000 + kSlotMs;
            g.nextSpawn = 999999;
            g.nextWaveAt = 999999;
            g.nextShot = 999999;
            g.perkPicker = true;
            g.perkChoices[2] = Perk::Boomers;
            Events ev{};
            assert(PickPerk(g, 2, ev, rand));
            for (std::size_t i = 0; i < kBoomerStrikeCount; ++i) {
                assert(g.airstrikes[i].on);
                for (std::size_t j = i + 1; j < kBoomerStrikeCount; ++j) {
                    assert(std::hypot(g.airstrikes[i].x - g.airstrikes[j].x,
                                      g.airstrikes[i].y - g.airstrikes[j].y) >= 90.0f);
                }
            }
            // Place a 6-HP ghoul at strike 0's center -> loses 5 HP (1 HP left).
            Ghoul target{};
            target.alive = true;
            target.kind = GhoulKind::Armored;
            target.x = g.airstrikes[0].x;
            target.y = g.airstrikes[0].y;
            target.hp = target.maxHp = 6;
            target.speed = 0.0f;
            target.radius = 15.0f;
            target.knockResist = 0.0f;
            g.ghouls[0] = target;

            int blasts = 0;
            for (int step = 0; step < 80; ++step) {
                const auto bev = Step(g, g.now + 20, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
                if (bev.boomerBlast) ++blasts;
            }
            assert(blasts == static_cast<int>(kBoomerStrikeCount));
            assert(g.ghouls[0].hp <= 1);
            for (const auto& st : g.airstrikes) assert(!st.on);
        }

        // 10. SPECIAL bonuses (END 8+: +1 HP, AGI 8+: +15% speed, INT 8+: 4 perk cards),
        //     AMR 9 dmg, Tier II perks, new base perks, and synergies.
        {
            // SPECIAL: END 8+, AGI 8+, INT 8+
            auto gSpec = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Smg) + 1, Special{8, 8, 8});
            assert(gSpec.maxHp == kMaxHp + 1 && gSpec.hp == kMaxHp + 1);
            assert(gSpec.perkChoiceCount == 4);
            gSpec.locked = true;
            gSpec.now = 1000 + kSlotMs;
            gSpec.nextSpawn = 999999;
            gSpec.nextWaveAt = 999999;
            gSpec.nextShot = 999999;
            const float x0 = gSpec.player.x;
            Step(gSpec, gSpec.now + 100, {1.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
            assert(gSpec.player.x - x0 > kPlayerSpeed * 0.1f * 1.12f);

            // 4-card picker hit-testing, rendering and picking 4th card.
            Events lev{};
            OpenPerkPicker(gSpec, lev, rand);
            assert(gSpec.perkPicker && lev.levelUp);
            assert(PerkCardAt({124.0f, 338.0f}, 4) == 0);
            assert(PerkCardAt({796.0f, 338.0f}, 4) == 3);
            const auto f4 = View(gSpec, 920.0f, 630.0f, "WIN", "LOSE");
            int frontUsed = 0;
            for (const auto& fg : f4.front) if (fg.on) ++frontUsed;
            assert(frontUsed == 14 && f4.back[6].text=="4" && f4.back[7].on);
            assert(PickPerk(gSpec, 3, lev, rand));
            assert(!gSpec.perkPicker);

            // Eligibility: Tier II & synergies stay locked until prereqs owned; Commando requires auto weapon.
            auto gElig = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::AntiMateriel) + 1);
            assert(SpecOf(Weapon::AntiMateriel).damage == 9);
            assert(!IsPerkEligible(gElig, Perk::Commando));
            assert(!IsPerkEligible(gElig, Perk::RammingDash));
            assert(!IsPerkEligible(gElig, Perk::ArcLink));
            gElig.weapon = Weapon::Minigun;
            assert(IsPerkEligible(gElig, Perk::Commando));
            gElig.perkMask |= (1ull << static_cast<std::size_t>(Perk::JetDash));
            assert(IsPerkEligible(gElig, Perk::RammingDash));
            gElig.perkMask |= (1ull << static_cast<std::size_t>(Perk::EdeMyLove));
            assert(!IsPerkEligible(gElig, Perk::ArcLink));
            gElig.perkMask |= (1ull << static_cast<std::size_t>(Perk::TeslaCoil));
            assert(IsPerkEligible(gElig, Perk::ArcLink));

            // Ramming Dash (5 dmg through ghouls) + Mine Dash (drops mine on dash).
            auto gDash = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1);
            gDash.locked = true;
            gDash.now = 1000 + kSlotMs;
            gDash.nextSpawn = 999999;
            gDash.nextWaveAt = 999999;
            gDash.nextShot = 999999;
            gDash.perkMask |= (1ull << static_cast<std::size_t>(Perk::JetDash)) |
                              (1ull << static_cast<std::size_t>(Perk::RammingDash)) |
                              (1ull << static_cast<std::size_t>(Perk::MineLayer)) |
                              (1ull << static_cast<std::size_t>(Perk::MineDash));
            gDash.player = {200.0f, 300.0f};
            Ghoul blocker{};
            blocker.alive = true;
            blocker.kind = GhoulKind::Armored;
            blocker.x = 260.0f;
            blocker.y = 300.0f;
            blocker.hp = blocker.maxHp = 8;
            blocker.speed = 0.0f;
            blocker.radius = 15.0f;
            blocker.knockResist = 0.0f;
            gDash.ghouls[0] = blocker;
            bool sawDashHit = false;
            for (int step = 0; step < 15; ++step) {
                const auto dev = Step(gDash, gDash.now + 16, {1.0f, 0.0f}, {700.0f, 300.0f}, rand, step == 0);
                if (dev.dashHit) sawDashHit = true;
            }
            assert(sawDashHit && gDash.ghouls[0].hp == 8 - kDashRamDamage);
            assert(gDash.mines[0].on);

            // Monocyte Breeder: +1 Max HP (up to 6 with END 8+ & Toughness) & +1 HP regen after 20s.
            auto gRegen = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1, Special{8, 5, 5});
            gRegen.locked = true;
            gRegen.now = 1000 + kSlotMs;
            gRegen.nextSpawn = 999999;
            gRegen.nextWaveAt = 999999;
            gRegen.nextShot = 999999;
            gRegen.perkPicker = true;
            gRegen.perkChoices[0] = Perk::Toughness;
            Events rev{};
            assert(PickPerk(gRegen, 0, rev, rand));
            assert(gRegen.maxHp == 5);
            gRegen.perkPicker = true;
            gRegen.perkChoices[0] = Perk::MonocyteBreeder;
            assert(PickPerk(gRegen, 0, rev, rand));
            assert(gRegen.maxHp == 6);
            gRegen.hp = 4;
            bool sawRegen = false;
            for (int step = 0; step < 210; ++step) {
                const auto tev = Step(gRegen, gRegen.now + 100, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
                if (tev.regenHeal) sawRegen = true;
            }
            assert(sawRegen && gRegen.hp == 5);

            // Cryo Aura (-30% ghoul speed) & Nuclear Winter (1 dmg every 2s).
            auto gCryo = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1);
            gCryo.locked = true;
            gCryo.now = 1000 + kSlotMs;
            gCryo.nextSpawn = 999999;
            gCryo.nextWaveAt = 999999;
            gCryo.nextShot = 999999;
            gCryo.perkMask |= (1ull << static_cast<std::size_t>(Perk::CryoAura)) |
                              (1ull << static_cast<std::size_t>(Perk::RadChild)) |
                              (1ull << static_cast<std::size_t>(Perk::NuclearWinter));
            gCryo.player = {300.0f, 300.0f};
            Ghoul slowGh{};
            slowGh.alive = true;
            slowGh.kind = GhoulKind::Armored;
            slowGh.x = 400.0f;
            slowGh.y = 300.0f;
            slowGh.hp = slowGh.maxHp = 5;
            slowGh.speed = 100.0f;
            slowGh.radius = 15.0f;
            gCryo.ghouls[0] = slowGh;
            Step(gCryo, gCryo.now + 100, {0.0f, 0.0f}, {700.0f, 300.0f}, rand, false);
            assert(400.0f - gCryo.ghouls[0].x < 8.5f);  // 100 * 0.7 * 0.1 = 7.0px < 10px
            assert(gCryo.ghouls[0].hp == 4);             // Nuclear Winter tick damaged it.

            // EMP Capacitor: shield break triggers EMP blast (4 dmg).
            auto gEmp = Start(1000, 2, 1u, 6, static_cast<int>(Weapon::Pistol) + 1);
            gEmp.locked = true;
            gEmp.now = 1000 + kSlotMs;
            gEmp.nextSpawn = 999999;
            gEmp.nextWaveAt = 999999;
            gEmp.nextShot = 999999;
            gEmp.perkMask |= (1ull << static_cast<std::size_t>(Perk::ForceField)) |
                             (1ull << static_cast<std::size_t>(Perk::TeslaCoil)) |
                             (1ull << static_cast<std::size_t>(Perk::EmpCapacitor));
            gEmp.shield = 1;
            gEmp.player = {300.0f, 300.0f};
            Ghoul nearGh{};
            nearGh.alive = true;
            nearGh.kind = GhoulKind::Armored;
            nearGh.x = 380.0f;
            nearGh.y = 300.0f;
            nearGh.hp = nearGh.maxHp = 6;
            nearGh.speed = 0.0f;
            nearGh.radius = 15.0f;
            gEmp.ghouls[0] = nearGh;
            Events empEv{};
            HurtPlayer(gEmp, 1, gEmp.now - gEmp.start, empEv, rand, false);
            assert(empEv.shieldBreak && empEv.empBlast && gEmp.shield == 0);
            assert(gEmp.ghouls[0].hp == 6 - kEmpBlastDamage);
        }
    }
}
