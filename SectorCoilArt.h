#pragma once
#include "SectorSentryArt.h"

// COIL art. One hand pose feeds the arms, the fists and every bolt, so lightning always
// leaves the palms whatever the arms are doing.
namespace sector {
namespace art {

struct CoilHand {
    Point p{};             // palm centre
    float f = 0;           // reach 0..1 (fist size)
    float squash = 0;      // 0..1 just after the fist lands
    float charge = 0;      // 0..1 tension before a blow
    unsigned impact = ~0u; // ms since this fist last landed
    unsigned tint = 0;
};

struct CoilPose {
    float crouch = 0; // + squat before a blow, - stretch as it lands
    std::array<CoilHand, 2> hands{};
};

inline float Ease(float u) { u = std::clamp(u, 0.f, 1.f); return u * u * (3 - 2 * u); }

inline CoilPose PoseCoil(const Game& g, unsigned elapsed)
{
    constexpr float S = kScale;
    const auto& c = g.coil;
    const auto& core = g.enemies[0];
    const float x = core.x, y = core.y, t = elapsed * 0.001f;
    const bool stag = c.staggered(elapsed);
    const auto fist = Punch(g, elapsed);
    const auto cl = CoilClap(g, elapsed);
    const auto hm = CoilHammer(g, elapsed);
    const auto swp = CoilHaymaker(g, elapsed);
    const unsigned age = g.specialAt ? elapsed - g.specialAt : 0;
    CoilPose pose;
    const float limp = [&]() {
        if (!c.staggerUntil) return 0.f;
        if (stag) return Ease(static_cast<float>(elapsed - (c.staggerUntil > 2200 ? c.staggerUntil - 2200 : 0)) / 220.f);
        if (elapsed < c.staggerUntil + 380) return 1.f - Ease(static_cast<float>(elapsed - c.staggerUntil) / 380.f);
        return 0.f;
    }();
    if (stag) pose.crouch = 0.45f * limp;
    // Body: squat during the wind-up, stretch tall as the blow lands, then settle.
    const auto beat = [&](unsigned windup, unsigned land) {
        if (age < windup) return 0.55f * Ease(static_cast<float>(age) / windup);
        if (age < land) return 0.55f - 1.05f * Ease(static_cast<float>(age - windup) / (land - windup));
        return -0.5f * (1.f - EaseOut(Progress(age - land, 260)));
    };
    if (!stag && g.specialAt) {
        if (fist.aiming || fist.down || fist.extension > 0) pose.crouch = beat(FistWindup(g.level), FistWindup(g.level) + kFistDrop);
        else if (hm.active) pose.crouch = beat(HammerWarn(g.level), HammerWarn(g.level) + kHammerDrop);
        else if (swp.active) pose.crouch = beat(HaymakerWarn(g.level), HaymakerWarn(g.level) + 60);
        else if (cl.active) pose.crouch = cl.warn ? 0.4f * Ease(cl.progress) : cl.hot ? -0.4f * (1.f - EaseOut(cl.progress)) : 0.f;
    }
    for (int i = 0; i < 2; ++i) {
        const float side = i ? 1.f : -1.f;
        auto& h = pose.hands[i];
        const float restX = x + side * 94 * S;
        const float idleY = y + (54.f + 6.f * std::sin(t * 6 + side)) * S;
        const float restY = idleY + (y + 92.f * S - idleY) * limp;
        float hx = restX, hy = restY;
        if (!stag) {
            if (fist.aiming || fist.down || fist.extension > 0.f) {
                const bool active = side == g.hand;
                h.f = active ? fist.extension : 0.f;
                const float l = active ? fist.lift : 0.f;
                // Wind-up: the fist rises and draws back a little away from the target first.
                const float away = active ? -0.12f * l * (1.f - h.f) * (g.fistX - restX) : 0.f;
                const float sxArm = restX + l * 0.22f * (g.fistX - restX) + away;
                const float syArm = restY + l * (y - 26.f * S - restY);
                hx = sxArm + h.f * (g.fistX - sxArm);
                hy = syArm + h.f * (kDeck - syArm);
                if (active && (fist.aiming || fist.down)) h.tint = kDanger;
                if (active && fist.aiming) h.charge = std::clamp((static_cast<float>(age) / FistWindup(g.level) - 0.55f) / 0.45f, 0.f, 1.f);
                if (active && age >= FistWindup(g.level) + kFistDrop) h.impact = age - FistWindup(g.level) - kFistDrop;
            } else if (cl.active) {
                const float snap = cl.hot ? Ease((std::min)(1.f, cl.progress * 3.f)) : 0.f;
                // After contact the palms bounce apart a touch (follow-through).
                const float bounce = cl.hot ? 0.1f * std::sin(3.141593f * std::clamp((cl.progress - 0.3f) / 0.7f, 0.f, 1.f)) : 0.f;
                const float pull = cl.warn ? Ease(cl.progress) * 0.88f
                                 : cl.hot ? (0.88f + 0.12f * snap - bounce)
                                 : (1.f - Ease(cl.progress));
                const Point to = cl.inward ? Point{x + side * 20.f * S, y + 42.f * S} : Point{x + side * 176.f * S, y + 64.f * S};
                hx = restX + (to.x - restX) * pull;
                hy = restY + (to.y - restY) * pull;
                h.f = cl.warn ? 0.35f * Ease(cl.progress) : cl.hot ? (0.35f + 0.2f * snap) : 0.55f * (1.f - Ease(cl.progress));
                h.tint = cl.hot ? kDanger : cl.inward ? kMirror : kGold;
                if (cl.warn) h.charge = Ease(cl.progress);
                if (cl.hot && cl.inward) h.impact = static_cast<unsigned>(cl.progress * kClapFlash);
            } else if (hm.active) {
                h.f = hm.extension;
                const float targetX = side < 0 ? hm.leftX : hm.rightX;
                const float sxArm = restX + hm.lift * 0.25f * (targetX - restX);
                const float syArm = restY + hm.lift * (y - 30.f * S - restY);
                hx = sxArm + h.f * (targetX - sxArm);
                hy = syArm + h.f * (kDeck - syArm);
                if (hm.aiming || hm.down) h.tint = kDanger;
                if (hm.aiming && h.f == 0.f) h.charge = std::clamp((static_cast<float>(age) / HammerWarn(g.level) - 0.55f) / 0.45f, 0.f, 1.f);
                if (age >= HammerWarn(g.level) + kHammerDrop) h.impact = age - HammerWarn(g.level) - kHammerDrop;
            } else if (swp.active && side == g.hand) {
                h.f = swp.extension;
                hx = restX + h.f * (swp.fistX - restX);
                hy = restY + h.f * (kDeck - restY);
                if (swp.aiming || swp.sweeping) h.tint = kDanger;
                if (swp.aiming) h.charge = Ease(static_cast<float>(age) / HaymakerWarn(g.level));
                if (age >= HaymakerWarn(g.level)) h.impact = age - HaymakerWarn(g.level);
            }
        }
        if (h.impact < 200) h.squash = 1.f - EaseOut(h.impact / 200.f);
        // Tension: the fist trembles just before it is thrown.
        hx += std::sin(elapsed * 0.09f + side) * 2.6f * h.charge;
        h.p = {hx, hy};
    }
    return pose;
}

// One spring arm: the coil bunches into fat loops when the arm is short and pulls thin and
// tight when it reaches (squash and stretch), and it rings for a moment after a blow.
inline void CoilArm(Canvas c, Point base, const CoilHand& h, float side, float flash, unsigned elapsed)
{
    constexpr float S = kScale;
    constexpr int segments = 13;
    if (!c.Fits(0, segments)) return;
    const float len = (std::max)(1.f, std::hypot(h.p.x - base.x, h.p.y - base.y));
    const float r = std::clamp(62.f * S / len, 0.2f, 1.6f);
    float amp = std::clamp(7.5f * r, 3.f, 10.f);
    if (h.impact < 700) amp *= 1.f + 0.9f * std::exp(-static_cast<float>(h.impact) / 160.f) * std::sin(h.impact * 0.05f);
    const float weight = 5.f * S * std::clamp(0.55f + 0.45f * std::sqrt(r), 0.62f, 1.15f);
    const bool live = h.tint == kDanger;
    Point prev = base;
    for (int n = 1; n <= segments; ++n) {
        const float u = static_cast<float>(n) / segments;
        const float spring = n == segments ? 0.f : (n % 2 ? amp : -amp);
        const float bend = std::sin(u * 3.141593f) * (18 + 34 * h.f) * std::clamp(r, 0.4f, 1.f);
        const Point p{base.x + (h.p.x - base.x) * u * u + side * (bend + spring), base.y + (h.p.y - base.y) * u};
        const float shimmer = live && ((elapsed / 40 + n) % 4 == 0) ? 0.85f : 0.f;
        c.Line(prev, p, weight, {live ? kDanger : 0u, 0.8f, (n % 2 ? flash : flash - 0.25f) + shimmer});
        prev = p;
    }
}

inline void CoilFist(Canvas c, const CoilHand& h, float hitFlash)
{
    constexpr float S = kScale;
    const float w = (36 + 32 * h.f) * S * (1.f + 0.3f * h.squash);
    const float ht = (24 + 10 * h.f) * S * (1.f - 0.38f * h.squash);
    const Point p{h.p.x, h.p.y + 5.f * h.squash};
    c.At(z::face - z::under).Rect(p, w + 4, ht + 4, {0, 1, -0.7f});
    c.At(z::face).Rect(p, w, ht, {h.tint, 0.9f, (std::max)(hitFlash, 0.9f * h.charge)});
    for (float o : {-1.f, 0.f, 1.f})
        c.At(z::pupil).Rect({p.x + o * (10 + 9 * h.f) * S * (1.f + 0.4f * h.squash), p.y - 5 * S}, 4 * S, 13 * S * (1.f - 0.3f * h.squash), {0, 1, 1});
    if (h.charge > 0.05f) Flash(c.At(z::pupil + z::under), p, (10.f + 18.f * h.charge) * S, {h.tint ? h.tint : kMirror, h.charge, 0.8f});
}

// Light on a clap strike: white on the first frames, re-drawn every 48 ms, and it flickers out.
inline float BoltAlpha(float progress, unsigned elapsed)
{
    if (progress > 0.7f && (elapsed / 32) % 2) return 0.25f;
    return progress > 0.7f ? 0.95f - (progress - 0.7f) * 1.5f : 0.95f;
}

template<class Text>
void DrawCoil(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    constexpr float S = kScale;
    const auto& c = g.coil;
    const auto& core = g.enemies[0];
    const float x = core.x, y = core.y, t = elapsed * 0.001f;
    const bool stag = c.staggered(elapsed);
    const bool angry = g.hull * 2 <= g.maxHull;
    const float flash = elapsed < g.flashUntil ? 1.f : 0.1f;
    const float blink = elapsed % 140 < 70 ? 0.9f : 0.35f;
    const auto fist = Punch(g, elapsed);
    const auto cl = CoilClap(g, elapsed);
    const auto hm = CoilHammer(g, elapsed);
    const auto swp = CoilHaymaker(g, elapsed);
    const auto pose = PoseCoil(g, elapsed);
    const unsigned seed = elapsed / 48;
    const auto palm = [&](const CoilHand& h) { return Point{h.p.x, h.p.y + (12.f + 5.f * h.f) * S}; };

    // 1. Danger and safe marks on the floor (exact gameplay widths).
    const Canvas zone = cv.At(z::zone), halo = cv.At(z::halo);
    if (stag) {
        text(605, 19, "STAGGER", 1);
    } else if (fist.aiming || fist.down) {
        zone.Rect({g.fistX, kDeck}, 2 * kFistRadius, 44, {kDanger, fist.down ? 0.4f : 0.13f, 0});
        halo.Rect({g.fistX, kDeck + 22}, 2 * kFistRadius, 4.5f, {kDanger, fist.down || elapsed % 140 < 70 ? 1.f : 0.38f, 0});
        if (fist.aiming) text(g.fistX, kDeck - 40, "!", 1);
    } else if (cl.active) {
        text(605, 19, cl.inward ? "CLAP" : "SPLIT", 1);
        const float lo = (std::max)(0.f, cl.center - cl.halfSpan), hi = (std::min)(kWidth, cl.center + cl.halfSpan);
        const auto danger = [&](float a, float b) {
            if (b - a <= 4.f) return;
            zone.Rect({(a + b) * 0.5f, kDeck - 2}, b - a, 42, {kDanger, cl.hot ? 0.36f : 0.12f, 0});
            zone.Rect({(a + b) * 0.5f, kDeck + 22}, b - a, cl.hot ? 7.f : 4.5f, {kDanger, cl.hot ? 1.f : blink, cl.hot ? 0.5f : 0.f});
        };
        const auto safe = [&](float a, float b) {
            if (b - a > 12.f) zone.Rect({(a + b) * 0.5f, kDeck + 23}, b - a, 4.f, {kSafe, 0.85f, 0.3f});
        };
        if (cl.inward) { danger(lo, hi); safe(0.f, lo); safe(hi, kWidth); }
        else { safe(lo, hi); danger(0.f, lo); danger(hi, kWidth); }
    } else if (hm.active) {
        text(605, 19, "HAMMER", 1);
        zone.Rect({hm.corridorX, kDeck + 23}, hm.gapHalf * 2.f, 4.5f, {kSafe, 0.9f, 0.3f});
        for (float fx : {hm.leftX, hm.rightX}) {
            zone.Rect({fx, kDeck}, 2 * kFistRadius, 44, {kDanger, hm.down ? 0.42f : 0.14f, 0});
            halo.Rect({fx, kDeck + 22}, 2 * kFistRadius, 4.5f, {kDanger, hm.down ? 1.f : blink, 0});
            if (hm.aiming) text(fx, kDeck - 40, "!", 1);
        }
    } else if (swp.active) {
        text(605, 19, "SWEEP", 1);
        const float lo = (std::min)(swp.startX, swp.endX) - kFistRadius, hi = (std::max)(swp.startX, swp.endX) + kFistRadius;
        zone.Rect({(lo + hi) * 0.5f, kDeck}, hi - lo, 40, {kDanger, swp.sweeping ? 0.24f : 0.11f, 0});
        zone.Rect({(lo + hi) * 0.5f, kDeck + 22}, hi - lo, 4.5f, {kDanger, swp.sweeping ? 1.f : blink, 0});
        if (c.sweepDir > 0) zone.Rect({(hi + kWidth) * 0.5f, kDeck + 23}, (std::max)(0.f, kWidth - hi), 4.5f, {kSafe, 0.85f, 0.3f});
        else zone.Rect({lo * 0.5f, kDeck + 23}, (std::max)(0.f, lo), 4.5f, {kSafe, 0.85f, 0.3f});
        if (swp.aiming) text(swp.startX, kDeck - 40, c.sweepDir > 0 ? ">>>" : "<<<", 1);
        // Scorched track behind the dragged fist.
        if (!swp.aiming) {
            const float from = swp.startX, to = swp.fistX;
            zone.Rect({(from + to) * 0.5f, kDeck + 27}, std::fabs(to - from) + 1.f, 4, {kDanger, 0.55f * (0.3f + 0.7f * swp.extension), -0.3f});
        }
    }

    // 2. Lightning, always from the palms.
    if (cl.active && !stag) {
        const Canvas bolt = cv.At(z::beam);
        const auto& L = pose.hands[0];
        const auto& R = pose.hands[1];
        const float lo = (std::max)(0.f, cl.center - cl.halfSpan), hi = (std::min)(kWidth, cl.center + cl.halfSpan);
        if (cl.warn) {
            // Sparks jump between the palms (or off their backs) while the charge builds.
            if (cl.inward) Bolt(cv.At(z::adds), palm(L), palm(R), 5, 7.f, 3.f, kMirror, seed, 0.5f + 0.5f * cl.progress, 0.5f, false);
            else for (int i = 0; i < 2; ++i) {
                const auto& h = pose.hands[i];
                const float side = i ? 1.f : -1.f;
                Bolt(cv.At(z::adds), {h.p.x + side * 12 * S, h.p.y}, {h.p.x + side * 42 * S, h.p.y + 18 * S}, 3, 6.f, 2.8f, kGold, seed + i * 7, 0.5f + 0.5f * cl.progress, 0.3f, false);
            }
        } else if (cl.hot) {
            const float a = BoltAlpha(cl.progress, elapsed);
            const float heat = cl.progress < 0.2f ? 1.f : 0.3f;
            if (cl.inward) {
                const Point meet = Mix(palm(L), palm(R), 0.5f);
                Bolt(bolt, meet, {cl.center, kFloor - 2}, 7, 11.f, 6.f, kMirror, seed, a, heat, true, 1);
                Bolt(cv.At(z::core), {lo + 6, kFloor - 8}, {hi - 6, kFloor - 8}, 8, 7.f, 3.6f, kDanger, seed + 31, a, heat, false);
                if (cl.progress < 0.45f) Impact(cv.At(z::adds), meet, 34.f, static_cast<unsigned>(cl.progress * kClapFlash), 90, {kMirror, 1, 0.9f});
            } else {
                for (int i = 0; i < 2; ++i) {
                    const float mid = i ? (hi + kWidth) * 0.5f : lo * 0.5f;
                    if ((i ? kWidth - hi : lo) <= 8.f) continue;
                    Bolt(bolt, palm(pose.hands[i]), {mid, kFloor - 2}, 6, 10.f, 5.5f, kMirror, seed + i * 13, a, heat, true, 1);
                    Bolt(cv.At(z::core), {i ? hi + 6 : 6.f, kFloor - 8}, {i ? kWidth - 6 : lo - 6, kFloor - 8}, 6, 6.f, 3.2f, kDanger, seed + 41 + i, a, heat, false);
                    if (cl.progress < 0.3f) Flash(cv.At(z::adds), palm(pose.hands[i]), 20.f, {kMirror, 1, 0.9f});
                }
            }
        }
    }

    // 3. Fists landing: a burst on the floor where each one struck.
    for (const auto& h : pose.hands) {
        if (h.impact < 380 && h.p.y > kDeck - 30 && !(cl.active)) Impact(cv.At(z::adds), {h.p.x, kFloor - 4}, 46.f, h.impact, 380, {kGold, 1, 0.7f});
    }

    // 4. Shockwaves rolling along the deck: a low wave front with a wake.
    for (const auto& sw : g.shocks) {
        if (!sw.on) continue;
        const float dir = sw.dx >= 0 ? 1.f : -1.f;
        cv.At(z::adds - z::under).Line({sw.x - dir * 46.f, kDeck + 10}, {sw.x, kDeck + 10}, 7.f, {kGold, 0.35f, 0.3f});
        cv.At(z::adds).Rect({sw.x, kDeck - 4}, 24 * S, 24 * S, {kGold, 0.85f, 0.5f});
        cv.At(z::addsCore).Rect({sw.x, kDeck + 12}, 34 * S, 6 * S, {kDanger, 1, 0.8f});
        Arc(cv.At(z::addsTop), {sw.x + dir * 4.f, kDeck + 14}, 18.f, tau * 0.5f, tau * 0.5f, 4, 2.5f, {kGold, 0.8f, 0.7f});
    }

    // 5. Poise meter above the head.
    if (c.poiseMax > 0) {
        const float bw = 96 * S;
        const float frac = stag ? 0.f : std::clamp(static_cast<float>(c.poise) / c.poiseMax, 0.f, 1.f);
        cv.At(z::frame).Rect({x, y - 62 * S}, bw, 4.5f * S, {kGold, 0.28f, 0});
        if (frac > 0.f)
            cv.At(z::addsCore).Rect({x - bw * 0.5f + bw * frac * 0.5f, y - 62 * S}, bw * frac, 4.5f * S,
                                    {frac > 0.75f ? kDanger : kGold, 1, frac > 0.75f ? 0.8f : 0.3f});
    }

    // 6. Body: a scope head under a toroid, squatting before a blow and stretching as it lands.
    //    The face is the trace on its screen and it never turns red: a calm sine with a bump
    //    toward the ship, a square wave while a blow winds up, a spike on the strike, a
    //    heartbeat when hurt and broken noise when staggered.
    const float q = pose.crouch;
    const float kx = 1.f + 0.08f * q, ky = 1.f - 0.1f * q, by = y + 5.f * q;
    const auto B = [&](float lx, float ly) { return Point{x + lx * kx, by + ly * ky}; };
    const Plate pl{cv, {{x, by}, 1, 0, kx, ky}};
    const auto D = [](float k) { return z::backing + 1 / 32.f + k / 64.f; }; // stays under the fists
    const float rimFlash = elapsed < g.flashUntil ? 1.f : stag && elapsed % 160 < 80 ? 0.45f : -1.f;
    float wind = 0.f, strike = -1.f;
    for (const auto& h : pose.hands) {
        wind = (std::max)(wind, h.charge);
        if (h.impact < 400) strike = (std::max)(strike, 1.f - h.impact / 400.f);
    }
    if (fist.aiming || hm.aiming || swp.aiming) wind = (std::max)(wind, 0.25f);
    if (cl.warn) wind = (std::max)(wind, cl.progress);
    if (cl.hot) strike = (std::max)(strike, 1.f - cl.progress);
    if (swp.sweeping) strike = (std::max)(strike, 0.6f);
    if (stag) wind = 0.f, strike = -1.f;

    // Toroid on a short mast; arcs leap off it while a blow winds up.
    constexpr int ring = 8;
    std::array<Point, ring> torus{};
    for (int k = 0; k < ring; ++k) torus[k] = {std::cos(k * tau / ring) * 22.f, -53.f + std::sin(k * tau / ring) * 5.5f};
    pl.Edge(D(0), {0, -36}, {0, -48}, 3, {0, 1, -0.2f});
    pl.Hull(D(1), torus, 7, -0.78f);
    pl.Hull(D(2), torus, 3, -0.05f, rimFlash, true);
    pl.Edge(D(3), {-15, -57.5f}, {15, -57.5f}, 1.2f, {0, 1, 0.5f});
    if ((wind > 0.3f || strike > 0.f) && elapsed % 200 < 130) {
        const float a = static_cast<float>(seed % 7) * 2.3f, s = std::cos(a) < 0 ? -1.f : 1.f;
        Bolt(cv.At(z::frame - z::under * 0.5f), B(std::cos(a) * 22, -53), B(s * (34 + 10 * Hash(seed, 3)), -66 - 6 * Hash(seed, 5)), 3, 4.f, 1.5f, kMirror, seed, 0.85f, 0.3f, false);
    }

    constexpr std::array<Point, 8> head{{{-50, -37}, {50, -37}, {60, -27}, {60, 26}, {50, 36}, {-50, 36}, {-60, 26}, {-60, -27}}};
    // Backing under the arms' depth (they hang from its sides) and over the bolts' white core.
    cv.At(z::core).Rect(B(0, 0), 118 * kx, 72 * ky, {0, 1, -0.8f});
    pl.Fill(D(4), head, 6, {0, 1, -0.68f});
    pl.Hull(D(5), head, 3, -0.08f, rimFlash);
    pl.Edge(D(6), {-48, -34.5f}, {48, -34.5f}, 1.2f, {0, 1, 0.3f});
    for (float side : {-1.f, 1.f}) {
        pl.Box(D(6), {side * 66, 0}, 10, 26, {0, 1, -0.74f});
        pl.Box(D(7), {side * 66, -12.4f}, 11.6f, 1.8f, {0, 1, 0.2f});
        pl.Box(D(7), {side * 66, 12.4f}, 11.6f, 1.8f, {0, 1, -0.3f});
        pl.Edge(D(7), {side * 62, -5}, {side * 69, -5}, 1.2f, {0, 1, -0.42f});
        pl.Edge(D(7), {side * 62, 5}, {side * 69, 5}, 1.2f, {0, 1, -0.42f});
        pl.Rivet(D(8), {side * 52, -28});
    }

    // The screen: a dark tube with a faint graticule; the trace is the face.
    constexpr std::array<Point, 8> screen{{{-36, -28}, {36, -28}, {42, -22}, {42, 8}, {36, 14}, {-36, 14}, {-42, 8}, {-42, -22}}};
    pl.Fill(D(11), screen, 4, {0, 1, -0.88f});
    pl.Hull(D(12), screen, 2.2f, -0.22f);
    pl.Box(D(13), {0, -7}, 76, 34, {0, 1, -0.95f});
    for (float k : {-10.f, 10.f}) pl.Box(D(14), {0, -7 + k}, 74, 1, {0, 0.12f});
    for (float k : {-18.f, 0.f, 18.f}) pl.Box(D(14), {k, -7}, 1, 32, {0, 0.1f});
    const float look = std::clamp((g.ship - x) * 0.1f, -28.f, 28.f);
    constexpr int steps = 14;
    std::array<Point, steps + 1> trace{};
    for (int k = 0; k <= steps; ++k) {
        const float xx = -36.f + k * 72.f / steps;
        float v = -2.5f * std::sin(xx * 0.22f - t * 4) - 7.f * std::exp(-((xx - look) / 6) * ((xx - look) / 6));
        if (angry) {
            const float ph = std::fmod(std::fmod(xx + t * 60, 24.f) + 24.f, 24.f);
            v = ph < 3 ? -12.f : ph < 6 ? 8.f : -1.5f * std::sin(xx * 0.5f - t * 6);
        }
        if (wind > 0) v = -(3 + 9 * wind) * (std::sin(xx * (0.25f + 0.35f * wind) - t * 12) < 0 ? -1.f : 1.f);
        if (strike > 0) v = -13 * strike * (std::sin(xx * 0.18f - t * 20) < 0 ? -1.f : 1.f);
        if (stag) v = (std::sin(xx * 3 + t * 30) > 0.97f ? -6.f : 0.f) + 3;
        trace[k] = {xx, -7 + std::clamp(v, -15.f, 15.f)};
    }
    const float lit = elapsed < g.flashUntil ? 1.f : strike > 0 ? 0.4f + 0.5f * strike : stag ? (elapsed % 200 < 100 ? 0.1f : -0.2f) : 0.4f;
    for (int k = 1; k <= steps; ++k) {
        if (stag && (elapsed / 90 + k * 3) % 7 == 0) continue;
        pl.Edge(D(15), trace[k - 1], trace[k], 4.5f, {0, 0.18f});
        pl.Edge(D(16), trace[k - 1], trace[k], 2.2f, {0, 1, lit}, true);
    }
    pl.Box(D(17), trace[steps], 3, 3, {0, 1, 1});

    // Knobs and a speaker grille under the screen.
    pl.Box(D(11), {-30, 25}, 7, 7, {0, 1, -0.3f});
    pl.Box(D(11), {-18, 25}, 7, 7, {0, 1, -0.3f});
    pl.Edge(D(12), {-30, 25}, {-30 + 3 * std::cos(t), 22}, 1.5f, {0, 1, 0.6f});
    pl.Edge(D(12), {-18, 25}, {-18 + 3 * std::cos(look * 0.05f), 22}, 1.5f, {0, 1, 0.6f});
    for (int k = 0; k < 4; ++k) pl.Edge(D(11), {12.f + k * 6, 21}, {12.f + k * 6, 29}, 2, {0, 1, wind > 0 ? -0.4f + wind : -0.42f});
    if (elapsed < g.flashUntil) Flash(cv.At(z::pupil + z::under), {x, by}, 46, {0, Progress(g.flashUntil - elapsed, 65), 1});

    // 7. Arms and fists.
    for (int i = 0; i < 2; ++i) {
        const float side = i ? 1.f : -1.f;
        CoilArm(cv.At(z::hull - z::under), B(side * 66 * S, 0), pose.hands[i], side, flash, elapsed);
        CoilFist(cv, pose.hands[i], 0.f);
    }

    // 8. Dazed: sparks circle the head.
    if (stag && cv.Fits(0, 0, 3)) {
        for (int k = 0; k < 3; ++k) {
            const float a = t * 5.f + k * 2.094f;
            cv.TextBehind({x + std::cos(a) * 40.f, y - 78.f + std::sin(a) * 9.f}, k == 1 ? "+" : "*", {kGold, 0.75f + 0.25f * std::sin(a)});
        }
    }
}

inline void CoilFx(Canvas c, const Game& g, unsigned elapsed)
{
    const unsigned age = elapsed - g.waveAt;
    const bool angry = g.hull * 2 <= g.maxHull;
    const bool stag = g.coil.staggered(elapsed);
    const Canvas bg = c.At(.75f);
    const unsigned accent = stag ? kGold : angry ? kDanger : kMirror;
    // The room answers every discharge and every blow: the busbars flare (staging).
    const auto cl = CoilClap(g, elapsed);
    float surge = cl.hot ? 1.f - cl.progress * 0.6f : 0.f;
    for (const auto& h : PoseCoil(g, elapsed).hands)
        if (h.impact < 260) surge = (std::max)(surge, 1.f - h.impact / 260.f);
    Gradient(c.At(.625f), {kWidth / 2, kHudY + 95}, kWidth, 180, 7, {surge > 0 ? accent : 0u, .06f + .06f * surge}, .005f);

    constexpr const char* labels[] = {"HV-01", "440V", "COIL", "60HZ", "ARC"};
    for (int sideIdx = 0; sideIdx < 2; ++sideIdx) {
        const float dir = sideIdx ? -1.f : 1.f;
        const float edge = sideIdx ? kWidth : 0.f;
        const float railX = edge + dir * 24.f;
        if (!bg.Fits(12, 6)) break;
        bg.Rect({railX, 300.f}, 3.5f, 420.f, {surge > 0 ? accent : 0u, .11f + .25f * surge, .2f * surge});
        bg.Rect({railX + dir * 10.f, 300.f}, 1.5f, 400.f, {0, .07f});
        const unsigned period = angry ? 1850u : 2700u;
        const float u = static_cast<float>((age + sideIdx * 1100u) % period) / static_cast<float>(period);
        const float py = 96.f + u * 408.f;
        const float pAlpha = stag ? .08f : (.18f + .14f * Pulse(age + sideIdx * 700u, 900));
        bg.Rect({railX, py}, 7.f, 26.f, {accent, pAlpha, .35f});
        // A small arc rides the pulse between the rail and its fins.
        if (!stag && (age / 120 + sideIdx) % 3 != 0)
            Bolt(bg, {railX, py - 10.f}, {railX + dir * 22.f, py + 6.f}, 3, 4.f, 1.5f, accent, age / 60 + sideIdx * 17, .3f, 0, false);
        for (int i = 0; i < 5; ++i) {
            const float fy = 128.f + i * 86.f;
            const float p = Pulse(age + i * 310u + sideIdx * 520u, 2600);
            bg.Rect({railX + dir * 8.f, fy}, 18.f, 3.f, {0, .10f + .06f * p});
            bg.Rect({railX + dir * 22.f, fy}, 6.f, 6.f, {accent, .09f + .09f * p + .2f * surge});
            if (bg.Fits(0, 0, 1))
                bg.TextBehind({railX + dir * 56.f, fy}, labels[(i + sideIdx * 2) % 5], {0, .08f + .07f * p});
        }
        const float topY = kHudY + 14.f;
        bg.Line({edge + dir * 4.f, topY + 64.f}, {edge + dir * 136.f, topY}, 2.f, {0, .11f});
        bg.Line({edge + dir * 4.f, topY + 114.f}, {edge + dir * 196.f, topY}, 1.6f, {0, .08f});
        for (int k = 0; k < 3; ++k) {
            const float rx = edge + dir * (44.f + k * 36.f);
            bg.Rect({rx, topY + 12.f + k * 6.f}, 14.f, 3.f, {accent, .12f + .2f * surge});
        }
    }
}

} // namespace art
} // namespace sector
