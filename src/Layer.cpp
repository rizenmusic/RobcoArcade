#include "Runtime.h"

namespace sth {

Layer layer;

const char* TileName(const Tile* tile)
{
    return tile ? Read<const char*>(tile, 0x20) : nullptr;
}

// The 34 lines of our layer in this menu, by their names. False when the layer is not there.
bool FindLayer(const Menu* menu, std::array<Tile*, hints::kRows>& lines)
{
    lines = {};
    const auto field = Read<const Tile*>(menu, kPasswordRectOffset);
    if (!field) return false;
    for (auto child = Read<const ListNode<Tile*>*>(field, 0x04); child; child = child->next) {
        const auto name = TileName(child->value);
        if (!name || std::strcmp(name, kLayerName) != 0) continue;
        std::size_t found = 0;
        for (auto node = Read<const ListNode<Tile*>*>(child->value, 0x04); node; node = node->next) {
            const auto lineName = TileName(node->value);
            constexpr auto prefix = sizeof(kLayerLinePrefix) - 1;
            if (!lineName || std::strncmp(lineName, kLayerLinePrefix, prefix) != 0) continue;
            char* end = nullptr;
            const auto row = std::strtoul(lineName + prefix, &end, 10);
            if (end == lineName + prefix || *end || row >= hints::kRows || lines[row]) continue;
            lines[row] = node->value;
            ++found;
        }
        return found == hints::kRows;
    }
    return false;
}

// Our layer's lines, read from its file the first time this menu needs them. ReadFile is only
// asked for a file that is there: it has no answer for a missing one.
bool LoadLayer(const Menu* menu, std::array<Tile*, hints::kRows>& lines)
{
    if (layer.menu != menu) layer = {menu};
    if (FindLayer(menu, lines)) return true;
    if (layer.tried) return false;
    layer.tried = true;
    const auto field = Read<const Tile*>(menu, kPasswordRectOffset);
    if (!LayerFileThere() || !field) return false;
    CallThis<Tile*>(kTileReadFile, field, kLayerFile);
    reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
    return FindLayer(menu, lines);
}

// A child of `parent` by name, or null.
Tile* FindChild(const Tile* parent, const char* name)
{
    if (!parent) return nullptr;
    for (auto node = Read<const ListNode<Tile*>*>(parent, 0x04); node; node = node->next) {
        const auto childName = TileName(node->value);
        if (childName && std::strcmp(childName, name) == 0) return node->value;
    }
    return nullptr;
}

// The arcade's tiles in our layer. False when any is missing (an older takeover.xml).
bool FindArcade(const Menu* menu, ArcadeTiles& tiles)
{
    tiles = {};
    tiles.root = FindChild(FindChild(Read<const Tile*>(menu, kPasswordRectOffset), kLayerName), "sth_arcade");
    // HackingMenu::MakePasswordFile uses IOLines[2] for the attempts text.
    // The squares share the header's user0, so leave their XML bindings intact.
    const auto header = Read<Tile*>(menu, kHeaderRectOffset);
    const auto line = Read<const void*>(menu, kIoLinesOffset + 2 * sizeof(void*));
    const auto title = line ? Read<Tile*>(line, kLineTextTileOffset) : nullptr;
    if (header && title && Read<const Tile*>(title, kTileParentOffset) == header &&
        FindValue(header, kUser0) && FindValue(title, kString)) {
        tiles.title = title;
        tiles.attemptsText = GetString(title);
        tiles.squaresVisible = GetFloat(header, kUser0);
    }
    tiles.stage = FindChild(tiles.root, "sth_arcade_stage");
    tiles.ink = FindChild(tiles.root, "sth_arcade_ink");
    tiles.probe = FindChild(tiles.root, "sth_arcade_probe");
    if (!tiles.stage || !tiles.ink || !tiles.probe) return false;
    const auto numbered = [&](auto& list, const char* prefix) {
        char name[48];
        for (std::size_t index = 0; index < list.size(); ++index) {
            std::snprintf(name, sizeof(name), "%s%u", prefix, static_cast<unsigned>(index));
            if (!(list[index] = FindChild(tiles.stage, name))) return false;
        }
        return true;
    };
    return numbered(tiles.boxes, "sth_arcade_box_") && numbered(tiles.beams, "sth_arcade_beam_") &&
           numbered(tiles.back, "sth_arcade_back_") &&
           numbered(tiles.front, "sth_arcade_front_") && numbered(tiles.labels, "sth_arcade_label_");
}

// Shows the show's part of our layer (the Matrix's lines or the arcade's pool) and hides the
// field's text, or the other way round. The field's rows stay where they are, so the cursor and
// clicks still land on them.
void ShowLayer(const Menu* menu, Show show, bool on)
{
    if (IsArcade(show)) {
        auto& tiles = session.takeover.tiles;
        const auto header = Read<Tile*>(menu, kHeaderRectOffset);
        const auto field = Read<Tile*>(menu, kPasswordRectOffset);
        const auto logRect = Read<Tile*>(menu, kLogRectOffset);
        const auto cursorRect = Read<Tile*>(menu, kCursorRectOffset);
        const bool fullArena = show == Show::FeralHorde || show == Show::SectorZero || show == Show::Pong ||
                               show == Show::Decrypt;
        if (on && (fullArena || FreeCursor(show)) && tiles.root && field && header && logRect) {
            const auto depthRect = Read<Tile*>(field, kTileParentOffset);
            const float fullW = depthRect ? GetFloat(depthRect, kWidth) : 0.0f;
            const float fullH = depthRect ? GetFloat(depthRect, kHeight) : 0.0f;
            // A smaller replacement menu may not have room for full-size text.
            const bool fits = fullArena ? fullW >= 665.f && fullH >= 476.f
                                        : fullW >= arcade::terminalWidth && fullH >= arcade::terminalHeight;
            if (fits && std::isfinite(fullW) && std::isfinite(fullH)) {
                tiles.savedX = GetFloat(tiles.root, kX);
                tiles.savedY = GetFloat(tiles.root, kY);
                tiles.savedWidth = GetFloat(tiles.root, kWidth);
                tiles.savedHeight = GetFloat(tiles.root, kHeight);
                SetFloat(header, kVisible, 0.0f);
                SetFloat(logRect, kVisible, 0.0f);
                if (cursorRect) SetFloat(cursorRect, kVisible, 0.0f);
                SetFloat(tiles.root, kX, -GetFloat(field, kX));
                SetFloat(tiles.root, kY, -GetFloat(field, kY));
                SetFloat(tiles.root, kWidth, fullW);
                SetFloat(tiles.root, kHeight, fullH);
                tiles.fullscreen = true;
            }
        } else if (!on && tiles.fullscreen) {
            if (tiles.root) {
                SetFloat(tiles.root, kX, tiles.savedX);
                SetFloat(tiles.root, kY, tiles.savedY);
                SetFloat(tiles.root, kWidth, tiles.savedWidth);
                SetFloat(tiles.root, kHeight, tiles.savedHeight);
            }
            if (header) SetFloat(header, kVisible, 1.0f);
            if (logRect) SetFloat(logRect, kVisible, 1.0f);
            if (cursorRect) SetFloat(cursorRect, kVisible, 1.0f);
            tiles.fullscreen = false;
        }
        if (tiles.root) SetFloat(tiles.root, kVisible, on ? 1.0f : 0.0f);
        if (tiles.title && !tiles.fullscreen) {
            SetFloat(header, kUser0, on ? 0.f : tiles.squaresVisible);
            CallThis<void>(kTileSetString, tiles.title, static_cast<unsigned>(kString),
                           on ? ArcadeTitle(show) : tiles.attemptsText.c_str(), true);
        }
    } else {
        std::array<Tile*, hints::kRows> lines{};
        FindLayer(menu, lines);
        for (const auto line : lines) {
            if (line) SetFloat(line, kVisible, on ? 1.0f : 0.0f);
        }
    }
    ShowGrid(menu, !on);
    reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
}

void ShowGrid(const Menu* menu, bool visible)
{
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        Tile* tile = nullptr;
        const auto text = GridLine(menu, row, &tile) ? FindRowText(tile) : nullptr;
        if (text) SetFloat(text, kVisible, visible ? 1.0f : 0.0f);
    }
}

