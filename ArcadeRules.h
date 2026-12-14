#pragma once

#include "ArcadeControls.h"

namespace sth {

// The text with its first %d replaced by number.
inline std::string WithNumber(std::string text, int number)
{
    const auto at = text.find("%d");
    if (at != std::string::npos) text.replace(at, 2, std::to_string(number));
    return text;
}

struct IntroRules {
    const char* key;
    std::string goal, tip, mouse, pad;
};

struct IntroText {
    std::string keys = "[UP/DOWN] SELECT     [ENTER] CONFIRM";
    std::string pad = "[D-PAD] SELECT     [A] CONFIRM";
    std::string play = "PLAY";
    std::string win = "WIN TO UNLOCK THE TERMINAL";
    std::string back = "ONLY PLAY SPENDS THE ARCADE TOKEN.";
    std::string exit = "CLOSE THE TERMINAL WITHOUT UNLOCKING";
    std::string sectorBossGoal = "BOSS ONLY. DIFFICULTY %d/5.";
    std::string caps = "POWER ALL MARKED CAPACITORS (%d).";

    // One entry per arcade in Show order, excluding None and Matrix.
    std::array<IntroRules, hints::kArcadeGames> rules{{
        {"Pong", "GUARD THE LEFT. FIRST TO %d WINS.", "USE THE PADDLE EDGE TO ANGLE SHOTS.",
         "MOVE THE MOUSE UP AND DOWN.", "MOVE UP OR DOWN TO STEER."},
        {"Decrypt", "KEEP YOUR CORE ALIVE FOR %d SECONDS.", "DODGE ATTACKS. YOU HAVE 3 SHIELDS.",
         "MOVE THE MOUSE TO GUIDE YOUR CORE.", "MOVE THE CURSOR TO GUIDE YOUR CORE."},
        {"SectorZero", "CLEAR THREE WAVES AND BEAT THE BOSS.", "DODGE VOLLEYS. BREAK THE BOSS.",
         "STEER WITH THE MOUSE. AUTO-FIRE.", "STEER LEFT OR RIGHT. AUTO-FIRE."},
        {"Lucky21", "BEAT THE DEALER. STAY AT 21 OR LESS.", "FIRST TO 3. TIES SET THE STAKE TO 2.",
         "1 HIT    2 SCAN / BURN    3 STAND", "LEFT / RIGHT TO CHOOSE. A TO PLAY."},
        {"FeralHorde", "SURVIVE %d WAVES. CLEAR EVERY GHOUL.", "KEEP MOVING. FIRE IS AUTOMATIC.",
         "WASD TO MOVE. MOUSE TO AIM.", "LEFT STICK MOVES. RIGHT STICK AIMS."},
        {"Helios", "LINK IN TO OUT BEFORE OVERHEATING.", "TRACE THE CURRENT FROM THE LEFT.",
         "CLICK A WIRE TO TURN IT CLOCKWISE.", "D-PAD TO MOVE. A TO TURN A WIRE."},
        {"Bankshot", "CLEAR ALL NODES IN THREE ROOMS.", "BANK OFF WALLS. %d SHOTS PER ROOM.",
         "AIM WITH THE MOUSE. CLICK TO FIRE.", "MOVE THE CURSOR TO AIM. A TO FIRE."},
    }};

    const IntroRules& For(Show show) const
    {
        return rules[static_cast<std::size_t>(show) - static_cast<std::size_t>(Show::Pong)];
    }
};

} // namespace sth
