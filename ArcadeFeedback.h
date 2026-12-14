#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <type_traits>

namespace arcade {

// SOUN records in FalloutNV.esm. Each lane shares a cooldown. Higher priorities
// can interrupt the cooldown (e.g. breaking a shield after a normal hit).
// Optional atten overrides the ESM StaticAttenuation in hundredths of a dB (-1 = keep ESM default).
namespace sfx {
enum Lane { Shot, Contact, Hazard, Warning, Fuse, Phase, Reward, Damage, Finish, Count };
struct Cue {
    Lane lane;
    unsigned form;
    float gain;
    unsigned gap;
    int priority;
    int atten = -1;
    float pitch = 1.f;
};

constexpr Cue serve      {Phase,   0x015632, .45f,  0, 4}; // UIVATSReady
constexpr Cue paddle     {Contact, 0x0446D5, .75f, 40, 3}; // UIPipBoyHighlight
constexpr Cue opponent   {Contact, 0x014BF9, .62f, 40, 3}; // UIMenuPrevNext
constexpr Cue wall       {Contact, 0x014BFC, .48f, 40, 2}; // UIMenuFocus
constexpr Cue point      {Reward,  0x040D4F, .72f,  0, 6}; // WPNMineTick
constexpr Cue conceded   {Damage,  0x022E16, .48f,  0, 7}; // UIVATSInsufficientAP
constexpr Cue lost       {Finish,  0x1489FA, .58f,  0, 9}; // GAMESlotsLose

constexpr Cue decrypt    {Phase,   0x01BA99, .42f,   0, 5}; // OBJComputerTerminalForward
constexpr Cue lock       {Warning, 0x015632, .42f, 190, 6}; // UIVATSReady
constexpr Cue beam       {Hazard,  0x0C99F4, .70f, 260, 4, 1300}; // FXLaserBeam (35.7 dB ESM -> 13.0 dB)
constexpr Cue tick       {Fuse,    0x040D4F, .52f,  50, 5}; // WPNMineTick
constexpr Cue blast      {Hazard,  0x0666A2, .30f, 220, 5}; // FXExplosionRobotBuzz
constexpr Cue homing     {Warning, 0x159B2D, .55f, 600, 5}; // NPCRobotEdESonarBeep
constexpr Cue glitch     {Hazard,  0x018E9D, .65f, 300, 4}; // UIPipBoyStatic
constexpr Cue progress   {Reward,  0x06FE3F, .65f,   0, 5}; // UIPipBoySelect
constexpr Cue shieldHit  {Damage,  0x08F7D3, .54f, 450, 8}; // OBJForceFieldImpact
constexpr Cue powerDown  {Finish,  0x014E0B, .64f,   0, 9}; // OBJComputerTerminalPowerDown

constexpr Cue wave       {Phase,   0x015632, .48f, 100, 6}; // UIVATSReady
constexpr Cue boss       {Phase,   0x015630, .52f, 240, 7}; // UIVATSEnter
constexpr Cue shot       {Shot,    0x04452B, .26f, 260, 1}; // WPNPistolLaserFire2D
constexpr Cue rapid      {Shot,    0x014BF9, .29f, 145, 1}; // UIMenuPrevNext
constexpr Cue impact     {Contact, 0x0209DE, .62f, 260, 2, 1300}; // FXLaserImpactConc (28.6 dB ESM -> 13.0 dB)
constexpr Cue destroyed  {Contact, 0x0666A2, .26f, 155, 3}; // FXExplosionRobotBuzz
constexpr Cue target     {Warning, 0x0446D5, .54f, 200, 5}; // UIPipBoyHighlight
constexpr Cue boost      {Reward,  0x02596D, .52f, 300, 6}; // UIPipBoyLightOn
constexpr Cue repair     {Reward,  0x025969, .47f, 300, 6}; // UIRepairWeapon
constexpr Cue meltdown   {Finish,  0x0C6F52, .36f,   0, 9}; // FXExplosionRobotDeath
constexpr Cue timeout    {Finish,  0x0354E6, .55f,   0, 9}; // UIRadioSignalLost

constexpr Cue mirrorUp   {Phase,   0x02596D, .43f, 200, 5}; // UIPipBoyLightOn
constexpr Cue mirrorDown {Phase,   0x07DFF5, .52f, 200, 5}; // UIPipBoyHolotapeStop
constexpr Cue blocked    {Contact, 0x08F7D3, .26f, 320, 3}; // OBJForceFieldImpact
constexpr Cue launch     {Phase,   0x14DFAF, .75f, 160, 4, 600}; // NPCSecuritronClick (23.8 dB ESM -> 6.0 dB)
constexpr Cue charge     {Phase,   0x17242A, .42f, 300, 6}; // WPNPistolLaserCharge
constexpr Cue swing      {Hazard,  0x05C72B, .42f, 150, 4}; // FXSwingMedium
constexpr Cue slam       {Hazard,  0x072DBF, .25f, 600, 7}; // FXExplosionImpactMetal
constexpr Cue scan       {Phase,   0x015633, .52f, 240, 5}; // UIVATSMove
constexpr Cue sweep      {Hazard,  0x06690C, .44f, 240, 4}; // FXSwingSmall
constexpr Cue crush      {Hazard,  0x08F7D3, .36f, 300, 5}; // OBJForceFieldImpact
constexpr Cue volley     {Hazard,  0x018619, .45f, 450, 5}; // FXPlasmaImpactConc
constexpr Cue error      {Finish,  0x0354E6, .64f, 400, 8}; // UIRadioSignalLost
constexpr Cue rage       {Phase,   0x07B734, .47f, 400, 7}; // OBJComputerTerminalArc
} // namespace sfx

// One damped impulse, in 665 x 476 design units. Sampling is independent of
// render frequency and never consumes random numbers from the game.
struct Impact {
    unsigned at = 0, duration = 0;
    float x = 0, y = 0;