// Sets a number trait only when it changes.
void Put(Tile* tile, Trait trait, float value)
{
    const auto current = FindValue(tile, trait);
    if (current && current->number == value) return;
    SetFloat(tile, trait, value);
}

bool PutString(Tile* tile, std::string_view text)
{
    if (GetString(tile) == text) return false;
    CallThis<void>(kTileSetString, tile, static_cast<unsigned>(kString), std::string(text).c_str(), true);
    return true;
}

// The terminal's ink, read off the ink probe: it takes the menu's own colour, so its tint is it.
// Kept once read; before that the ink of the field's lines, then green.
hints::Rgb ArcadeInk(Takeover& takeover)
{
    const auto shape = TextShape(takeover.tiles.ink);
    const auto property = shape ? Read<const void*>(shape, 0xA8) : nullptr;
    if (property) {
        const auto tint = Read<hints::Rgba>(property, kTintOffset);
        if (tint.red + tint.green + tint.blue > 0.0f) {
            takeover.ink = {ToByte(tint.red), ToByte(tint.green), ToByte(tint.blue)};
            takeover.inkKnown = true;
        }
    }
    if (takeover.inkKnown) return takeover.ink;
    const auto& row = session.rendered.front();
    if (row.inkKnown) return {ToByte(row.ink.red), ToByte(row.ink.green), ToByte(row.ink.blue)};
    return takeover.ink;
}

