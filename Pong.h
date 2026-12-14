#pragma once

// Wild Wasteland's pong game on its own layer: the ball, the paddles, the trail and the sparks
// are tiles that move by pixels over the whole field (both columns and the gap between them).
// The player's paddle on the left glides to the cursor's line, the terminal plays the right one,
// faster and smarter the harder the lock. Everything here is pure: the plugin feeds it the court
// size, the time and the cursor, and puts the tiles where View says.

#include "Arcade.h"
#include "ArcadeFeedback.h"
#include "ArcadeGraphics/Effects.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

namespace pong {

// The art helpers' types, pinned (MSVC would take Gdiplus::Point in the preview tools).
using Point = arcade::gfx::Point;
using Ink = arcade::gfx::Ink;

// How the terminal plays, by lock level. The ball's pace is the time it takes to cross the court;
// each paddle hit makes it a little faster, up to the fastest. The terminal's paddle has a top
// speed (court heights a second), a reaction time once the ball comes its way, a chance to read
// the ball's bounces off the walls instead of chasing where the ball is now, a random aim error
// (a share of its reach: above 1 it can miss outright) and a chance to aim for a sharp return
// with its paddle's edge. Sharp returns at speed beat it at every level.
struct Skill {
    float crossSeconds;
    float fastestCrossSeconds;
    float speedup;
    float cpuSpeed;
    unsigned reactMs;
    int predictPercent;
    float aimError;
    int edgePercent;
};

constexpr std::size_t kLevels = 5;
constexpr std::array<Skill, kLevels> kSkills{{
    {1.90f, 0.95f, 1.035f, 0.80f, 330, 0, 1.15f, 0},    // Very Easy
    {1.70f, 0.82f, 1.045f, 0.95f, 270, 30, 1.00f, 10},  // Easy
    {1.50f, 0.72f, 1.055f, 1.05f, 230, 55, 0.92f, 25},  // Average
    {1.35f, 0.64f, 1.060f, 1.15f, 200, 75, 0.86f, 40},  // Hard
    {1.22f, 0.58f, 1.065f, 1.20f, 170, 90, 0.84f, 55},  // Very Hard
}};

constexpr Skill SkillFor(int lockLevel)
{
    return kSkills[static_cast<std::size_t>(std::clamp(lockLevel, 0, static_cast<int>(kLevels) - 1))];
}

// The court in pixels, from the field's size.
struct Court {
    float width = 665.0f;
    float height = 476.0f;
    float ball = 14.0f;
    float paddleWidth = 11.0f;
    float paddleHeight = 86.0f;
    float wall = 5.0f;          // Thickness of the top and bottom walls.
    float youX = 27.0f;         // Centres of the paddles.
    float cpuX = 638.0f;

