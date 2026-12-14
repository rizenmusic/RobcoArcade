#include "Runtime.h"

namespace sth {

ShaderSwap shaderSwap;

bool InImage(const void* pointer)
{
    const auto address = reinterpret_cast<std::uintptr_t>(pointer);
    return address >= kImageStart && address < kImageEnd;
}

// NiRefObject-derived classes keep GetRTTI in vtable slot 2; NiRTTI starts with the class name.
bool IsNiClass(const void* object, const char* className)
{
    if (!object) return false;
    const auto vtable = Read<const void* const*>(object, 0);
    if (!InImage(vtable) || !InImage(vtable[2])) return false;
    using GetRtti = const void* (__thiscall*)(const void*);
    const auto rtti = reinterpret_cast<GetRtti>(vtable[2])(object);
    const auto name = InImage(rtti) ? Read<const char*>(rtti, 0) : nullptr;
    return InImage(name) && std::strcmp(name, className) == 0;
}

ColorMode FallBack()
{
    shaderSwap.mode = ColorMode::AlphaOnly;
    return shaderSwap.mode;
}

ColorMode ResolveColorMode(const void* shape)
{
    if (shaderSwap.mode == ColorMode::AlphaOnly) return shaderSwap.mode;
    const auto tileShader = Read<const void*>(shape, kGeometryShaderOffset);
    if (!tileShader) return ColorMode::Unknown;  // Not prepared for rendering yet.
    if (!IsNiClass(tileShader, "TileShader")) return FallBack();

    const auto program = Read<void*>(tileShader, kVertexColorProgramOffset);
    if (!IsNiClass(program, "NiD3DPixelShader")) return FallBack();
    using GetHandle = IDirect3DPixelShader9* (__thiscall*)(const void*);
    const auto getHandle = Read<GetHandle>(Read<const void*>(program, 0), kGetShaderHandleSlot);
    if (!InImage(reinterpret_cast<const void*>(getHandle))) return FallBack();
    const auto handle = getHandle(program);
    if (!handle || handle != Read<IDirect3DPixelShader9*>(program, kShaderHandleOffset)) return FallBack();
    if (handle == shaderSwap.ours) return shaderSwap.mode = ColorMode::PerGlyphRgb;

    // A new handle: first use, or the engine rebuilt its shaders.
    UINT size = 0;
    if (FAILED(handle->GetFunction(nullptr, &size)) || !size || size % 4 || size > 4096) {
        return FallBack();
    }
    std::vector<std::uint32_t> code(size / 4);
    if (FAILED(handle->GetFunction(code.data(), &size)) ||
        !tile_shader::IsStockVertexColor(code.data(), code.size())) {
        return FallBack();
    }
    if (!shaderSwap.ours) {
        IDirect3DDevice9* device = nullptr;
        if (FAILED(handle->GetDevice(&device)) || !device) return FallBack();
        const auto created = device->CreatePixelShader(
            reinterpret_cast<const DWORD*>(tile_shader::kPerGlyphRgb), &shaderSwap.ours);
        device->Release();
        if (FAILED(created) || !shaderSwap.ours) {
            shaderSwap.ours = nullptr;
            return FallBack();
        }
    }
    // The program now owns one reference and releases it when it is rebuilt; ours keeps the
    // other, so a later rebuild is noticed by comparing handles. The stock handle is left
    // alive: a bound or cached copy may still point at it.
    shaderSwap.ours->AddRef();
    Write(program, kShaderHandleOffset, shaderSwap.ours);
    return shaderSwap.mode = ColorMode::PerGlyphRgb;
}

void* TextShape(const Tile* text)
{
    const auto node = text ? Read<const void*>(text, 0x2C) : nullptr;
    if (!node || Read<std::uint16_t>(node, 0xA6) != 1) return nullptr;

    const auto children = Read<void* const*>(node, 0xA0);
    if (!children || !children[0] ||
        Read<std::uintptr_t>(children[0], 0) != kScissorTriShapeVtable) return nullptr;
    const auto property = Read<const void*>(children[0], 0xA8);
    if (!property || Read<std::uintptr_t>(property, 0) != kTileShaderPropertyVtable) return nullptr;
    return children[0];
}

void* RowShape(const Tile* row)
{
    return TextShape(FindRowText(row));
}

bool IsWhite(const hints::Rgba& color)
{
    return color.red == 1.0f && color.green == 1.0f && color.blue == 1.0f;
}

int ToByte(float channel)
{
    const float value = channel * 255.0f + 0.5f;
    return value <= 0.0f ? 0 : value >= 255.0f ? 255 : static_cast<int>(value);
}

// Tile::SetAlphaAndColor rewrites the tint when the tile's colour or alpha changes (fades,
// flicker), so anything that is not our white is the tile's current ink.
void TrackInk(const void* property, RenderedRow& rendered)
{
    const auto tint = Read<hints::Rgba>(property, kTintOffset);
    if (!rendered.inkKnown || !IsWhite(tint)) {
        rendered.ink = tint;
        rendered.inkKnown = true;
    }
}

// Recolor the existing font quads using the tile shader's native vertex-color path.
// The stock terminal font creates one four-vertex quad per rendered character. `text` is the
// text tile: a field row's child, or a line of our layer.
void ColorRow(const Tile* text, const hints::RowStyles& styles, RenderedRow& previous, ColorMode mode,
              hints::Look look, hints::Sweep sweep, const hints::FullRowStyles* full)
{
    constexpr auto totalCharacters = hints::kAddressPrefix + hints::kCharsPerRow;
    constexpr auto totalVertices = totalCharacters * 4;
    const auto shape = TextShape(text);
    if (!shape) return;
    const auto shader = Read<void*>(shape, 0xA8);
    const auto geometry = Read<void*>(shape, 0xB8);
    if (!geometry || Read<std::uint16_t>(geometry, 0x08) != totalVertices ||
        !Read<const void*>(geometry, 0x20) || !Read<const void*>(geometry, 0x2C) ||
        Read<const void*>(geometry, 0x30)) return;

    auto colors = Read<hints::Rgba*>(geometry, 0x28);
    const bool newColors = !colors;
    if (newColors) {
        const auto renderer = *reinterpret_cast<void* const*>(kRenderer);
        if (!renderer || Read<bool>(shader, kUseVertexColorsOffset)) return;
    } else if (previous.geometry != geometry || previous.colors != colors) {
        return;
    }

    TrackInk(shader, previous);
    const bool perGlyphRgb = mode == ColorMode::PerGlyphRgb;
    const auto& ink = previous.ink;
    hints::Rgb normal{ToByte(ink.red), ToByte(ink.green), ToByte(ink.blue)};
    // The UFO's sweep: rows behind its front wear the neon ink, the newest of them glow.
    if (sweep.newInk) normal = hints::NeonInk(normal, hints::HintColor(normal));
    look.glow = sweep.glow;
    look.ufo = hints::UfoColor(GetTickCount64(), normal);
    const auto desired = full ? hints::VertexColorsFull(*full, normal, perGlyphRgb, look)
                              : hints::VertexColors(styles, normal, perGlyphRgb, look);

    if (newColors) {
        const auto renderer = *reinterpret_cast<void* const*>(kRenderer);
        using Allocate = void* (__cdecl*)(std::size_t);
        colors = static_cast<hints::Rgba*>(
            reinterpret_cast<Allocate>(kAllocate)(totalVertices * sizeof(hints::Rgba)));
        if (!colors) return;
        std::memcpy(colors, desired.data(), sizeof(desired));

        // The cached GPU buffer may still use the original position/UV declaration.
        if (Read<const void*>(geometry, 0x34)) {
            using PurgeGeometry = void (__thiscall*)(void*, void*);
            const auto vtable = Read<const void*>(renderer, 0);
            Read<PurgeGeometry>(vtable, 0xF0)(renderer, geometry);
        }
        Write(geometry, 0x28, colors);
        Write(geometry, 0x38, static_cast<std::uint8_t>(Read<std::uint8_t>(geometry, 0x38) | 0x1D));
        previous.geometry = geometry;
        previous.colors = colors;
    }

    const bool colorChanged = !newColors && std::memcmp(colors, desired.data(), sizeof(desired)) != 0;
    if (colorChanged) std::memcpy(colors, desired.data(), sizeof(desired));
    if (newColors || colorChanged) {
        // Mutable data is repacked when dirty, including after a dud changes a row.
        auto flags = Read<std::uint16_t>(geometry, 0x0E);
        constexpr auto colorDirty = 0x04u;
        constexpr auto layoutDirty = 0x39u;  // Positions, UVs, and triangle indices/count.
        flags = static_cast<std::uint16_t>((flags & ~0x7000u) | colorDirty |
                                           (newColors ? layoutDirty : 0u));
        Write(geometry, 0x0E, flags);
    }

    Write(shader, kUseVertexColorsOffset, true);
    // Per-glyph RGB: the vertices carry the ink, so the tint must not multiply it again.
    // Alpha only: the stock program takes RGB from the tint, so the tile's ink stays.
    Write(shader, kTintOffset, perGlyphRgb ? hints::Rgba{1.0f, 1.0f, 1.0f, ink.alpha} : ink);
}

// Hand the row back to the stock path, e.g. while the menu fades: the vertex-colour program
// ignores the tile alpha, so coloured rows would otherwise stay opaque.
void RestoreRow(const Tile* row, const RenderedRow& rendered)
{
    if (!rendered.colors) return;
    const auto shape = RowShape(row);
    if (!shape || Read<const void*>(shape, 0xB8) != rendered.geometry) return;
    const auto shader = Read<void*>(shape, 0xA8);
    Write(shader, kUseVertexColorsOffset, false);
    if (rendered.inkKnown && IsWhite(Read<hints::Rgba>(shader, kTintOffset))) {
        Write(shader, kTintOffset, rendered.ink);
    }
}

void RestoreRows(const Menu* menu)
{
    if (!session.firstRow) return;
    std::array<Tile*, hints::kRows> rows{};
    hints::Board board{};
    if (!ReadBoard(menu, rows, board) || rows.front() != session.firstRow) return;
    for (std::size_t row = 0; row < rows.size(); ++row) RestoreRow(rows[row], session.rendered[row]);
}

} // namespace sth