// Unscaled text quads in the shape's local coordinates. Z points up.
struct InkBounds { float left, right, bottom, top; };
static bool MeasureText(const void* shape, InkBounds& bounds)
{
    const auto data = shape ? Read<const void*>(shape, kGeometryDataOffset) : nullptr;
    if (!data) return false;
    const auto count = Read<std::uint16_t>(data, kVertexCountOffset);
    const auto vertices = Read<const float*>(data, kVerticesOffset);
    if (!vertices || count < 4) return false;
    float left = vertices[0];
    float right = left;
    float bottom = vertices[2];
    float top = bottom;
    for (std::size_t index = 1; index < count; ++index) {
        left = (std::min)(left, vertices[index * 3]);
        right = (std::max)(right, vertices[index * 3]);
        bottom = (std::min)(bottom, vertices[index * 3 + 2]);
        top = (std::max)(top, vertices[index * 3 + 2]);
    }
    bounds = {left, right, bottom, top};
    return right > left && top > bottom && std::isfinite(right-left) && std::isfinite(top-bottom);
}

// The probe's ink is above the centre of its line box.
bool MeasureGlyph(const Tile* probe, float& x, float& y)
{
    const auto shape = TextShape(probe);
    InkBounds bounds;
    if (!MeasureText(shape, bounds)) return false;
    const auto [left, right, bottom, top] = bounds;
    const float scale = Read<float>(shape, kLocalScaleOffset);
    const float centreX = Read<float>(shape, kLocalTranslateOffset) + scale * (left + right) / 2;
    const float centreY = -(Read<float>(shape, kLocalTranslateOffset + 8) + scale * (top + bottom) / 2);
    const float width = GetFloat(probe, kWidth);
    const float height = GetFloat(probe, kHeight);
    if (!(scale > 0.0f) || !(width > 0.0f) || !(height > 0.0f)) return false;
    if (!(centreX >= 0.0f && centreX <= width && centreY >= 0.0f && centreY <= height)) return false;
    x = centreX - width / 2;
    y = centreY - height / 2;
    return true;
}

