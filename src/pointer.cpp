// Presentation tools that follow the mouse while clicks pass through to the app below:
// laser pointer, spotlight, live magnifier and mouse halo.
#include "app.h"
#include <cmath>
using namespace Gdiplus;

namespace {
Layer tmp;                       // screen grab for the magnifier
POINT lastPos = {-99999, -99999};
unsigned lastKey = 0;
bool running = false;

unsigned contentKey() {
  unsigned k = (unsigned)A.ptool * 1000003u;
  k ^= (unsigned)(pointerSize()) * 7919u;
  if (uint32_t* c = pointerColor()) k ^= *c;
  return k;
}

void placeLayer(int x, int y) {
  POINT dst = {x, y}, src = {0, 0}; SIZE sz = {A.ptrl.w, A.ptrl.h};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(A.ptr, nullptr, &dst, &sz, A.ptrl.dc, &src, 0, &bf, ULW_ALPHA);
}

void drawLaser() {
  int R = (int)std::max(2.f, A.sizeLaser), G = R * 3, W = 2 * G + 2;
  A.ptrl.create(W, W); A.ptrl.clear(0);
  Graphics& g = *A.ptrl.g;
  uint32_t c = A.colorLaser; BYTE r = (c >> 16) & 255, gg = (c >> 8) & 255, b = c & 255;
  GraphicsPath gp; gp.AddEllipse(0, 0, W - 1, W - 1);
  PathGradientBrush pb(&gp);
  pb.SetCenterColor(Color(190, r, gg, b));
  Color sc(0, r, gg, b); INT n = 1; pb.SetSurroundColors(&sc, &n);
  g.FillPath(&pb, &gp);
  SolidBrush core(Color(255, r, gg, b)); g.FillEllipse(&core, (float)(G + 1 - R), (float)(G + 1 - R), (float)(2 * R), (float)(2 * R));
  SolidBrush hot(Color(200, 255, 255, 255)); g.FillEllipse(&hot, (float)(G + 1 - R / 2), (float)(G + 1 - R / 2), (float)R, (float)R);
}

void drawHalo() {
  int R = (int)std::max(8.f, A.sizeHalo), W = 2 * R + 8;
  A.ptrl.create(W, W); A.ptrl.clear(0);
  Graphics& g = *A.ptrl.g;
  uint32_t c = A.colorHalo; BYTE r = (c >> 16) & 255, gg = (c >> 8) & 255, b = c & 255;
  SolidBrush fill(Color(82, r, gg, b)); g.FillEllipse(&fill, 4.f, 4.f, (float)(2 * R), (float)(2 * R));
  Pen ring(Color(217, r, gg, b), 2.5f); g.DrawEllipse(&ring, 4.f, 4.f, (float)(2 * R), (float)(2 * R));
}

// Live magnifier: grabs the screen around the cursor (our own windows are excluded from capture
// through WDA_EXCLUDEFROMCAPTURE), enlarges it, and overlays the drawings.
void drawLoupe(int cx, int cy) {
  int R = (int)std::max(30.f, A.sizeLoupe), D = 2 * R, pad = 4, W = D + 2 * pad;
  if (A.ptrl.w != W) A.ptrl.create(W, W);
  if (tmp.w != D) tmp.create(D, D);
  A.ptrl.clear(0);
  float z = std::max(1.2f, A.zoom);
  int sw = (int)std::lround(D / z), sx = cx - sw / 2, sy = cy - sw / 2;
  HDC sdc = GetDC(nullptr);
  SetStretchBltMode(tmp.dc, HALFTONE); SetBrushOrgEx(tmp.dc, 0, 0, nullptr);
  StretchBlt(tmp.dc, 0, 0, D, D, sdc, sx, sy, sw, sw, SRCCOPY | CAPTUREBLT);
  ReleaseDC(nullptr, sdc);
  size_t n = (size_t)D * D;
  for (size_t i = 0; i < n; i++) tmp.bits[i] |= 0xFF000000u;
  Graphics& g = *A.ptrl.g;
  g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
  GraphicsPath cp; cp.AddEllipse((float)pad, (float)pad, (float)D, (float)D);
  g.SetClip(&cp);
  g.DrawImage(tmp.gb, pad, pad, D, D);
  if (A.base.gb) g.DrawImage(A.base.gb, Rect(pad, pad, D, D), sx - A.vx, sy - A.vy, sw, sw, UnitPixel);
  g.ResetClip();
  Pen shadow(Color(90, 0, 0, 0), 5.f); g.DrawEllipse(&shadow, (float)pad, (float)pad, (float)D, (float)D);
  Pen ring(Color(255, 255, 255, 255), 3.f); g.DrawEllipse(&ring, (float)pad, (float)pad, (float)D, (float)D);
}

void updateSpot(int cx, int cy) {
  int R = (int)std::max(40.f, A.sizeSpot);
  HRGN full = CreateRectRgn(0, 0, A.vw, A.vh);
  HRGN hole = CreateEllipticRgn(cx - A.vx - R, cy - A.vy - R, cx - A.vx + R, cy - A.vy + R);
  CombineRgn(full, full, hole, RGN_DIFF);
  DeleteObject(hole);
  SetWindowRgn(A.dim, full, TRUE);   // the window owns the region from now on
}
}  // namespace

