#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <helpers/ui/DisplayDriver.h>

// Project Mercury cinematic boot sequence for the Heltec V3 128x64 OLED.
// Pure 1-bit artwork: all shading is produced with deliberate pixel dithering.
namespace mercury_boot {

static constexpr uint16_t kFrameIntervalMs = 100;
static constexpr uint8_t kFrameCount = 96; // 9.6 seconds
static constexpr uint16_t kFrameBytes = 128 * 64 / 8;
static uint8_t frame_buffer[kFrameBytes];

static inline void pixel(int x, int y) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
  frame_buffer[y * 16 + (x >> 3)] |= (uint8_t)(0x80U >> (x & 7));
}
static inline void line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1-x0), sx = x0<x1 ? 1 : -1;
  int dy = -abs(y1-y0), sy = y0<y1 ? 1 : -1, err = dx+dy;
  for (;;) {
    pixel(x0,y0);
    if (x0==x1 && y0==y1) break;
    int e2=2*err;
    if (e2>=dy) { err+=dy; x0+=sx; }
    if (e2<=dx) { err+=dx; y0+=sy; }
  }
}
static inline void rect(int x,int y,int w,int h) {
  line(x,y,x+w-1,y); line(x,y+h-1,x+w-1,y+h-1);
  line(x,y,x,y+h-1); line(x+w-1,y,x+w-1,y+h-1);
}
static inline void ellipse(int cx,int cy,int rx,int ry) {
  int px=cx+rx, py=cy;
  for (int i=1;i<=64;i++) {
    float a=6.28318530718f*i/64.0f;
    int x=(int)lroundf(cx+rx*cosf(a)), y=(int)lroundf(cy+ry*sinf(a));
    line(px,py,x,y); px=x; py=y;
  }
}
static inline uint8_t bayer8(uint8_t x,uint8_t y) {
  static const uint8_t m[8][8]={
    {0,48,12,60,3,51,15,63},{32,16,44,28,35,19,47,31},
    {8,56,4,52,11,59,7,55},{40,24,36,20,43,27,39,23},
    {2,50,14,62,1,49,13,61},{34,18,46,30,33,17,45,29},
    {10,58,6,54,9,57,5,53},{42,26,38,22,41,25,37,21}
  };
  return m[y&7][x&7];
}
static inline uint32_t hash(uint32_t n) {
  n ^= n >> 16; n *= 0x7feb352dUL; n ^= n >> 15;
  n *= 0x846ca68bUL; n ^= n >> 16; return n;
}
static inline void drawStars(uint8_t reveal, uint8_t frame) {
  // Fixed star positions keep the scene stable; a few stars twinkle.
  for (uint8_t i=0;i<27;i++) {
    uint32_t h=hash((uint32_t)i*7919U+17U);
    int x=3+(h%122), y=3+((h>>8)%43);
    if (i*3U > reveal) continue;
    pixel(x,y);
    if ((i%7)==0 && ((frame/3+i)&1)) {
      pixel(x-1,y); pixel(x+1,y); pixel(x,y-1); pixel(x,y+1);
    }
  }
  // Small distant world in the upper-left quadrant.
  ellipse(19,15,4,4);
  pixel(17,13); pixel(18,12); pixel(20,12);
  pixel(21,14); pixel(19,16);
  // Crescent moon at upper right, stippled to read cleanly at native scale.
  ellipse(105,14,7,7);
  for (int y=8;y<=20;y++) for (int x=100;x<=111;x++) {
    int dx=x-105,dy=y-14;
    if (dx*dx+dy*dy<=49 && (x-99)*(x-99)+(y-14)*(y-14)>38)
      if (((x+y)&1)==0) pixel(x,y);
  }
}
static inline void drawEarth(uint8_t progress) {
  if (!progress) return;
  // Earth's curved limb rises from below the display.
  const int cx=65, cy=91, rx=77, ry=45;
  int rise=(int)(progress*9U/28U);
  for (int x=0;x<128;x++) {
    float q=((float)(x-cx)*(float)(x-cx))/((float)rx*rx);
    if (q>1.0f) continue;
    int y=(int)lroundf(cy-ry*sqrtf(1.0f-q))-rise;
    if (y>=0 && y<64) {
      pixel(x,y);
      if (x%3==0 && y+2<64) pixel(x,y+2);
    }
  }
  // Ocean/cloud texture: sparse, deterministic stipple below the horizon.
  for (int y=30;y<64;y++) for (int x=0;x<128;x++) {
    int yy=y+rise;
    int dx=x-cx;
    int inside=(dx*dx*45*45 + (yy-cy)*(yy-cy)*77*77) <= 77*77*45*45;
    if (inside && bayer8((uint8_t)x,(uint8_t)y)<23 && ((x*3+y*5)%7)<4)
      pixel(x,y);
  }
  // Stylised continental silhouettes and cloud bands, clipped visually by the limb.
  if (progress>12) {
    line(22,51,29,47); line(29,47,34,48); line(34,48,39,43);
    line(39,43,46,44); line(46,44,49,48); line(49,48,44,52);
    line(76,45,82,42); line(82,42,88,44); line(88,44,93,41);
    line(93,41,99,44); line(99,44,104,49);
    line(12,57,25,54); line(25,54,34,55);
    line(91,55,102,51); line(102,51,115,53);
  }
  if (progress>20) {
    // Fine cloud streaks add scale without turning the tiny screen muddy.
    line(4,47,13,45); line(53,57,62,54); line(65,54,73,56);
    line(108,46,118,44);
  }
}
static inline void drawRocket(int x,int y,uint8_t thrust) {
  // A recognisable spacecraft pointing right. This is deliberately NOT the
  // Mercury winged-foot emblem: fuselage, pointed nose, fins and porthole.
  line(x-11,y-2,x-7,y-4); line(x-7,y-4,x+5,y-4);
  line(x+5,y-4,x+11,y); line(x+11,y,x+5,y+4);
  line(x+5,y+4,x-7,y+4); line(x-7,y+4,x-11,y+2);
  line(x-11,y+2,x-11,y-2);
  line(x+5,y-4,x+2,y-7); line(x+2,y-7,x-3,y-4);
  line(x+5,y+4,x+2,y+7); line(x+2,y+7,x-3,y+4);
  rect(x-3,y-2,5,5); // cockpit window
  pixel(x-1,y-1);
  // Engine bell and animated exhaust.
  line(x-11,y-2,x-14,y-3); line(x-14,y-3,x-14,y+3); line(x-14,y+3,x-11,y+2);
  if (thrust) {
    int len=3+(thrust%5);
    for (int i=1;i<=len;i++) {
      int px=x-14-i*2;
      if (px>=0) {
        pixel(px,y + ((i&1)?-1:1));
        if (i%3==0) pixel(px,y);
      }
    }
  }
}
static inline void drawScene(uint8_t frame) {
  uint8_t star_reveal=frame<12 ? (uint8_t)(frame*3) : 36;
  drawStars(star_reveal,frame);
  uint8_t earth=frame<12 ? 0 : (frame<28 ? (uint8_t)(frame-11) : 28);
  drawEarth(earth);
  if (frame>=29 && frame<=56) {
    float t=(float)(frame-29)/27.0f;
    float ease=t*t*(3.0f-2.0f*t);
    int x=-16+(int)lroundf(157.0f*ease);
    int y=38-(int)lroundf(13.0f*ease);
    drawRocket(x,y,(uint8_t)(frame%7));
  }
  // A few exhaust particles linger after the spacecraft has left.
  if (frame>=53 && frame<=62) {
    uint8_t fade=(uint8_t)(62-frame);
    for (uint8_t i=0;i<10;i++) {
      int x=10+(i*11)+(frame-53)*2;
      int y=34+(i%3)*3;
      if (i<fade) pixel(x,y);
    }
  }
}
static inline void dissolve(uint8_t amount) {
  // Ordered spatial dissolve: monochrome pixels disappear in a soft-looking
  // expanding pattern without pretending the panel supports greyscale.
  for (int y=0;y<64;y++) for (int x=0;x<128;x++) {
    uint8_t mask=(uint8_t)(0x80U>>(x&7));
    uint8_t& v=frame_buffer[y*16+(x>>3)];
    if ((v&mask) && bayer8((uint8_t)x,(uint8_t)y)<amount*8U)
      v&=(uint8_t)~mask;
  }
}