// By default mix terminal ink toward white. A piece can request a fixed RGB colour instead.
void Paint(Tile* tile, hints::Rgb ink, float white, float alpha, unsigned rgb)
{
    if (rgb) {
        ink = {static_cast<int>((rgb >> 16) & 255), static_cast<int>((rgb >> 8) & 255), static_cast<int>(rgb & 255)};
    }
    // Below zero `white` darkens toward black: an opaque dim shade of the same ink.
    const auto color = white < 0.0f ? hints::Mix(ink, hints::Rgb{0, 0, 0}, (std::min)(-white, 1.0f))
                                    : hints::Mix(ink, hints::kWhite, (std::min)(white, 1.0f));
    Put(tile, kRed, static_cast<float>(color.red));
    Put(tile, kGreen, static_cast<float>(color.green));
    Put(tile, kBlue, static_cast<float>(color.blue));
    Put(tile, kAlpha, std::round(std::clamp(alpha, 0.0f, 1.0f) * 255.0f));
}

// A solid box by its centre.
void PlaceBox(Tile* tile, const arcade::Box& box, hints::Rgb ink)
{
    Put(tile, kVisible, box.on ? 1.0f : 0.0f);
    if (!box.on) return;
    Put(tile, kDepth, box.depth);
    Put(tile, kX, box.x - box.width / 2);
    Put(tile, kY, box.y - box.height / 2);
    Put(tile, kWidth, box.width);
    Put(tile, kHeight, box.height);
    if (box.angle != 0) {
        Put(tile, kRotateAxisX, box.width / 2);
        Put(tile, kRotateAxisY, box.height / 2);
    }
    // Tiles get reused for the HUD and straight boxes on the following frame.
    if (box.angle != 0 || GetFloat(tile, kRotateAngle) != 0) Put(tile, kRotateAngle, -box.angle);
    Paint(tile, ink, box.white, box.alpha, box.rgb);
}

// A turned box: the tile is the unturned box, turned by the engine about its centre. The engine
// turns the other way round from screen angles (its z points up).
void PlaceBeam(Tile* tile, const arcade::Beam& beam, hints::Rgb ink)
{
    Put(tile, kVisible, beam.on ? 1.0f : 0.0f);
    if (!beam.on) return;
    Put(tile, kDepth, beam.depth);
    const float length = (std::max)(beam.length, 1.0f);
    const float thick = (std::max)(beam.thick, 1.0f);
    Put(tile, kX, beam.x - length / 2);
    Put(tile, kY, beam.y - thick / 2);
    Put(tile, kWidth, length);
    Put(tile, kHeight, thick);
    Put(tile, kRotateAxisX, length / 2);
    Put(tile, kRotateAxisY, thick / 2);
    Put(tile, kRotateAngle, -beam.angle);
    Paint(tile, ink, beam.white, beam.alpha, beam.rgb);
}

// A changed string or font replaces the shape. Build all changed readouts
// together before measuring them, including the first frame after a menu.
static bool PrepareGlyph(Tile* tile, const arcade::Glyph& glyph, bool measure)
{
    Put(tile, kVisible, glyph.on ? 1.0f : 0.0f);
    if (!glyph.on) return false;
    const int fontId = glyph.font > 0 ? glyph.font : 5;
    const float wantFont = static_cast<float>(fontId);
    const auto curFont = FindValue(tile, kFont);
    const bool fontChanged = !curFont || curFont->number != wantFont;
    if (fontChanged) SetFloat(tile, kFont, wantFont);
    const bool changed = PutString(tile, glyph.text);
    return fontChanged || (changed && measure);
}