LRESULT CALLBACK PtrProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_TIMER: if (wp == 1) pointerTick(); return 0;
    case WM_ERASEBKGND: return 1;
  }
  return DefWindowProcW(h, m, wp, lp);
}
LRESULT CALLBACK DimProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect((HDC)wp, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; }
  }
  return DefWindowProcW(h, m, wp, lp);
}

void pointerRelayout() {
  if (A.dim) SetWindowPos(A.dim, HWND_TOPMOST, A.vx, A.vy, A.vw, A.vh, SWP_NOACTIVATE);
  lastPos = {-99999, -99999};
}

void pointerTick() {
  if (!running) return;
  POINT c; GetCursorPos(&c);
  if (A.ptool == P_SPOT) {
    if (c.x != lastPos.x || c.y != lastPos.y) { lastPos = c; updateSpot(c.x, c.y); }
    return;
  }
  if (A.ptool == P_LOUPE) {
    drawLoupe(c.x, c.y);
    placeLayer(c.x - A.ptrl.w / 2, c.y - A.ptrl.h / 2);
    lastPos = c;
    return;
  }
  unsigned key = contentKey();
  if (key != lastKey || A.ptrl.w == 0) {
    if (A.ptool == P_LASER) drawLaser(); else drawHalo();
    lastKey = key; lastPos = {-99999, -99999};
  }
  if (c.x != lastPos.x || c.y != lastPos.y) { lastPos = c; placeLayer(c.x - A.ptrl.w / 2, c.y - A.ptrl.h / 2); }
}

void pointerApply() {
  if (!A.ptr || !A.dim) return;
  bool on = A.ptoolOn && !A.drawMode && canvasVisible();
  if (!on) {
    if (running) { KillTimer(A.ptr, 1); running = false; }
    ShowWindow(A.ptr, SW_HIDE); ShowWindow(A.dim, SW_HIDE);
    return;
  }
  if (!running) { running = true; SetTimer(A.ptr, 1, 8, nullptr); }
  lastPos = {-99999, -99999}; lastKey = 0;
  if (A.ptool == P_SPOT) {
    ShowWindow(A.ptr, SW_HIDE);
    POINT c; GetCursorPos(&c); updateSpot(c.x, c.y); lastPos = c;
    ShowWindow(A.dim, SW_SHOWNA);
  } else {
    ShowWindow(A.dim, SW_HIDE);
    ShowWindow(A.ptr, SW_SHOWNA);
    pointerTick();
  }
  SetWindowPos(A.ui, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);   // keep the toolbar above
}