static inline void drawMercuryEmblem(uint8_t reveal) {
  // Raise the complete globe-and-winged-cap artwork by four pixels to balance
  // the title card on the 128x64 OLED. Keep the PROJECT/MERCURY text baseline.
  constexpr int8_t kEmblemYOffset = -4;
  const auto ey = [](int y) { return y + kEmblemYOffset; };

  if (reveal >= 1) ellipse(64,ey(19),16,15);
  if (reveal >= 3) ellipse(64,ey(19),7,15);
  if (reveal >= 4) ellipse(64,ey(19),12,15);
  if (reveal >= 5) ellipse(64,ey(19),16,6);
  if (reveal >= 6) line(48,ey(19),80,ey(19));

  if (reveal >= 8) {
    line(45,ey(25),80,ey(19)); line(80,ey(19),84,ey(20));
    line(84,ey(20),78,ey(24)); line(78,ey(24),45,ey(27));
    line(45,ey(27),45,ey(25));
  }
  if (reveal >= 10) {
    line(57,ey(20),59,ey(12)); line(59,ey(12),64,ey(8));
    line(64,ey(8),70,ey(11)); line(70,ey(11),72,ey(19));
    line(59,ey(13),69,ey(13)); line(60,ey(16),70,ey(16));
  }
  if (reveal >= 12) {
    line(57,ey(17),49,ey(13)); line(49,ey(13),43,ey(12));
    line(43,ey(12),48,ey(17)); line(48,ey(17),54,ey(20));
    line(71,ey(16),78,ey(10)); line(78,ey(10),87,ey(7));
    line(87,ey(7),82,ey(14)); line(82,ey(14),75,ey(19));
  }
  if (reveal >= 14) {
    line(48,ey(15),43,ey(15)); line(43,ey(15),39,ey(13));
    line(78,ey(13),84,ey(11)); line(84,ey(11),90,ey(8));
    pixel(64,ey(6)); pixel(66,ey(7));
  }
}

