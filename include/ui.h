#pragma once
#include <stdint.h>
#include <stddef.h>

// All coordinates are in pixels on the 480 × 480 display.
namespace ui {
constexpr int W = 480, H = 480;
using Color = uint16_t;
constexpr Color rgb(uint32_t c) {
  return ((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x001f);
}
constexpr Color BG = rgb(0x10151e), PANEL = rgb(0x1a2330), RAISED = rgb(0x222e3e);
constexpr Color EDGE = rgb(0x324154), TEXT = rgb(0xf1f5fa), MUTED = rgb(0x9cabbc);
constexpr Color MINT = rgb(0x4ee5bd), GOLD = rgb(0xffc66d), CORAL = rgb(0xff7583);
constexpr Color BLUE = rgb(0x65aaff), VIOLET = rgb(0xb69aff), BLACK = 0;

void bind(Color *pixels);
Color *pixels();
Color mix(Color a, Color b, unsigned alpha); // alpha 0..255
void clear(Color c);
void rect(int x, int y, int w, int h, Color c);
void roundRect(int x, int y, int w, int h, int r, Color c);
void circle(int x, int y, int r, Color c);
void line(int x0, int y0, int x1, int y1, int width, Color c);
// Text sizes select one of the four compiled bitmap fonts: 20, 24, 32, 40.
int textWidth(const char *s, int size);
void text(int x, int cy, const char *s, int size, Color c);
void center(int cx, int cy, const char *s, int size, Color c);
void button(int x, int y, int w, int h, const char *label, Color accent, bool filled = false);
void arrow(int cx, int cy, int dir, int size, Color c); // 0 up, 1 right, 2 down, 3 left
void symbol(int x, int y, int size, int id, Color c);
} // namespace ui