    float Envelope(unsigned now) const {
        const unsigned age = now - at;
        if (age >= duration) return 0;
        const float remaining = 1 - float(age) / duration;
        return remaining * remaining;
    }
    void Kick(unsigned now, float dx, float dy, unsigned ms) {
        const float live = Envelope(now);
        if ((dx * dx + dy * dy) >= (x * x + y * y) * live * live)
            *this = {now, ms, dx, dy};
    }
    template<class Frame>
    void Draw(Frame& frame, unsigned now, float width, float height) const {
        const float amplitude = Envelope(now);
        if (!amplitude) return;
        const float age = float(now - at);
        frame.shakeX = x * amplitude * std::cos(age * .091f) * width / 665.f;
        frame.shakeY = y * amplitude * std::cos(age * .073f) * height / 476.f;
    }
};

// Collect edges across simulation substeps. A volley is one cue, regardless
// of the number of beams. Only sounds actually submitted consume cooldowns.
struct Feedback {
    Impact shake;
    struct Gate { unsigned at = 0, gap = 0; int priority = 0; };
    std::array<Gate, sfx::Count> gates{};
    std::array<sfx::Cue, sfx::Count> pending{};

    void BeginFrame() { pending = {}; }
    void Sound(sfx::Cue cue) {
        auto& slot = pending[cue.lane];
        if (slot.priority <= cue.priority) slot = cue;
    }
    template<class Play>
    void Flush(unsigned now, float volume, Play play) {
        unsigned first = 0;
        for (int voice = 0; voice < 2 && volume > 0; ++voice) {
            sfx::Cue best{};
            for (const auto& cue : pending) {
                if (cue.priority <= best.priority || cue.form == first) continue;
                const auto& gate = gates[cue.lane];
                if (cue.priority <= gate.priority && now - gate.at < gate.gap) continue;
                best = cue;
            }
            if (!best.form || (voice && best.priority <= 2)) break;
            if constexpr (std::is_invocable_v<Play, unsigned, float, int, float>) {
                play(best.form, best.gain * volume, best.atten, best.pitch);
            } else if constexpr (std::is_invocable_v<Play, unsigned, float, int>) {
                play(best.form, best.gain * volume, best.atten);
            } else {
                play(best.form, best.gain * volume);
            }
            gates[best.lane] = {now, best.gap, best.priority};
            if (best.lane == sfx::Finish) break;
            first = best.form;
        }
        BeginFrame();
    }
};

} // namespace arcade
