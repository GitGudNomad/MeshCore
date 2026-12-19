#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <helpers/ui/DisplayDriver.h>

// Project codename: Mercury. Monochrome 128x64 companion-radio boot animation.
// Uses the existing display abstraction only; it does not touch radio/network code.
namespace mercury_boot {

static constexpr uint16_t kFrameIntervalMs = 100;
static constexpr uint8_t kFrameCount = 30;
static constexpr uint16_t kFrameBytes = 128 * 64 / 8;
static uint8_t frame_buffer[kFrameBytes];

static inline void pixel(int x, int y) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
  // Adafruit_GFX drawBitmap() consumes MSB-first rows.
  frame_buffer[y * 16 + (x >> 3)] |= (uint8_t)(0x80U >> (x & 7));
}

static inline void line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int error = dx + dy;
  for (;;) {
    pixel(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    int twice_error = 2 * error;
    if (twice_error >= dy) { error += dy; x0 += sx; }
    if (twice_error <= dx) { error += dx; y0 += sy; }
  }
}

static inline void ellipseArc(int cx, int cy, float rx, float ry, float progress,
                              float start_angle = -1.57079632679f) {
  if (progress <= 0.0f) return;
  if (progress > 1.0f) progress = 1.0f;
  const int steps = 96;
  int last_x = (int)lroundf(cx + rx * cosf(start_angle));
  int last_y = (int)lroundf(cy + ry * sinf(start_angle));
  const int end_step = (int)lroundf(steps * progress);
  for (int i = 1; i <= end_step; ++i) {
    float angle = start_angle + 6.28318530718f * ((float)i / (float)steps);
    int x = (int)lroundf(cx + rx * cosf(angle));
    int y = (int)lroundf(cy + ry * sinf(angle));
    line(last_x, last_y, x, y);
    last_x = x;
    last_y = y;
  }
}

static inline void drawGlobe(float progress) {
  const int cx = 64;
  const int cy = 32;

  // Central seed appears first; the circumference and geographic lines
  // progressively connect into a recognisable wireframe globe.
  if (progress > 0.0f) {
    pixel(cx, cy);
    if (progress > 0.12f) {
      pixel(cx - 1, cy); pixel(cx + 1, cy);
      pixel(cx, cy - 1); pixel(cx, cy + 1);
    }
  }

  ellipseArc(cx, cy, 22.0f, 22.0f, progress * 1.10f);
  ellipseArc(cx, cy, 10.5f, 21.0f, (progress - 0.08f) / 0.92f);
  ellipseArc(cx, cy, 21.0f, 7.0f,
             (progress - 0.12f) / 0.88f, 3.14159265359f);
  ellipseArc(cx, cy - 9, 15.5f, 3.2f,
             (progress - 0.45f) / 0.55f, 3.14159265359f);
  ellipseArc(cx, cy + 9, 15.5f, 3.2f,
             (progress - 0.45f) / 0.55f);
}

static inline void curve(int cx, int cy, float x0, float y0, float x1, float y1,
                           float x2, float y2, float x3, float y3) {
  int px = cx + (int)lroundf(x0), py = cy + (int)lroundf(y0);
  for (uint8_t i = 1; i <= 12; ++i) {
    const float t = (float)i / 12.0f, u = 1.0f - t;
    const float x = u*u*u*x0 + 3*u*u*t*x1 + 3*u*t*t*x2 + t*t*t*x3;
    const float y = u*u*u*y0 + 3*u*u*t*y1 + 3*u*t*t*y2 + t*t*t*y3;
    const int nx = cx + (int)lroundf(x), ny = cy + (int)lroundf(y);
    line(px, py, nx, ny); px = nx; py = ny;
  }
}

static inline void drawWingedFoot(int cx, int cy) {
  // Sandalled foot points left; the wing sweeps upward and to the right.
  curve(cx,cy,-19,8,-15,6,-10,1,-7,-4);
  curve(cx,cy,-7,-4,-4,-8,1,-8,5,-5);
  curve(cx,cy,5,-5,8,-2,11,1,17,1);
  curve(cx,cy,17,1,12,6,4,8,-5,10);
  curve(cx,cy,-5,10,-11,12,-17,12,-19,8);

  // Sandal straps and ankle fastening.
  curve(cx,cy,-12,7,-10,4,-8,2,-7,0);
  curve(cx,cy,-7,8,-5,5,-3,2,-2,0);
  curve(cx,cy,-2,8,0,5,2,3,3,1);
  curve(cx,cy,3,7,5,5,6,3,6,1);
  curve(cx,cy,3,-5,8,-9,10,-3,8,2);

  // Wing silhouette and four feather ribs.
  curve(cx,cy,-1,-5,1,-10,1,-16,8,-17);
  curve(cx,cy,8,-17,15,-18,21,-20,24,-24);
  curve(cx,cy,24,-24,23,-17,19,-13,12,-11);
  curve(cx,cy,12,-11,7,-9,6,-5,5,-2);
  curve(cx,cy,5,-11,11,-13,19,-15,23,-19);
  curve(cx,cy,6,-8,12,-10,17,-10,21,-13);
  curve(cx,cy,6,-5,11,-7,15,-7,19,-9);
  curve(cx,cy,5,-2,9,-4,13,-4,17,-5);
}

static inline uint8_t bayer8(uint8_t x, uint8_t y) {
  static const uint8_t matrix[8][8] = {
    { 0,48,12,60, 3,51,15,63 },
    {32,16,44,28,35,19,47,31 },
    { 8,56, 4,52,11,59, 7,55 },
    {40,24,36,20,43,27,39,23 },
    { 2,50,14,62, 1,49,13,61 },
    {34,18,46,30,33,17,45,29 },
    {10,58, 6,54, 9,57, 5,53 },
    {42,26,38,22,41,25,37,21 }
  };
  return matrix[y & 7][x & 7];
}

static inline void dissolve(uint8_t step) {
  static const uint8_t thresholds[8] = { 0, 8, 16, 24, 32, 42, 54, 64 };
  const uint8_t threshold = thresholds[step > 7 ? 7 : step];
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x) {
      uint8_t mask = (uint8_t)(0x80U >> (x & 7));
      uint8_t& value = frame_buffer[y * 16 + (x >> 3)];
      if ((value & mask) && bayer8((uint8_t)x, (uint8_t)y) < threshold) {
        value &= (uint8_t)~mask;
      }
    }
  }
}

// Non-blocking renderer: caller schedules the next frame after this interval.
static inline uint16_t render(DisplayDriver& display, uint32_t elapsed_ms) {
  memset(frame_buffer, 0, sizeof(frame_buffer));
  uint8_t frame = (uint8_t)(elapsed_ms / kFrameIntervalMs);
  if (frame >= kFrameCount) frame = kFrameCount - 1;

  // 30 frames: 8 globe assembly, 9 winged-foot arrival, 5 hold, 8 dissolve.
  if (frame <= 7) {
    drawGlobe((float)(frame + 1) / 8.0f);
  } else {
    drawGlobe(1.0f);
    if (frame <= 16) {
      const float t = (float)(frame - 8) / 8.0f;
      const float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
      const int foot_x = (int)lroundf(151.0f - 87.0f * ease);
      drawWingedFoot(foot_x, 34);
    } else {
      drawWingedFoot(64, 34);
    }
    if (frame >= 22) dissolve((uint8_t)(frame - 22));
  }

  display.setColor(UIColor::corp_blue);
  display.drawXbm(0, 0, frame_buffer, 128, 64);
  return kFrameIntervalMs;
}

} // namespace mercury_boot
