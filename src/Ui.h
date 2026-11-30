// ============================================================================
//  show - view pictures, play video and sound, convert media, all in the
//  terminal.  C++11, FFmpeg (native libraries) + Graphicx.
//  https://github.com/solariun/show
// ----------------------------------------------------------------------------
//  File:   src/Ui.h
//  Layer:  Terminal UI
//
//  What this file does
//  -------------------
//  Small pieces shared by every full-screen mode (player, picture viewer,
//  movie player, camera):
//    Layout / fitLayout()   where the picture goes: the largest grid that
//                           fits the terminal (keeping proportions), centered,
//                           with the last row kept for the status bar
//    statusBar()            the reverse-video bottom line
//    infoBox()              a box of text lines drawn over the picture (i key)
//    progressBar()          "[=====-----]"
//    displayKey()           the keys every mode shares: s / Tab (style), c (colors)
//    PictureScreen          draws pictures in any DisplayStyle: gfx::Screen
//                           (full, ASCII) or Painter::image + Display
//                           (quadrants, braille), only the changed cells
//    renderPicture()        one picture as text in any DisplayStyle
//    Outcome                what the user asked for when a mode ends
//
//  How it fits in
//  --------------
//  Pictures are drawn by gfx::Screen (Graphicx); these helpers add the text
//  around it.  Everything returns escape sequences as strings; the caller
//  writes them with gfx::terminal::Session::write() in one block.
//
//  Terminal concepts
//  -----------------
//  CSI row;col H moves the cursor, CSI 2 K erases a line, CSI 7 m is reverse
//  video, CSI 0 m resets.  Character cells are ~1:2, so a picture of w x h
//  pixels needs w columns and h/2 rows at full size.
//
//  Contributing
//  ------------
//  Keep the look consistent across modes: change it here, not in each mode.
// ============================================================================
#ifndef SHOW_UI_H
#define SHOW_UI_H

#include <graphicx/graphicx.h>
#include <graphicx/ui.h>

#include <string>
#include <vector>

#include "Options.h"

namespace show {

// How a full-screen mode ended.
enum class Outcome { Next, Previous, Quit };

// Placement of the picture on the terminal.
struct Layout {
    Layout() : columns(0), rows(0), originRow(1), originColumn(1), terminalColumns(0), terminalRows(0), across(1), down(2) {}
    int columns, rows;               // picture size in cells
    int originRow, originColumn;     // 1-based position of its top-left cell
    int terminalColumns, terminalRows;
    int across, down;                // pixels a cell shows (1 x 2, 2 x 2 quadrants, 2 x 4 braille)
    // The picture's size in pixels for this grid and style (what a video
    // frame is scaled to).
    int pixelWidth() const { return columns * across; }
    int pixelHeight() const { return rows * down; }
};

// Largest centered grid for a picture of width x height (square pixels),
// leaving the last terminal row free for the status bar.  zoom > 1 makes
// the grid larger than the terminal is not allowed: the grid is clamped.
// The grid is the same for every style (a cell is about 1 x 2, so the
// picture keeps its shape); `style` only sets the pixels per cell.
Layout fitLayout(int width, int height, DisplayStyle style = DisplayStyle::Full);

// Graphicx options for drawing into `layout` with the user's display
// settings.
gfx::Options pictureOptions(const Options& options, const Layout& layout, gfx::Filter filter);

// The bottom line: `text` in reverse video, truncated to the terminal width.
std::string statusBar(const std::string& text, const Layout& layout);
// Lines in a framed box at the top-left of the picture (info overlay).
std::string infoBox(const std::vector<std::string>& lines, const Layout& layout);
// "[==========----------]" of `width` characters for fraction 0..1.
std::string progressBar(double fraction, int width);
// "blocks", "ascii-color 24-bit", ...
std::string styleLabel(const Options& options);
// File name without the directory.
std::string baseName(const std::string& path);

// s: next style, c: palette <-> truecolor, [ / ]: contrast -5% / +5%,
// < / >: brightness -5% / +5%.
// Returns true when the key was one of them (the caller then repaints
// everything).
bool displayKey(int key, Options& options);

// Draws pictures into a grid in any DisplayStyle, sending only the cells
// that changed: full / ASCII by gfx::Screen, quadrants / braille painted
// (gfx::ui::Painter::image, contrast and brightness applied to the pixels)
// and sent by a gfx::ui::Display placed at the same origin.
class PictureScreen {
public:
    PictureScreen();
    // The grid (options.columns x rows), colors, adjustments, filter, and
    // the style; everything is redrawn on the next draw().
    void setOptions(const gfx::Options& options, DisplayStyle style);
    void setOrigin(int row, int column);    // 1-based, as gfx::Screen
    void setSynchronized(bool on);           // ?2026 wrapper (default true)
    void invalidate();
    // Cells covered by something else (the info box): drawn again next time
    // (quadrants / braille: the whole picture, Display has no per-cell call).
    void invalidateCells(int row, int column, int rows, int columns);
    void draw(const gfx::Image& image, std::string& out);

private:
    gfx::Screen screen_;
    gfx::Options options_;
    bool pixel_;
    gfx::ui::PixelMode mode_;
    gfx::ui::Surface surface_;
    gfx::ui::Display display_;
};

// One picture as text in `style` (gfx::render() for full / ASCII; painted
// and written by gfx::ui::renderLines for quadrants / braille), the grid
// from options.columns / rows as gfx::gridSize() gives it.
std::string renderPicture(const gfx::Image& image, const gfx::Options& options, DisplayStyle style);

}  // namespace show

#endif
