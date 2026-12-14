#pragma once
#include <algorithm>
#include <cmath>

namespace arcade::gfx {

// Elapsed times are unsigned differences from the simulation clock, including on wrap.
inline float Progress(unsigned age, unsigned duration)
{
    return age >= duration ? 1.f : static_cast<float>(age)/duration;
}

inline float Smooth(float u)
{
    u = std::clamp(u,0.f,1.f);
    return u*u*(3.f-2.f*u);
}

inline float EaseOut(float u)
{
    const float left = 1.f - std::clamp(u,0.f,1.f);
    return 1.f-left*left;
}

inline float Pulse(unsigned age, unsigned period)
{
    return period ? .5f-.5f*std::cos(6.28318530718f*(age%period)/period) : 0.f;
}

// Repeatable noise in [0, 1] for stateless decoration (never the play's random numbers).
inline float Noise(unsigned a, unsigned b)
{
    unsigned h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2));
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return static_cast<float>(h % 10007u) / 10006.f;
}

} // namespace arcade::gfx