void PlaceGlyph(Tile* tile, const arcade::Glyph& glyph, hints::Rgb ink, float inkX, float inkY)
{
    if (!glyph.on) return;
    float cx = GetFloat(tile, kWidth) / 2 + (glyph.font == 5 ? inkX : 0.f);
    float cy = GetFloat(tile, kHeight) / 2 + (glyph.font == 5 ? inkY : 0.f);
    // TileText ignores image zoom. Scale only our text shape, leaving the
    // tile translation and depth intact. Restore unit scale on pool reuse.
    if (auto shape = TextShape(tile)) {
        InkBounds b;
        float scale = 1.f;
        if (glyph.fit.width > 0 && MeasureText(shape, b)) {
            scale = glyph.fit.Scale(b.right - b.left, b.top - b.bottom);
            cx = (b.left + b.right) * .5f * scale;
            cy = -(b.top + b.bottom) * .5f * scale;
        }
        if (Read<float>(shape, kLocalScaleOffset) != scale) Write(shape, kLocalScaleOffset, scale);
    }
    Put(tile, kX, std::round(glyph.x - cx));
    Put(tile, kY, std::round(glyph.y - cy));
    Paint(tile, ink, glyph.white, glyph.alpha, glyph.rgb);
}

// A label in the menu's colour, its box centred on its point.
void PlaceLabel(Tile* tile, const arcade::Label& label)
{
    if (!label.on) return;
    Put(tile, kX, std::round(label.x - GetFloat(tile, kWidth) / 2));
    Put(tile, kY, std::round(label.y - GetFloat(tile, kHeight) / 2));
    Put(tile, kAlpha, std::round(std::clamp(label.alpha, 0.0f, 1.0f) * 255.0f));
}

void DrawArcade(Takeover& takeover, const arcade::Frame& frame)
{
    const auto& tiles = takeover.tiles;
    // The stock winning click rewrites this line before it starts the transition.
    if (tiles.title && !tiles.fullscreen) {
        std::string header = ArcadeTitle(takeover.show);
        if (takeover.input.screen == controls::Screen::Intro) {
            header = takeover.arcadePad ? config.intro.pad : config.intro.keys;
        } else if (!takeover.winSubmitted && !takeover.input.InMenu()) {
            const auto& hint = takeover.arcadePad ? config.pausePadText : config.pauseKeyText;
            header.append(40 - (std::min)(header.size() + hint.size(), std::size_t{38}), ' ');
            header += hint;
        }
        PutString(tiles.title, header);
    }
    const auto ink = ArcadeInk(takeover);
    if (!takeover.glyphKnown) takeover.glyphKnown = MeasureGlyph(tiles.probe, takeover.glyphX, takeover.glyphY);
    bool rebuild = false;
    // Only the card game uses these for ranks. Avoid rebuilding the whole
    // menu on every frame of the other games' background particle effects.
    for (std::size_t i = 0; i < arcade::kBackGlyphs; ++i)
        rebuild |= PrepareGlyph(tiles.back[i], frame.back[i], takeover.show == Show::Lucky21);
    for (std::size_t i = 0; i < arcade::kFrontGlyphs; ++i)
        rebuild |= PrepareGlyph(tiles.front[i], frame.front[i], true);
    for (std::size_t i = 0; i < arcade::kLabels; ++i) {
        Put(tiles.labels[i], kVisible, frame.labels[i].on ? 1.f : 0.f);
        if (frame.labels[i].on) rebuild |= PutString(tiles.labels[i], frame.labels[i].text);
    }
    if (rebuild) reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(false);
    const float shake = takeover.show == Show::SectorZero ? config.sectorShake : config.arcadeShake;
    Put(tiles.stage, kX, frame.shakeX * shake);
    Put(tiles.stage, kY, frame.shakeY * shake);
    for (std::size_t index = 0; index < arcade::kBoxes; ++index) PlaceBox(tiles.boxes[index], frame.boxes[index], ink);
    for (std::size_t index = 0; index < arcade::kBeams; ++index) PlaceBeam(tiles.beams[index], frame.beams[index], ink);
    for (std::size_t index = 0; index < arcade::kBackGlyphs; ++index) {
        PlaceGlyph(tiles.back[index], frame.back[index], ink, takeover.glyphX, takeover.glyphY);
    }
    for (std::size_t index = 0; index < arcade::kFrontGlyphs; ++index) {
        PlaceGlyph(tiles.front[index], frame.front[index], ink, takeover.glyphX, takeover.glyphY);
    }
    for (std::size_t index = 0; index < arcade::kLabels; ++index) PlaceLabel(tiles.labels[index], frame.labels[index]);
}

