#include "ui.h"
#include "font_data.h"
#include <algorithm>
#include <cmath>

namespace ui {
static Color *fb = nullptr;
void bind(Color *p) { fb = p; }
Color *pixels() { return fb; }
Color mix(Color a, Color b, unsigned alpha) {
  if (alpha >= 255) return b;
  unsigned inv = 255 - alpha;
  unsigned r = (((a >> 11) & 31) * inv + ((b >> 11) & 31) * alpha + 127) / 255;
  unsigned g = (((a >> 5) & 63) * inv + ((b >> 5) & 63) * alpha + 127) / 255;
  unsigned v = ((a & 31) * inv + (b & 31) * alpha + 127) / 255;
  return (r << 11) | (g << 5) | v;
}
void clear(Color c) { if (fb) std::fill_n(fb, W * H, c); }
void rect(int x, int y, int w, int h, Color c) {
  if (!fb || w <= 0 || h <= 0) return;
  int x1 = std::max(0, x), y1 = std::max(0, y);
  int x2 = std::min(W, x + w), y2 = std::min(H, y + h);
  if (x2 <= x1) return;
  for (int yy = y1; yy < y2; ++yy) std::fill_n(fb + yy * W + x1, x2 - x1, c);
}
void roundRect(int x, int y, int w, int h, int r, Color c) {
  if (w <= 0 || h <= 0) return;
  r = std::max(0, std::min(r, std::min(w, h) / 2));
  if (!r) { rect(x, y, w, h, c); return; }
  rect(x, y + r, w, h - 2*r, c);
  for (int i = 0; i < r; ++i) {
    int dy = r - i - 1;
    int inset = r - int(std::sqrt(float(r*r - dy*dy)));
    rect(x + inset, y + i, w - 2*inset, 1, c);
    rect(x + inset, y + h - 1 - i, w - 2*inset, 1, c);
  }
}
void circle(int x, int y, int r, Color c) {
  if (r < 0) return;
  for (int dy = -r; dy <= r; ++dy) {
    int dx = int(std::sqrt(float(r*r - dy*dy)));
    rect(x - dx, y + dy, 2*dx + 1, 1, c);
  }
}
void line(int x0, int y0, int x1, int y1, int width, Color c) {
  int dx = std::abs(x1-x0), sx = x0 < x1 ? 1 : -1;
  int dy = -std::abs(y1-y0), sy = y0 < y1 ? 1 : -1, err = dx+dy;
  for (;;) {
    if (width <= 1) rect(x0,y0,1,1,c); else circle(x0,y0,width/2,c);
    if (x0 == x1 && y0 == y1) break;
    int e = 2*err;
    if (e >= dy) { err += dy; x0 += sx; }
    if (e <= dx) { err += dx; y0 += sy; }
  }
}
static int fontIndex(int size) { return size <= 20 ? 0 : size <= 24 ? 1 : size <= 32 ? 2 : 3; }
static const int sizes[] = {20,24,32,40};
static uint32_t nextCode(const char *&s) {
  uint8_t a = uint8_t(*s++);
  if (a < 128) return a;
  int count = a < 224 ? 1 : a < 240 ? 2 : 3;
  uint32_t cp = a & (count == 1 ? 31 : count == 2 ? 15 : 7);
  while (count-- && *s) cp = (cp << 6) | (uint8_t(*s++) & 63);
  return cp;
}
static const FontGlyph *glyph(int fi, uint32_t cp) {
  int lo=0, hi=FONT_COUNT;
  while (lo < hi) {
    int mid=(lo+hi)/2;
    if (FONT_GLYPHS[fi][mid].cp < cp) lo=mid+1; else hi=mid;
  }
  if (lo < FONT_COUNT && FONT_GLYPHS[fi][lo].cp == cp) return &FONT_GLYPHS[fi][lo];
  return nullptr;
}
int textWidth(const char *s, int size) {
  int fi=fontIndex(size), w=0;
  while (*s) { auto g=glyph(fi,nextCode(s)); if (g) w += g->advance; }
  return w;
}
void text(int x, int cy, const char *s, int size, Color c) {
  if (!fb) return;
  int fi=fontIndex(size), baseline=cy + sizes[fi]*35/100;
  while (*s) {
    auto g=glyph(fi,nextCode(s));
    if (!g) continue;
    int gx=x+g->dx, gy=baseline+g->dy;
    for (int yy=0; yy<g->h; ++yy) for (int xx=0; xx<g->w; ++xx) {
      int px=gx+xx, py=gy+yy, idx=yy*g->w+xx;
      if (px<0 || px>=W || py<0 || py>=H) continue;
      uint8_t b=FONT_PIXELS[g->offset+idx/2];
      unsigned a=((idx & 1) ? (b & 15) : (b >> 4))*17;
      if (a) fb[py*W+px]=mix(fb[py*W+px],c,a);
    }
    x += g->advance;
  }
}
void center(int cx, int cy, const char *s, int size, Color c) { text(cx-textWidth(s,size)/2,cy,s,size,c); }
void button(int x, int y, int w, int h, const char *label, Color accent, bool filled) {
  roundRect(x,y,w,h,14,filled ? accent : EDGE);
  if (!filled) roundRect(x+1,y+1,w-2,h-2,13,PANEL);
  center(x+w/2,y+h/2,label,24,filled ? BG : accent);
}
void arrow(int cx, int cy, int dir, int size, Color c) {
  int d=size/2, t=std::max(2,size/7);
  // Rotate a right-facing chevron into the requested direction.
  const int vx[4]={0,1,0,-1}, vy[4]={-1,0,1,0};
  int ux=vx[dir&3], uy=vy[dir&3], px=-uy, py=ux;
  int tipx=cx+ux*d/2, tipy=cy+uy*d/2;
  line(cx-ux*d/2+px*d,cy-uy*d/2+py*d,tipx,tipy,t,c);
  line(tipx,tipy,cx-ux*d/2-px*d,cy-uy*d/2-py*d,t,c);
}
static void triangle(int ax,int ay,int bx,int by,int cx,int cy,Color c) {
  int ymin=std::min(ay,std::min(by,cy)), ymax=std::max(ay,std::max(by,cy));
  for (int y=ymin;y<=ymax;++y) {
    int xs[3],n=0;
    const int x[3]={ax,bx,cx}, yy[3]={ay,by,cy};
    for(int i=0;i<3;++i) {int j=(i+1)%3; if(yy[i]==yy[j]) continue;
      if(y>=std::min(yy[i],yy[j]) && y<=std::max(yy[i],yy[j])) xs[n++]=x[i]+(x[j]-x[i])*(y-yy[i])/(yy[j]-yy[i]); }
    if(n>=2) { int l=xs[0],r=xs[0]; for(int i=1;i<n;++i){l=std::min(l,xs[i]);r=std::max(r,xs[i]);} rect(l,y,r-l+1,1,c); }
  }
}
void symbol(int x,int y,int size,int id,Color c) {
  int m=size/2, r=size*36/100, cx=x+m, cy=y+m;
  switch(id%8) {
    case 0: circle(cx,cy,r,c); break;
    case 1: triangle(cx,cy-r,cx-r,cy,cx+r,cy,c); triangle(cx-r,cy,cx+r,cy,cx,cy+r,c); break;
    case 2: triangle(cx,cy-r,cx-r,cy+r,cx+r,cy+r,c); break;
    case 3: roundRect(cx-r,cy-r,2*r,2*r,r/4,c); break;
    case 4: rect(cx-r/3,cy-r,2*(r/3)+1,2*r+1,c); rect(cx-r,cy-r/3,2*r+1,2*(r/3)+1,c); break;
    case 5: circle(cx-r/2,cy-r/3,r/2,c); circle(cx+r/2,cy-r/3,r/2,c); triangle(cx-r,cy-r/4,cx+r,cy-r/4,cx,cy+r,c); break;
    case 6: circle(cx,cy,r,c); circle(cx,cy,r*2/3,PANEL); circle(cx,cy,r/3,c); break;
    case 7: triangle(cx-r,cy,cx-r/2,cy-r,cx+r/2,cy-r,c); rect(cx-r/2,cy-r, r,r*2,c); triangle(cx-r,cy,cx-r/2,cy+r,cx+r/2,cy+r,c); triangle(cx+r,cy,cx+r/2,cy-r,cx+r/2,cy+r,c); break;
  }
}
} // namespace ui
