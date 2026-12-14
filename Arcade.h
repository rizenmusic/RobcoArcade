#pragma once

// Wild Wasteland's arcade games share one pool of pieces on our layer (takeover.xml, sth_arcade):
// solid boxes, beams (boxes turned to any angle), glyphs in the terminal's ink behind and in front
// of the boxes, and a few large labels in the menu's own colour. A game fills a Frame each frame; the plugin puts the pool's
// tiles where it says and hides the rest. The v24 layer also permits rotated foreground boxes.
// Everything here is pure; positions are in pixels of the court (the whole field).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

namespace arcade {

// The pool's size; takeover.xml has exactly this many of each.
constexpr std::size_t kBoxes = 240;
constexpr std::size_t kBeams = 192;       // Turned boxes, under the boxes (lasers, darts, outlines, rings).
constexpr std::size_t kBackGlyphs = 56;   // Under the boxes (trails, sparks).
constexpr std::size_t kFrontGlyphs = 16;  // Over the boxes (the player's core, readouts, pickups, 4 perk cards).
constexpr std::size_t kLabels = 4;        // Font 1 in the menu's colour (scores, banners).

// A zero RGB override keeps the terminal's ink. Otherwise use 0xRRGGBB.
// `white` mixes the colour toward white; below zero it mixes toward black instead, which gives an
// opaque dim shade of the ink (no alpha piling up where pieces overlap).
// Boxes can also turn on the foreground layer, above the background beams.
struct Box {
    bool on = false;
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
    float alpha = 1;
    float white = 0;
    unsigned rgb = 0;
    float angle = 0;
    float depth = 3.f; // takeover.xml defaults. Larger depths draw closer to the viewer.
};

// A box turned by `angle` (radians, from the x axis toward +y, i.e. clockwise on screen) about its
// centre: `length` along the angle, `thick` across it.
struct Beam {
    bool on = false;
    float x = 0;
    float y = 0;
    float length = 0;
    float thick = 0;
    float angle = 0;
    float alpha = 1;
    float white = 0;
    unsigned rgb = 0;
    float depth = 2.f;
};

// Optional bounds in screen pixels. Fit the actual font quads without stretching
// the letters or enlarging a short string.
struct TextFit {
    float width = 0, height = 0;
    float Scale(float w, float h) const {
        if (width <= 0 || height <= 0 || !(w > 0 && h > 0)) return 1.f;
        return (std::min)({1.f, width / w, height / h});
    }
};

// A glyph or a short string of the terminal's font, centred on its point.
struct Glyph {
    bool on = false;
    float x = 0;
    float y = 0;
    float alpha = 1;
    float white = 0;
    std::string text;
    unsigned rgb = 0;
    int font = 5;  // 5 = Fixedsys terminal; 3 = Glow_Monofonto_Medium (compact).
    TextFit fit{};
};

// A label in the menu's font 1 and colour, centred on its point.
struct Label {
    bool on = false;
    float x = 0;
    float y = 0;
    float alpha = 1;
    std::string text;
};

struct Frame {
    float shakeX = 0;
    float shakeY = 0;
    std::array<Box, kBoxes> boxes{};
    std::array<Beam, kBeams> beams{};
    std::array<Glyph, kBackGlyphs> back{};
    std::array<Glyph, kFrontGlyphs> front{};
    std::array<Label, kLabels> labels{};
};

// Adds pieces in order; the ones past the pool's end are dropped.
struct Painter {
    Frame& frame;
    std::size_t boxes = 0;
    std::size_t beams = 0;
    std::size_t back = 0;
    std::size_t front = 0;
    std::size_t labels = 0;