    float Top() const { return wall + ball / 2; }       // Highest and lowest the ball's centre goes.
    float Bottom() const { return height - wall - ball / 2; }
    float Reach() const { return paddleHeight / 2 + ball / 2; }
    float YouFace() const { return youX + paddleWidth / 2 + ball / 2; }
    float CpuFace() const { return cpuX - paddleWidth / 2 - ball / 2; }
    float Middle() const { return height / 2; }
};

inline Court CourtOf(float width, float height)
{
    Court court;
    court.width = (std::max)(width, 120.0f);
    court.height = (std::max)(height, 80.0f);
    court.ball = (std::max)(std::round(court.height * 0.03f), 6.0f);
    court.paddleWidth = (std::max)(std::round(court.ball * 0.8f), 4.0f);
    court.paddleHeight = std::round(court.height * 0.18f);
    court.wall = (std::max)(std::round(court.ball * 0.35f), 2.0f);
    court.youX = std::round(court.width * 0.04f);
    court.cpuX = court.width - court.youX;
    return court;
}

constexpr float kPi = 3.14159265f;
constexpr float kMaxBounce = 0.96f;          // Steepest return, radians (55 degrees).
constexpr float kPlayerRate = 16.0f;         // The player's paddle closes this share of the gap a second...
constexpr float kPlayerTopSpeed = 3.2f;      // ...but no faster than this many court heights a second.
constexpr unsigned kServeDelayMs = 1000;
constexpr unsigned kEndMs = 2600;            // The win or loss plays this long before the field returns.
constexpr std::size_t kNet = 15;               // Dashes of the net.
constexpr std::size_t kTrail = 14;
constexpr std::size_t kSparks = 24;
constexpr unsigned kTrailMs = 240;           // A trail glyph fades out in this time.
constexpr std::string_view kTrailGlyphs = arcade::kRainGlyphs;

using arcade::Blink;
using arcade::Fade;
using arcade::Uniform;

enum class Event { None, Wall, Hit, PointYou, PointCpu, Over };

struct TrailDot {
    float x = 0;
    float y = 0;
    unsigned at = 0;
    char glyph = 0;    // 0: unused.
};

struct Game {
    Court court;
    Skill skill = kSkills[2];
    unsigned now = 0;
    float ballX = 0;
    float ballY = 0;
    float speedX = 0;       // 0 while waiting for the serve.
    float speedY = 0;
    float you = 0;          // Paddle centres.
    float cpu = 0;
    float cpuTarget = 0;
    float cpuOffset = 0;    // Where on its paddle the terminal means to meet the ball this rally.
    bool cpuReads = false;  // This rally it reads the bounces.
    bool cpuAimed = false;
    unsigned cpuReactAt = 0;
    int points = 3;
    int scoreYou = 0;
    int scoreCpu = 0;
    int serveTo = -1;       // -1 toward the player, +1 toward the terminal.
    unsigned serveAt = 0;
    int winner = 0;         // 1 the player, 2 the terminal.
    unsigned overAt = 0;    // When the win or loss began.
    // Effects.
    arcade::Feedback feedback;
    std::array<TrailDot, kTrail> trail{};
    std::size_t trailNext = 0;
    arcade::Sparks<kSparks> sparks;
    unsigned youHitAt = 0;   // Last time each paddle hit the ball (0 never).
    unsigned cpuHitAt = 0;
    unsigned bounceAt = 0;   // Last time the ball hit anything.
    unsigned goalAt = 0;
    int goalBy = 0;          // 1 the player scored, 2 the terminal.
    unsigned burstsDone = 0; // Fireworks fired after a win.
    // Only for the picture: where the ball last met a wall, each paddle and a goal line.
    unsigned wallAt = 0;
    float wallX = 0;
    int wallSide = 0;        // -1 the top wall, +1 the bottom one.
    float youHitY = 0;
    float cpuHitY = 0;
    float goalY = 0;
};

inline Game Start(unsigned now, Court court, Skill skill, int points)
{
    Game game;
    game.court = court;
    game.skill = skill;
    game.now = now;
    game.points = std::clamp(points, 1, 9);
    game.ballX = court.width / 2;
    game.ballY = court.Middle();
    game.you = game.cpu = game.cpuTarget = court.Middle();
    game.serveAt = now + kServeDelayMs;
    return game;
}

inline float MoveToward(float from, float to, float step)
{
    return to > from + step ? from + step : to < from - step ? from - step : to;
}

// Where the ball's centre will be when it reaches x, bouncing off the walls on the way.
inline float PredictY(const Court& court, float x, float y, float speedX, float speedY, float toX)
{
    if (speedX == 0) return y;
    const float time = (toX - x) / speedX;
    if (time <= 0) return y;
    const float span = court.Bottom() - court.Top();
    float travel = y - court.Top() + speedY * time;
    travel = std::fmod(travel, 2 * span);
    if (travel < 0) travel += 2 * span;
    return court.Top() + (travel <= span ? travel : 2 * span - travel);
}

template <class Random>
void Burst(Game& game, float x, float y, int count, float direction, float spread, float speed, bool hot, Random& random)
{
    arcade::Burst(game.sparks, game.now, x, y, count, direction, spread, speed, hot, random);
}

template <class Random>
void Serve(Game& game, Random& random)
{
    const float pace = game.court.width / game.skill.crossSeconds;
    const float angle = Uniform(random, 0.17f, 0.6f) * (random(2) ? 1.0f : -1.0f);
    game.speedX = pace * static_cast<float>(game.serveTo);
    game.speedY = pace * std::tan(angle);
    if (game.serveTo > 0) game.cpuReactAt = game.now + game.skill.reactMs;
}

// The terminal picks how it meets this rally's ball: its error, a sharp return or not, and
// whether it reads the bounces.
template <class Random>
void PlanCpu(Game& game, Random& random)
{
    const auto& skill = game.skill;
    const float reach = game.court.Reach();
    // A faster ball is harder to meet well: the error grows with the pace over the serve's.
    const float pressure = std::fabs(game.speedX) * skill.crossSeconds / game.court.width;
    game.cpuOffset = Uniform(random, -1.0f, 1.0f) * skill.aimError * (std::max)(pressure, 1.0f) * reach;
    if (static_cast<int>(random(100)) < skill.edgePercent) {
        // Meet the ball off centre so it leaves steep, toward the side away from the player.
        const float away = game.you < game.court.Middle() ? 1.0f : -1.0f;
        game.cpuOffset = -away * reach * Uniform(random, 0.45f, 0.75f) + game.cpuOffset * 0.35f;
    }
    game.cpuReads = static_cast<int>(random(100)) < skill.predictPercent;
    game.cpuAimed = false;
}

inline void MoveCpu(Game& game, float seconds)
{
    const auto& court = game.court;
    const float speed = game.skill.cpuSpeed * court.height;
    if (game.speedX > 0 && game.now >= game.cpuReactAt) {
        if (game.cpuReads) {
            if (!game.cpuAimed) {
                game.cpuTarget = PredictY(court, game.ballX, game.ballY, game.speedX, game.speedY, court.CpuFace()) - game.cpuOffset;
                game.cpuAimed = true;
            }
        } else {
            game.cpuTarget = game.ballY - game.cpuOffset;
        }
        game.cpu = MoveToward(game.cpu, game.cpuTarget, speed * seconds);
    } else if (game.speedX <= 0) {
        // Back toward the middle at an easy pace while the ball is away.
        game.cpu = MoveToward(game.cpu, court.Middle(), speed * 0.45f * seconds);
    }
    const float half = court.paddleHeight / 2;
    game.cpu = std::clamp(game.cpu, court.wall + half, court.height - court.wall - half);
}

// One step of the game. targetY is where the player's paddle should go (the middle of the
// cursor's line), below 0 to hold still.
template <class Random>
Event Step(Game& game, unsigned now, float targetY, Random&& random)
{
    auto& fx = game.feedback;
    fx.BeginFrame();
    const auto& court = game.court;
    float seconds = std::clamp(static_cast<float>(static_cast<int>(now - game.now)) / 1000.0f, 0.0f, 0.05f);
    game.now = now;

    // Sparks fly on and fade even after the game is decided.
    arcade::StepSparks(game.sparks, now, seconds, court.height * 0.9f);
    // The trail's glyphs flicker like the rain.
    for (auto& dot : game.trail) {
        if (dot.glyph && random(6) == 0) dot.glyph = kTrailGlyphs[random(kTrailGlyphs.size())];
    }
    if (game.winner) {
        // Fireworks after a win.
        if (game.winner == 1 && game.burstsDone < 3 && now - game.overAt >= 450 * game.burstsDone) {
            ++game.burstsDone;
            Burst(game, Uniform(random, court.width * 0.2f, court.width * 0.8f), Uniform(random, court.height * 0.2f, court.height * 0.5f),
                  8, 0.0f, 3.1416f, court.height * 0.9f, true, random);
        }
        return Event::None;
    }

    if (targetY >= 0) {
        const float half = court.paddleHeight / 2;
        const float target = std::clamp(targetY, court.wall + half, court.height - court.wall - half);
        const float glide = (target - game.you) * (std::min)(kPlayerRate * seconds, 1.0f);
        game.you = MoveToward(game.you, game.you + glide, kPlayerTopSpeed * court.height * seconds);
        if (std::fabs(target - game.you) < 0.5f) game.you = target;
    }
    if (static_cast<int>(now - game.serveAt) < 0) {
        MoveCpu(game, seconds);
        return Event::None;
    }
    if (game.speedX == 0) {
        Serve(game, random);
        fx.Sound(arcade::sfx::serve);
        PlanCpu(game, random);
    }

    Event event = Event::None;
    const int substeps = (std::max)(1, static_cast<int>(std::ceil(seconds / 0.004f)));
    const float slice = seconds / static_cast<float>(substeps);
    for (int step = 0; step < substeps && event != Event::PointYou && event != Event::PointCpu; ++step) {
        MoveCpu(game, slice);
        float x = game.ballX + game.speedX * slice;
        float y = game.ballY + game.speedY * slice;
        if (y < court.Top() || y > court.Bottom()) {
            const float edge = y < court.Top() ? court.Top() : court.Bottom();
            y = 2 * edge - y;
            game.speedY = -game.speedY;
            game.bounceAt = game.wallAt = now;
            game.wallX = x;
            game.wallSide = edge == court.Top() ? -1 : 1;
            if (event == Event::None) event = Event::Wall;
            fx.Sound(arcade::sfx::wall);
            Burst(game, x, edge + (edge == court.Top() ? -court.ball / 2 : court.ball / 2), 2,
                  edge == court.Top() ? 1.5708f : -1.5708f, 1.0f, court.height * 0.4f, false, random);
        }
        // A paddle meets the ball when its centre crosses the paddle's face within reach.
        const auto meet = [&](float paddle, float face, int side) {
            const float share = (face - game.ballX) / (x - game.ballX);
            const float at = game.ballY + (y - game.ballY) * share;
            if (std::fabs(at - paddle) > court.Reach()) return false;
            const float hit = std::clamp((at - paddle) / court.Reach(), -1.0f, 1.0f);
            const float fastest = court.width / game.skill.fastestCrossSeconds;
            const float pace = (std::min)(std::fabs(game.speedX) * game.skill.speedup, fastest);
            game.speedX = pace * static_cast<float>(-side);
            game.speedY = pace * std::tan(hit * kMaxBounce);
            x = face - (x - face);
            y = at + game.speedY * slice * (1.0f - share);
            y = std::clamp(y, court.Top(), court.Bottom());
            (side < 0 ? game.youHitAt : game.cpuHitAt) = now;
            (side < 0 ? game.youHitY : game.cpuHitY) = at;
            game.bounceAt = now;
            event = Event::Hit;
            fx.Sound(side < 0 ? arcade::sfx::paddle : arcade::sfx::opponent);
            const float speed = pace / fastest;
            if (speed >= .65f) fx.shake.Kick(now, side * (1 + speed), 0, 90);
            Burst(game, face + static_cast<float>(side) * court.ball / 2, at, 4, side < 0 ? 0.0f : 3.1416f, 0.9f,
                  court.height * 0.5f, false, random);
            if (side < 0) {
                game.cpuReactAt = now + game.skill.reactMs;
                PlanCpu(game, random);
            }
            return true;
        };
        if (game.speedX < 0 && game.ballX >= court.YouFace() && x < court.YouFace()) {
            meet(game.you, court.YouFace(), -1);
        } else if (game.speedX > 0 && game.ballX <= court.CpuFace() && x > court.CpuFace()) {
            meet(game.cpu, court.CpuFace(), 1);
        }
        // Leave a trail glyph each time the ball has moved most of its size.
        const auto& last = game.trail[(game.trailNext + kTrail - 1) % kTrail];
        if (!last.glyph || std::hypot(x - last.x, y - last.y) >= court.ball * 0.8f) {
            game.trail[game.trailNext] = {x, y, now, kTrailGlyphs[random(kTrailGlyphs.size())]};
            game.trailNext = (game.trailNext + 1) % kTrail;
        }
        game.ballX = x;
        game.ballY = y;

        const bool cpuScores = x < -court.ball;
        const bool youScore = x > court.width + court.ball;
        if (!cpuScores && !youScore) continue;
        (youScore ? game.scoreYou : game.scoreCpu) += 1;
        game.goalAt = now;
        game.goalBy = youScore ? 1 : 2;
        game.goalY = std::clamp(y, court.Top(), court.Bottom());
        fx.Sound(youScore ? arcade::sfx::point : arcade::sfx::conceded);
        if (youScore) fx.shake.Kick(now, 3, -1, 145);
        else fx.shake.Kick(now, -7, 4, 420);
        Burst(game, youScore ? court.width : 0.0f, std::clamp(y, court.Top(), court.Bottom()), youScore ? 20 : 8,
              youScore ? 3.1416f : 0.0f, 1.1f, court.height * (youScore ? 1.3f : 0.8f), youScore, random);
        game.ballX = court.width / 2;
        game.ballY = court.Middle();
        game.speedX = game.speedY = 0;
        game.serveTo = youScore ? 1 : -1;  // Toward the side that lost the point.
        game.serveAt = now + kServeDelayMs;
        event = youScore ? Event::PointYou : Event::PointCpu;
    }
    if ((event == Event::PointYou || event == Event::PointCpu) && (game.scoreYou >= game.points || game.scoreCpu >= game.points)) {
        game.winner = game.scoreYou >= game.points ? 1 : 2;
        if (game.winner == 2) fx.Sound(arcade::sfx::lost);
        game.overAt = now;
        return Event::Over;
    }
    return event;
}

inline bool Finished(const Game& game)
{
    return game.winner && game.now - game.overAt >= kEndMs;
}

// --- What the tiles show. Positions are centres in court pixels; white mixes the terminal's ink
// toward white (flashes); alpha is the tile's opacity, 0 to 1.

struct Sprite {
    bool on = false;
    float x = 0;
    float y = 0;
    float alpha = 1;
    float white = 0;
    char glyph = 0;
};

struct Scene {
    float shakeX = 0;
    float shakeY = 0;
    Sprite ball;
    Sprite you;
    Sprite cpu;
    Sprite walls;      // Both walls and the net share a look.
    Sprite net;
    std::array<Sprite, kTrail> trail{};
    std::array<Sprite, kSparks> sparks{};
    char scoreYou = '0';
    char scoreCpu = '0';
    float scoreYouAlpha = 1;
    float scoreCpuAlpha = 1;
    std::string banner;  // Empty: no banner.
    float bannerAlpha = 1;
    bool won = false;
    unsigned sinceOver = 0;
    float dim = 1;       // The court powering down after a loss.
};

template <class Random>
Scene View(const Game& game, std::string_view winText, std::string_view loseText, Random&& random)
{
    const auto& court = game.court;
    const unsigned now = game.now;
    Scene scene;
    scene.scoreYou = static_cast<char>('0' + std::clamp(game.scoreYou, 0, 9));
    scene.scoreCpu = static_cast<char>('0' + std::clamp(game.scoreCpu, 0, 9));
    const unsigned sinceGoal = game.goalAt ? now - game.goalAt : ~0u;
    if (game.goalBy == 1) scene.scoreYouAlpha = Blink(sinceGoal);
    if (game.goalBy == 2) scene.scoreCpuAlpha = Blink(sinceGoal);

    scene.walls = {true, 0, 0, 0.8f, game.goalBy == 1 ? Fade(sinceGoal, 450) * 0.9f : 0.0f};
    scene.net = {true, 0, 0, 0.45f, 0.0f};

    // A point against the player shakes the screen and makes their paddle stutter.
    const bool stung = game.goalBy == 2 && sinceGoal < 420;
    game.feedback.shake.Draw(scene, now, court.width, court.height);

    const auto paddle = [&](float x, float y, unsigned hitAt, float away) {
        const unsigned since = hitAt ? now - hitAt : ~0u;
        // A hit flashes the paddle and knocks it back a little.
        return Sprite{true, x + away * Fade(since, 130) * court.paddleWidth * 0.45f, y, 1.0f, Fade(since, 200) * 0.85f};
    };
    scene.you = paddle(court.youX, game.you, game.youHitAt, -1.0f);
    scene.cpu = paddle(court.cpuX, game.cpu, game.cpuHitAt, 1.0f);
    if (stung && random(3) == 0) scene.you.alpha = 0.25f;

    if (!game.winner) {
        const bool waiting = game.speedX == 0;
        const int wait = static_cast<int>(game.serveAt - now);
        // Before a serve the ball blinks in the middle.
        const bool shown = !waiting || (wait < 700 && (wait / 110) % 2 == 0);
        scene.ball = {shown, game.ballX, game.ballY, 1.0f, Fade(game.bounceAt ? now - game.bounceAt : ~0u, 160) * 0.7f};
    }

    for (std::size_t index = 0; index < kTrail; ++index) {
        const auto& dot = game.trail[index];
        const unsigned age = now - dot.at;
        if (!dot.glyph || age >= kTrailMs || game.speedX == 0) continue;
        const float life = Fade(age, kTrailMs);
        scene.trail[index] = {true, dot.x, dot.y, 0.85f * life, life > 0.8f ? 0.45f : 0.0f, dot.glyph};
    }
    for (std::size_t index = 0; index < kSparks; ++index) {
        const auto& spark = game.sparks.items[index];
        if (!spark.life) continue;
        const float life = Fade(now - spark.born, spark.life);
        scene.sparks[index] = {true, spark.x, spark.y, life, life * 0.7f, spark.glyph};
    }

    if (game.winner) {
        const unsigned since = now - game.overAt;
        const bool won = game.winner == 1;
        scene.won = won;
        scene.sinceOver = since;
        const std::string_view text = won ? winText : loseText;
        scene.banner.assign(text);
        if (won) {
            scene.you.white = (std::max)(scene.you.white, 0.5f + 0.4f * std::sin(static_cast<float>(since) / 90.0f));
        } else {
            // The screen powers down: the court fades, the banner glitches.
            const float dim = (std::max)(0.2f, 1.0f - static_cast<float>(since) / 900.0f);
            scene.dim = dim;
            scene.you.alpha *= dim;
            scene.cpu.alpha *= dim;
            scene.walls.alpha *= dim;
            scene.net.alpha *= dim;
            const int chance = since < 600 ? 30 : 6;
            for (auto& glyph : scene.banner) {
                if (glyph != ' ' && static_cast<int>(random(100)) < chance) glyph = kTrailGlyphs[random(kTrailGlyphs.size())];
            }
            if (since < 600 && random(4) == 0) scene.bannerAlpha = 0.35f;
        }
    }
    return scene;
}

// How the court is framed. Fullscreen draws its own pause hint (the header is hidden) and fills
// the surface's free strips on each side of the court (margin, in court pixels) with rails.
struct Chrome {
    bool full = false;
    std::string_view pause;
    float margin = 0;
};

// Depths: larger draws closer. The play's pieces sit above every decoration.
namespace depth {
constexpr float grid = 1.5f, lines = 1.75f, rail = 2.f, glow = 2.5f, streak = 2.75f, body = 3.f, bodyTop = 3.125f,
                ball = 3.25f, ballCore = 3.375f, fx = 3.5f, veil = 4.5f;
}

// The scene in the arcade's pool. The play's pieces go in first (walls, net, paddles, ball,
// scores, banner) so they always fit; then the court's dressing, each part only when the pool
// has room for all of it.
inline arcade::Frame Draw(const Game& game, const Scene& scene, const Chrome& chrome = {})
{
    using namespace arcade::gfx;
    const auto& court = game.court;
    const float W = court.width, H = court.height, u = H / 476.0f;
    const float pw = court.paddleWidth, ph = court.paddleHeight, ball = court.ball;
    const unsigned now = game.now;
    arcade::Frame frame;
    arcade::Painter painter{frame};
    frame.shakeX = scene.shakeX;
    frame.shakeY = scene.shakeY;
    const Canvas canvas{painter};
    // The dressing always leaves the pool's last slot free.
    const auto room = [&](std::size_t boxes, std::size_t beams, std::size_t glyphs = 0) {
        return canvas.Fits(boxes + 1, beams + 1, glyphs ? glyphs + 1 : 0);
    };
    const auto rect = [&](float z, float x, float y, float w, float h, float alpha, float light = 0.0f) {
        canvas.At(z).Rect({x, y}, w, h, {0u, alpha, light});
    };
    for (const auto& dot : scene.trail) painter.AddBack({dot.on, dot.x, dot.y, dot.alpha, dot.white, std::string(1, dot.glyph)});
    for (const auto& spark : scene.sparks) painter.AddBack({spark.on, spark.x, spark.y, spark.alpha, spark.white, std::string(1, spark.glyph)});
    if (scene.won) {
        arcade::DrawConnectTransition(painter, W, H, scene.sinceOver, scene.banner);
        return frame;
    }
    const float dim = scene.dim;
    const bool lost = game.winner == 2;

    // --- The play.
    // Walls in segments; the stretch the ball just hit flashes.
    constexpr int kSegments = 20;
    const float segment = W / kSegments;
    const float wallFlash = game.wallAt ? Fade(now - game.wallAt, 260) : 0.0f;
    for (const int side : {-1, 1}) {
        const float y = side < 0 ? court.wall / 2 : H - court.wall / 2;
        for (int i = 0; i < kSegments; ++i) {
            const float x = (static_cast<float>(i) + 0.5f) * segment;
            float white = scene.walls.white;
            if (side == game.wallSide && wallFlash > 0) {
                const float gap = std::fabs(x - game.wallX) / segment;
                white = (std::max)(white, wallFlash * std::clamp(1.2f - gap * 0.5f, 0.0f, 1.0f));
            }
            rect(depth::lines, x, y, segment - 2 * u, court.wall, scene.walls.alpha, white);
        }
    }
    // The net; the dash beside a crossing ball lights.
    const float dash = H / static_cast<float>(kNet * 2);
    const bool crossing = scene.ball.on && std::fabs(scene.ball.x - W / 2) < ball * 2.5f;
    for (std::size_t index = 0; index < kNet; ++index) {
        const float y = std::round((static_cast<float>(index) * 2 + 1.0f) * dash);
        const bool lit = crossing && std::fabs(y - scene.ball.y) < dash;
        rect(depth::lines, std::round(W / 2), y, (std::max)(court.wall * 0.7f, 2.0f), std::round(dash),
             lit ? (std::min)(1.0f, scene.net.alpha * 2) : scene.net.alpha, lit ? 0.6f : scene.net.white);
    }
    rect(depth::body, scene.you.x, scene.you.y, pw, ph, scene.you.alpha, scene.you.white);
    rect(depth::body, scene.cpu.x, scene.cpu.y, pw, ph, scene.cpu.alpha, scene.cpu.white);
    if (scene.ball.on) rect(depth::ball, scene.ball.x, scene.ball.y, ball, ball, scene.ball.alpha, scene.ball.white);
    const float scoreY = court.wall + H * 0.055f;
    painter.AddLabel({true, W / 4, scoreY, scene.scoreYouAlpha, std::string(1, scene.scoreYou)});
    painter.AddLabel({true, W * 3 / 4, scoreY, scene.scoreCpuAlpha, std::string(1, scene.scoreCpu)});
    painter.AddLabel({!scene.banner.empty(), W / 2, H / 2, scene.bannerAlpha, scene.banner});
    if (chrome.full && !game.winner && !chrome.pause.empty()) {
        painter.AddFront({true, W - 84 * u, court.wall + 15 * u, 0.6f, 0.0f, std::string(chrome.pause), 0u, 3,
                          {150 * u, 22 * u}});
    }

    // --- The dressing.
    const float inner = H - 2 * court.wall;
    // A faint floor grid with one slow scan rolling down it.
    if (room(26, 0)) {
        for (int i = 1; i < 16; ++i) {
            if (i != 8) rect(depth::grid, W * static_cast<float>(i) / 16, H / 2, u, inner, 0.045f * dim);
        }
        for (int j = 1; j < 10; ++j) rect(depth::grid, W / 2, H * static_cast<float>(j) / 10, W, u, 0.045f * dim);
        const float scan = court.wall + inner * static_cast<float>(now % 4800) / 4800.0f;
        rect(depth::grid, W / 2, scan, W, 4 * u, 0.05f * dim);
        rect(depth::grid, W / 2, scan, W, 14 * u, 0.025f * dim);
    }
    // The centre circle.
    if (room(0, 40)) Ring(canvas.At(depth::lines), {W / 2, H / 2}, H * 0.17f, 1.5f * u, {0u, 0.14f * dim}, 28);
    if (room(0, 12)) Ring(canvas.At(depth::lines), {W / 2, H / 2}, H * 0.035f, 1.5f * u, {0u, 0.22f * dim}, 12);
    // Goal mouths with a ruler; the side just scored on flashes.
    if (room(24, 0)) {
        for (const int side : {-1, 1}) {
            const float x = side < 0 ? 1.5f * u : W - 1.5f * u;
            rect(depth::lines, x, H / 2, 2 * u, inner, 0.3f * dim);
            for (int k = 1; k < 12; ++k) {
                rect(depth::lines, x - static_cast<float>(side) * 4 * u, court.wall + inner * static_cast<float>(k) / 12,
                     7 * u, 1.5f * u, (k == 6 ? 0.5f : 0.28f) * dim);
            }
        }
    }
    const unsigned sinceGoal = game.goalAt ? now - game.goalAt : ~0u;
    if (game.goalBy && sinceGoal < 700 && room(7, 10)) {
        const float edge = game.goalBy == 1 ? W : 0.0f;
        const float inward = game.goalBy == 1 ? -1.0f : 1.0f;
        const float flash = Fade(sinceGoal, 700), grow = EaseOut(Progress(sinceGoal, 700));
        const float strip = W * 0.012f;
        for (int k = 0; k < 6; ++k) {
            rect(depth::glow, edge + inward * (static_cast<float>(k) + 0.5f) * strip, H / 2, strip, inner,
                 0.32f * flash * (1.0f - static_cast<float>(k) / 6.0f), 0.3f);
        }
        const float reach = W * 0.6f * grow;
        rect(depth::fx, edge + inward * reach / 2, game.goalY, reach, 3 * u, flash, 0.7f);
        if (room(0, 10)) Arc(canvas.At(depth::fx), {edge, game.goalY}, H * (0.05f + 0.25f * grow), inward > 0 ? -kPi / 2 : kPi / 2, kPi,
            10, 2.5f * u, {0u, 0.8f * flash, 0.5f});
    }
    // Each paddle: a soft glow, a dark groove, bright ends, a lit face, its rail and the ripple
    // where it last met the ball.
    const auto paddle = [&](const Sprite& sprite, float toward, unsigned hitAt, float hitY) {
        const float x = sprite.x, y = sprite.y, alpha = sprite.alpha;
        if (room(8, 0)) {
            rect(depth::glow, x, y, pw * 2.6f, ph + pw * 0.8f, 0.07f * alpha);
            rect(depth::bodyTop, x, y, pw * 0.34f, ph - pw * 1.8f, 0.85f * alpha, -0.6f);
            for (const float end : {-1.0f, 1.0f}) {
                rect(depth::bodyTop, x, y + end * (ph / 2 - pw * 0.35f), pw, pw * 0.7f, alpha, (std::max)(sprite.white, 0.4f));
            }
            rect(depth::bodyTop, x + toward * (pw / 2 - u), y, 1.5f * u, ph * 0.78f, 0.7f * alpha, 0.6f);
            const float railX = toward > 0 ? court.youX : court.cpuX;
            rect(depth::rail, railX, H / 2, u, inner - 6 * u, 0.08f * dim);
            for (const float end : {-1.0f, 1.0f}) rect(depth::rail, railX, H / 2 + end * (inner / 2 - 3 * u), pw * 1.6f, 1.5f * u, 0.25f * dim);
        }
        const unsigned since = hitAt ? now - hitAt : ~0u;
        if (since < 280) {
            const float p = Progress(since, 280);
            if (room(0, 8)) Arc(canvas.At(depth::fx), {x + toward * pw / 2, hitY}, ball * (0.8f + 2.4f * EaseOut(p)),
                toward > 0 ? -kPi / 2 : kPi / 2, kPi, 8, 2 * u, {0u, 0.8f * (1 - p), 0.5f});
        }
    };
    paddle(scene.you, 1.0f, game.youHitAt, game.youHitY);
    paddle(scene.cpu, -1.0f, game.cpuHitAt, game.cpuHitY);
    // The ball: a halo, a streak as long as it is fast, a hot centre.
    if (scene.ball.on && room(3, 2)) {
        const float bx = scene.ball.x, by = scene.ball.y, alpha = scene.ball.alpha;
        rect(depth::glow, bx, by, ball * 2.6f, ball * 2.6f, 0.08f * alpha);
        rect(depth::glow, bx, by, ball * 1.7f, ball * 1.7f, 0.18f * alpha);
        const float speed = std::hypot(game.speedX, game.speedY);
        if (speed > 1.0f && !game.winner) {
            const float share = std::clamp(std::fabs(game.speedX) * game.skill.fastestCrossSeconds / W, 0.0f, 1.0f);
            const Point dir{game.speedX / speed, game.speedY / speed};
            const float length = ball * (1.2f + 3.4f * share);
            canvas.At(depth::streak).Line({bx - dir.x * length, by - dir.y * length}, {bx - dir.x * ball * 0.3f, by - dir.y * ball * 0.3f},
                                          ball * 0.6f, {0u, 0.26f * (0.5f + 0.5f * share), 0.2f});
            canvas.At(depth::streak).Line({bx - dir.x * length * 0.6f, by - dir.y * length * 0.6f}, {bx, by}, ball * 0.25f,
                                          {0u, 0.5f, 0.7f});
        }
        rect(depth::ballCore, bx, by, ball * 0.42f, ball * 0.42f, 0.9f * alpha, 0.85f);
    }
    // Before a serve: a ring closes on the ball and chevrons march toward the side it goes.
    const int wait = static_cast<int>(game.serveAt - now);
    if (!game.winner && game.speedX == 0 && wait > 0 && wait <= static_cast<int>(kServeDelayMs)) {
        const float p = 1.0f - static_cast<float>(wait) / static_cast<float>(kServeDelayMs);
        const Point middle{W / 2, court.Middle()};
        if (room(0, 16)) Ring(canvas.At(depth::fx), middle, ball * (1.1f + 3.2f * (1 - p)), 1.5f * u, {0u, 0.3f + 0.4f * p, 0.3f}, 16);
        if (room(0, 6)) {
            const float to = static_cast<float>(game.serveTo), half = ball * 0.45f;
            for (int k = 0; k < 3; ++k) {
                const float x = middle.x + to * (ball * 2.4f + static_cast<float>(k) * ball * 1.1f);
                const Ink ink{0u, 0.2f + 0.6f * Pulse(now + 600 - static_cast<unsigned>(k) * 150, 600), 0.3f};
                canvas.At(depth::fx).Line({x - to * half, middle.y - half}, {x, middle.y}, 2 * u, ink);
                canvas.At(depth::fx).Line({x - to * half, middle.y + half}, {x, middle.y}, 2 * u, ink);
            }
        }
    }
    // Points to win, as pips under each score.
    if (room(static_cast<std::size_t>(2 * game.points), 0)) {
        for (const int side : {0, 1}) {
            const int scored = side ? game.scoreCpu : game.scoreYou;
            const float alpha = side ? scene.scoreCpuAlpha : scene.scoreYouAlpha;
            const float centre = side ? W * 3 / 4 : W / 4;
            for (int i = 0; i < game.points; ++i) {
                const float x = centre + (static_cast<float>(i) - static_cast<float>(game.points - 1) / 2) * 13 * u;
                const bool lit = i < scored;
                rect(depth::lines, x, scoreY + 24 * u, 7 * u, 7 * u, (lit ? 0.9f * (i == scored - 1 ? alpha : 1.0f) : 0.18f) * dim,
                     lit ? 0.3f : 0.0f);
            }
        }
    }
    // Fullscreen: rails in the strips beside the court, a pulse running down each.
    if (chrome.margin >= 6 * u && room(26, 0)) {
        for (const int side : {-1, 1}) {
            const float x = side < 0 ? -chrome.margin / 2 : W + chrome.margin / 2;
            rect(depth::rail, x, H / 2, 1.5f * u, H * 0.9f, 0.22f);
            for (int k = 1; k < 12; ++k) rect(depth::rail, x, H * static_cast<float>(k) / 12, chrome.margin * 0.45f, 1.2f * u, 0.25f);
            const float run = static_cast<float>((now + (side < 0 ? 0u : 1500u)) % 3000) / 3000.0f;
            rect(depth::fx, x, H * (0.05f + 0.9f * run), 2.5f * u, 14 * u, 0.6f, 0.5f);
        }
    }
    // After a loss the picture collapses to a line, then a dot, like a tube switching off.
    const unsigned sinceOver = game.winner ? now - game.overAt : 0u;
    if (lost && sinceOver >= 300 && sinceOver < 1100) {
        const float p = Progress(sinceOver - 300, 800);
        rect(depth::veil, W / 2, H / 2, W * (1 - EaseOut(p)) + 4 * u, 3 * u * (1 - p) + 1.5f * u, 0.9f * (1 - p * 0.6f), 0.85f);
        if (p > 0.7f) rect(depth::veil, W / 2, H / 2, 6 * u, 6 * u, 1 - p, 1.0f);
    }
    return frame;
}

}  // namespace pong