// The field's glyph grid in court pixels, off our layer's lines (each sits where its field line
// is): every line's left edge and middle, and a glyph's width (the field's font is monospaced).
void MeasureGrid(const Menu* menu, Takeover& takeover, float width, float height)
{
    std::array<Tile*, hints::kRows> lines{};
    const bool found = FindLayer(menu, lines);
    const float origin = found ? GetFloat(lines[0], kX) : 0.0f;
    const auto text = found ? GetString(lines[0]) : std::string_view{};
    takeover.glyphWidth = found && !text.empty() ? GetFloat(lines[0], kWidth) / static_cast<float>(text.size()) : 0.0f;
    const bool measured = takeover.glyphWidth > 1.0f && takeover.glyphWidth * hints::kLineWidth <= width;
    if (!measured) takeover.glyphWidth = width / static_cast<float>(2 * hints::kLineWidth + 2);
    const float line = height / static_cast<float>(hints::kRowsPerColumn);
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        const auto inRow = row % hints::kRowsPerColumn;
        const bool second = row >= hints::kRowsPerColumn;
        if (measured && GetFloat(lines[row], kHeight) > 0.0f) {
            takeover.lineX[row] = GetFloat(lines[row], kX) - origin;
            takeover.lineY[row] = GetFloat(lines[row], kY) + GetFloat(lines[row], kHeight) / 2;
        } else {
            takeover.lineX[row] = second ? width - takeover.glyphWidth * hints::kLineWidth : 0.0f;
            takeover.lineY[row] = (static_cast<float>(inRow) + 0.5f) * line;
        }
    }
}

// Draws the screen on our layer, or over the field's lines when there is none: only lines whose
// text differs are rewritten, the tiles are rebuilt at once and every line is coloured before the
// frame is drawn.
void DrawScreen(const Menu* menu, const hints::Screen& screen)
{
    std::array<Tile*, hints::kRows> tiles{};
    std::array<const Tile*, hints::kRows> texts{};
    if (session.takeover.layered) {
        if (!FindLayer(menu, tiles)) return;
        for (std::size_t row = 0; row < hints::kRows; ++row) texts[row] = tiles[row];
    } else {
        for (std::size_t row = 0; row < hints::kRows; ++row) {
            if (!GridLine(menu, row, &tiles[row])) return;
            texts[row] = FindRowText(tiles[row]);
        }
    }
    bool changed = false;
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        const auto text = hints::ScreenLine(screen, row);
        if (GetString(tiles[row]) == text) continue;
        CallThis<void>(kTileSetString, tiles[row], static_cast<unsigned>(kString), text.c_str(), true);
        changed = true;
    }
    if (changed) reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
    const auto firstShape = TextShape(texts.front());
    const auto mode = firstShape ? ResolveColorMode(firstShape) : ColorMode::Unknown;
    if (mode == ColorMode::Unknown) return;
    hints::Look look{config.dimJunk ? config.junk : 1.0f, config.rejected, 1.0f};
    auto& rendered = session.takeover.layered ? layer.rendered : session.rendered;
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        const auto full = hints::ScreenStyles(screen, row);
        ColorRow(texts[row], {}, rendered[row], mode, look, hints::Sweep{false, 0.0f}, &full);
    }
}

} // namespace sth
