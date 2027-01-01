// SPDX-License-Identifier: GPL-3.0-only
// A 320 x 240 picture in memory, and the few shapes the screens need, with smooth edges. No Arduino code, so a computer can draw it too.
#pragma once
#include "font_data.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

using Color = uint16_t;   // 5 bits red, 6 green, 5 blue
constexpr Color rgb(uint32_t hex) { return Color((hex >> 8 & 0xF800) | (hex >> 5 & 0x07E0) | (hex >> 3 & 0x1F)); }
constexpr Color BLACK = rgb(0x0b0e11), PANEL = rgb(0x1e1f26), EDGE = rgb(0x3a424a), SOFT = rgb(0xa3acb5), WHITE = rgb(0xf4f6f8), ACCENT = rgb(0xff6a2b),
  ACCENT_DIM = rgb(0x5a2a16), RED = rgb(0xd0312a);

struct Rect { int x, y, w, h; bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; } int cx() const { return x + w / 2; } int cy() const { return y + h / 2; } };

class Canvas {
public:
  static constexpr int W = 320, H = 240;
  explicit Canvas(Color* memory) : px(memory) {}   // W x H
  Color* px;
  void clear(Color c) { std::fill(px, px + W * H, c); }
  void dot(int x, int y, Color c, int a /* 0-15 */) {
    if (x < 0 || y < 0 || x >= W || y >= H || a <= 0) return;
    Color& d = px[y * W + x]; if (a >= 15) { d = c; return; }
    const int r = d >> 11, g = d >> 5 & 63, b = d & 31;
    d = Color((r + ((c >> 11) - r) * a / 15) << 11 | (g + ((c >> 5 & 63) - g) * a / 15) << 5 | (b + ((c & 31) - b) * a / 15));
  }
  void box(Rect r, Color c) { for (int y = std::max(0, r.y); y < std::min(H, r.y + r.h); y++) for (int x = std::max(0, r.x); x < std::min(W, r.x + r.w); x++) px[y * W + x] = c; }
  // Rounded box. part: fill only this share, from the left.
  void round(Rect r, int radius, Color c, float part = 1) {
    const int right = r.x + int(std::lround(r.w * part));
    for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < right; x++) dot(x, y, c, cover(r, radius, x, y));
  }
  void outline(Rect r, int radius, Color c, Color inside) { round(r, radius, c); round({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, radius - 1, inside); }
  static int width(const Font& f, const char* s) { int w = 0; for (; *s; s++) if (const Glyph* g = find(f, *s)) w += g->step; return w; }
  // y = baseline. Returns where the pen stops. '-' in front of a number: use '~', drawn as a real minus sign.
  int text(const Font& f, int x, int y, const char* s, Color c) {
    for (; *s; s++) {
      const Glyph* g = find(f, *s); if (!g) continue;
      for (int j = 0; j < g->h; j++) for (int i = 0; i < g->w; i++) {
        const int k = j * g->w + i; const uint8_t two = f.bits[g->at + k / 2];
        dot(x + g->x + i, y + g->y + j, c, k & 1 ? two & 15 : two >> 4);
      }
      x += g->step;
    }
    return x;
  }
  void middle(const Font& f, int cx, int y, const char* s, Color c) { text(f, cx - width(f, s) / 2, y, s, c); }
  void label(const Font& f, Rect r, const char* s, Color c) { middle(f, r.cx(), r.cy() + f.cap / 2, s, c); }
  // Breaks at spaces, centred. Returns the baseline after the last line.
  int wrapped(const Font& f, int cx, int y, int wide, int lineH, const char* s, Color c) {
    char line[96]; int n = 0;
    while (*s) {
      int len = 0; while (s[len] && s[len] != ' ') len++;
      const int old = n; if (n) line[n++] = ' ';
      const int k = std::min(len, int(sizeof line) - 1 - n); memcpy(line + n, s, size_t(std::max(0, k))); n += std::max(0, k); line[n] = 0;
      if (old && width(f, line) > wide) { line[old] = 0; middle(f, cx, y, line, c); y += lineH; n = 0; continue; }   // same word again on the next line
      s += len; while (*s == ' ') s++;
    }
    if (n) { middle(f, cx, y, line, c); y += lineH; }
    return y;
  }
private:
  static const Glyph* find(const Font& f, char ch) {
    const uint16_t code = ch == '~' ? 0x2212 : uint8_t(ch);
    for (int i = 0; i < f.count; i++) if (f.glyphs[i].code == code) return &f.glyphs[i];
    return nullptr;
  }
  static int cover(const Rect& r, int radius, int x, int y) {
    const float fx = x + .5f, fy = y + .5f;
    const float dx = std::max({r.x + radius - fx, fx - (r.x + r.w - radius), 0.f}), dy = std::max({r.y + radius - fy, fy - (r.y + r.h - radius), 0.f});
    if (dx == 0 || dy == 0) return 15;
    return int(std::lround(15 * std::max(0.f, std::min(1.f, radius + .5f - std::sqrt(dx * dx + dy * dy)))));
  }
};
