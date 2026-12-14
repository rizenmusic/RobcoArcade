#pragma once

// The interface tile shader has a vertex-colour variant, TILE1002.pso, that the stock game
// compiles as:
//     texld r0, t0, s0
//     mul r1.xyz, r0, c0      // RGB = texture * tint
//     mul r1.w, r0.w, v0.w    // alpha = texture alpha * vertex alpha
// Vertex RGB is dropped, so one glyph cannot get its own colour. The replacement below is the
// same program with RGB also multiplied by the vertex colour. The only stock user of this
// variant is the Pip-Boy local map, whose vertex colours are white (1, 1, 1, fog), so it
// renders the same.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace tile_shader {

// Instruction tokens of the stock TILE1002.pso with comment blocks removed. Packages 002-013
// (ps_2_0 era) and 014-019 differ only in their comment blocks.
inline constexpr std::uint32_t kStockVertexColor[] = {
    0xFFFF0201, 0x0200001F, 0x80000000, 0xB0030000, 0x0200001F, 0x80000000, 0x900F0000,
    0x0200001F, 0x90000000, 0xA00F0800, 0x03000042, 0x800F0000, 0xB0E40000, 0xA0E40800,
    0x03000005, 0x80070001, 0x80E40000, 0xA0E40000, 0x03000005, 0x80080001, 0x80FF0000,
    0x90FF0000, 0x02000001, 0x800F0800, 0x80E40001, 0x0000FFFF};

// fxc -T ps_2_0 of:
//     float4 t = tex2D(Src0, uv);
//     return float4(t.rgb * TintColor.rgb * vc.rgb, t.a * vc.a);
// which is: texld r0, t0, s0 / mul r0.xyz, r0, c0 / mul r1, r0, v0 / mov oC0, r1
inline constexpr std::uint32_t kPerGlyphRgb[] = {
    0xFFFF0200, 0x0200001F, 0x80000000, 0xB0030000, 0x0200001F, 0x80000000, 0x900F0000,
    0x0200001F, 0x90000000, 0xA00F0800, 0x03000042, 0x800F0000, 0xB0E40000, 0xA0E40800,
    0x03000005, 0x80070000, 0x80E40000, 0xA0E40000, 0x03000005, 0x800F0001, 0x80E40000,
    0x90E40000, 0x02000001, 0x800F0800, 0x80E40001, 0x0000FFFF};

// Drops D3D9 comment tokens (CTAB and the compiler banner) from shader bytecode.
inline std::vector<std::uint32_t> StripComments(const std::uint32_t* tokens, std::size_t count)
{
    std::vector<std::uint32_t> result;
    for (std::size_t index = 0; index < count;) {
        const auto token = tokens[index];
        if ((token & 0xFFFF) == 0xFFFE) {
            index += 1 + (token >> 16);
            continue;
        }
        result.push_back(token);
        ++index;
    }
    return result;
}

inline bool IsStockVertexColor(const std::uint32_t* tokens, std::size_t count)
{
    const auto stripped = StripComments(tokens, count);
    constexpr auto size = sizeof(kStockVertexColor) / sizeof(kStockVertexColor[0]);
    if (stripped.size() != size) return false;
    for (std::size_t index = 0; index < size; ++index) {
        if (stripped[index] != kStockVertexColor[index]) return false;
    }
    return true;
}

}