static inline uint16_t render(DisplayDriver& display,uint32_t elapsed_ms) {
  memset(frame_buffer,0,sizeof(frame_buffer));
  uint8_t frame=(uint8_t)(elapsed_ms/kFrameIntervalMs);
  if (frame>=kFrameCount) frame=kFrameCount-1;

  if (frame<=64) {
    drawScene(frame);
    if (frame>=57) dissolve((uint8_t)(frame-56));
    display.setColor(UIColor::corp_blue);
    display.drawXbm(0,0,frame_buffer,128,64);
  } else if (frame>=73 && frame<=91) {
    // Resolve the Mercury globe-and-winged-cap insignia before revealing its name.
    const uint8_t reveal = (uint8_t)(frame - 72);
    drawMercuryEmblem(reveal);
    display.setColor(UIColor::corp_blue);
    display.drawXbm(0,0,frame_buffer,128,64);

    if (frame>=81) {
      display.setTextSize(1);
      display.drawTextCentered(64,42,"PROJECT");
    }
    if (frame>=84) {
      display.setTextSize(2);
      display.drawTextCentered(64,54,"MERCURY");
    }
    if (frame>=88) {
      // A brief scanline cut hands control to the normal MeshCore interface.
      display.setColor(UIColor::window_bkg);
      display.fillRect(0,32,128,(frame-87)*8);
    }
  }
  return kFrameIntervalMs;
}
} // namespace mercury_boot