    void AddBox(const Box& box)
    {
        if (box.on && boxes < kBoxes) frame.boxes[boxes++] = box;
    }
    void AddBeam(const Beam& beam)
    {
        if (beam.on && beams < kBeams) frame.beams[beams++] = beam;
    }
    // A beam from one point to another.
    void AddSegment(float fromX, float fromY, float toX, float toY, float thick, float alpha, float white)
    {
        const float length = std::hypot(toX - fromX, toY - fromY);
        if (length < 0.5f) return;
        AddBeam({true, (fromX + toX) / 2, (fromY + toY) / 2, length, thick, std::atan2(toY - fromY, toX - fromX),
                 alpha, white});
    }
    void AddBack(const Glyph& glyph)
    {
        if (glyph.on && back < kBackGlyphs) frame.back[back++] = glyph;
    }
    void AddFront(const Glyph& glyph)
    {
        if (glyph.on && front < kFrontGlyphs) frame.front[front++] = glyph;
    }
    void AddLabel(const Label& label)
    {
        if (label.on && labels < kLabels) frame.labels[labels++] = label;
    }
};

// Moves every piece by (dx, dy): a game drawn in its court's pixels, placed in a larger surface.
inline void Shift(Frame& frame, float dx, float dy)
{
    for (auto& box : frame.boxes) box.x += dx, box.y += dy;
    for (auto& beam : frame.beams) beam.x += dx, beam.y += dy;
    for (auto& glyph : frame.back) glyph.x += dx, glyph.y += dy;
    for (auto& glyph : frame.front) glyph.x += dx, glyph.y += dy;
    for (auto& label : frame.labels) label.x += dx, label.y += dy;
}

// A court with the field's proportions (665 x 476), as large as fits the surface; Pong and
// Decrypt keep their balance at any size because everything in them scales with the court.
struct Fitted { float width, height, x, y; };
inline Fitted FitField(float width, float height)
{
    const float scale = (std::min)(width / 665.0f, height / 476.0f);
    const float w = std::floor(665.0f * scale), h = std::floor(476.0f * scale);
    return {w, h, std::floor((width - w) / 2), std::floor((height - h) / 2)};
}

// --- Helpers the games share.

// The Matrix's rain alphabet (trails, decoding banners) and the sparks' glyphs.
constexpr std::string_view kRainGlyphs = "0123456789:=*+-<>";
constexpr std::string_view kSparkGlyphs = "*+.'`,";

// Random(n) returns a value in [0, n).
template <class Random>
float Uniform(Random& random, float low, float high)
{
    return low + (high - low) * static_cast<float>(random(1001)) / 1000.0f;
}

inline float Fade(unsigned since, unsigned length)
{
    return since >= length ? 0.0f : 1.0f - static_cast<float>(since) / static_cast<float>(length);
}

// Something that just changed blinks three times.
inline float Blink(unsigned since)
{
    return since < 720 && (since / 120) % 2 == 0 ? 0.25f : 1.0f;
}

template <class Random>
char RainGlyph(Random& random)
{
    return kRainGlyphs[random(kRainGlyphs.size())];
}

// A text that decodes from rain glyphs letter by letter, `since` after it began.
template <class Random>
std::string Decoding(std::string_view text, unsigned since, Random& random)
{
    std::string shown(text);
    for (std::size_t index = 0; index < shown.size(); ++index) {
        if (shown[index] != ' ' && since < 250 + 70 * index) shown[index] = RainGlyph(random);
    }
    return shown;
}

// A text that glitches: some of its letters turn to rain, often at first, rarely later.
template <class Random>
std::string Glitching(std::string_view text, unsigned since, Random& random)
{
    std::string shown(text);
    const int chance = since < 600 ? 30 : 6;
    for (auto& glyph : shown) {
        if (glyph != ' ' && static_cast<int>(random(100)) < chance) glyph = RainGlyph(random);
    }
    return shown;
}

// The part of the line through (x, y) in direction `angle` inside the box [left, right] x [top,
// bottom]: its ends as distances along the line from (x, y). False when the line misses the box.
inline bool ClipLine(float x, float y, float angle, float left, float top, float right, float bottom, float& from,
                     float& to)
{
    const float directions[2] = {std::cos(angle), std::sin(angle)};
    const float starts[2] = {x, y};
    const float lows[2] = {left, top};
    const float highs[2] = {right, bottom};
    from = -1e6f;
    to = 1e6f;
    for (int axis = 0; axis < 2; ++axis) {
        if (std::fabs(directions[axis]) < 1e-6f) {
            if (starts[axis] < lows[axis] || starts[axis] > highs[axis]) return false;
            continue;
        }
        float enter = (lows[axis] - starts[axis]) / directions[axis];
        float leave = (highs[axis] - starts[axis]) / directions[axis];
        if (enter > leave) std::swap(enter, leave);
        from = (std::max)(from, enter);
        to = (std::min)(to, leave);
    }
    return to > from;
}

// How far (x, y) is from the line through (lineX, lineY) in direction `angle`.
inline float LineDistance(float x, float y, float lineX, float lineY, float angle)
{
    return std::fabs((x - lineX) * std::sin(angle) - (y - lineY) * std::cos(angle));
}

// Sparks fly from a point, slow down, fall and fade.
struct Spark {
    float x = 0;
    float y = 0;
    float speedX = 0;
    float speedY = 0;
    unsigned born = 0;
    unsigned life = 0;  // 0: unused.
    char glyph = '*';
};

template <std::size_t N>
struct Sparks {
    std::array<Spark, N> items{};
    std::size_t next = 0;
};

// `count` sparks from (x, y) in `direction` (radians) +- spread, up to `speed` pixels a second;
// hot ones live longer.
template <std::size_t N, class Random>
void Burst(Sparks<N>& sparks, unsigned now, float x, float y, int count, float direction, float spread, float speed,
           bool hot, Random& random, std::string_view glyphs = kSparkGlyphs)
{
    for (int index = 0; index < count; ++index) {
        auto& spark = sparks.items[sparks.next];
        sparks.next = (sparks.next + 1) % N;
        const float angle = direction + Uniform(random, -spread, spread);
        const float pace = speed * Uniform(random, 0.35f, 1.0f);
        spark = {x, y, std::cos(angle) * pace, std::sin(angle) * pace, now,
                 static_cast<unsigned>(Uniform(random, 280.0f, 620.0f)) + (hot ? 200u : 0u),
                 glyphs[random(glyphs.size())]};
    }
}

// Moves the sparks on by `seconds`; `gravity` in pixels a second squared.
template <std::size_t N>
void StepSparks(Sparks<N>& sparks, unsigned now, float seconds, float gravity)
{
    const float drag = 1.0f - (std::min)(seconds * 2.5f, 1.0f);
    for (auto& spark : sparks.items) {
        if (!spark.life) continue;
        if (now - spark.born >= spark.life) {
            spark.life = 0;
            continue;
        }
        spark.x += spark.speedX * seconds;
        spark.y += spark.speedY * seconds;
        spark.speedX *= drag;
        spark.speedY = spark.speedY * drag + gravity * seconds;
    }
}

template <std::size_t N>
void DrawSparks(const Sparks<N>& sparks, unsigned now, Painter& painter)
{
    for (const auto& spark : sparks.items) {
        if (!spark.life) continue;
        const float life = Fade(now - spark.born, spark.life);
        painter.AddBack({true, spark.x, spark.y, life, life * 0.7f, std::string(1, spark.glyph)});
    }
}

// Shared victory handoff while the stock terminal connects during HMS_FINISHED (~3 seconds):
// opening bracket frame, title, "CONNECTING..." -> "ACCESS GRANTED", and a 16-segment bar.
inline void DrawConnectTransition(Painter& painter, float width, float height, unsigned age,
                                  std::string_view title, unsigned rgb = 0,
                                  std::string_view extra = {}, unsigned extraRgb = 0)
{
    const float sx = width / 665.0f;
    const float sy = height / 476.0f;
    const float cx = 332.5f;
    const float open = 1.0f - Fade(age, 360);
    const auto box = [&](float x, float y, float w, float h, float white, float alpha, unsigned color, float depth = 3.f) {
        if (alpha > 0.0f) painter.AddBox({true, x * sx, y * sy, w * sx, h * sy, alpha, white, color, 0.f, depth});
    };
    // The full-screen flash sits behind the progress bar and rails. End caps overlap the rails.
    box(cx, 238.0f, 665.0f, 476.0f, rgb ? 0.25f : 1.0f, 0.38f * Fade(age, 280), rgb, 2.75f);
    for (float s : {-1.0f, 1.0f}) {
        box(cx, 231.0f + s * 96.0f, 12.0f + 420.0f * open, 2.0f, 0.45f, 0.8f, rgb);
        for (float side : {-1.0f, 1.0f}) {
            box(cx + side * (6.0f + 210.0f * open), 231.0f + s * 88.0f, 3.0f, 18.0f, 0.6f, 1.0f, rgb, 3.25f);
        }
    }
    painter.AddLabel({true, width / 2.0f, 203.0f * sy, 1.0f, std::string(title)});
    const bool linked = age >= 2350;
    painter.AddFront({true, width / 2.0f, 252.0f * sy, open, 0.45f,
                      linked ? "ACCESS GRANTED" : "CONNECTING...", rgb});
    for (int i = 0; i < 16; ++i) {
        const bool lit = age >= 250u + 140u * static_cast<unsigned>(i);
        box(cx + (static_cast<float>(i) - 7.5f) * 19.0f, 293.0f, 14.0f, 7.0f,
            lit ? 0.4f : 0.0f, lit ? 1.0f : 0.18f, rgb);
    }
    if (!extra.empty()) {
        painter.AddFront({true, width / 2.0f, 354.0f * sy, open, 0.25f, std::string(extra), extraRgb ? extraRgb : rgb});
    }
}

}  // namespace arcade
