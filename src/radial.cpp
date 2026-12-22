// Right-click radial menu: 8 quick tools on the inner ring, 8 colors on the outer ring.
#include "app.h"
#include <cmath>
using namespace Gdiplus;

namespace {
struct Item { int kind; int id; float x, y, r; };   // kind: 0 tool, 1 color, 2 close; x,y relative to the centre
std::vector<Item> items;
int hov = -1;
int winX = 0, winY = 0;
const uint32_t COLORS[8] = {0xFFFF3B30u, 0xFFFF9500u, 0xFFFFCC00u, 0xFF34C759u, 0xFF0A84FFu, 0xFFAF52DEu, 0xFF000000u, 0xFFFFFFFFu};
const int TOOL_ICON[8] = {IC_PEN, IC_HL, IC_ERASER, IC_ARROW, IC_CIRCLE, IC_TEXT, IC_MARKER, IC_UNDO};
bool open_ = false;

void paint() {
  Graphics& g = *A.radl.g;
  A.radl.clear(0);
  float S = uiScale(), W = (float)A.radl.w, c = W / 2;
  SolidBrush disc(Color(150, 24, 26, 32)); g.FillEllipse(&disc, 2.f, 2.f, W - 4, W - 4);
  Pen edge(Color(50, 255, 255, 255), 1.f); g.DrawEllipse(&edge, 2.f, 2.f, W - 4, W - 4);
  for (size_t i = 0; i < items.size(); i++) {
    const Item& it = items[i]; float x = c + it.x, y = c + it.y; bool h = (int)i == hov;
    if (it.kind == 1) {
      uint32_t col = COLORS[it.id]; SolidBrush b(Color(255, (col >> 16) & 255, (col >> 8) & 255, col & 255));
      float r = it.r * (h ? 1.2f : 1.f); g.FillEllipse(&b, x - r, y - r, 2 * r, 2 * r);
      Pen p(Color(200, 255, 255, 255), 2.f * S); g.DrawEllipse(&p, x - r, y - r, 2 * r, 2 * r);
    } else {
      SolidBrush b(h ? Color(255, 10, 132, 255) : Color(245, 24, 26, 32)); g.FillEllipse(&b, x - it.r, y - it.r, 2 * it.r, 2 * it.r);
      Pen p(Color(70, 255, 255, 255), 1.f); g.DrawEllipse(&p, x - it.r, y - it.r, 2 * it.r, 2 * it.r);
      int ic = it.kind == 2 ? IC_CROSS : TOOL_ICON[it.id]; float isz = it.r * 1.1f;
      drawIcon(g, ICON_SPECS[ic], x - isz / 2, y - isz / 2, isz, Color(255, 255, 255, 255), 2.f);
    }
  }
}
void present() {
  POINT dst = {winX, winY}, src = {0, 0}; SIZE sz = {A.radl.w, A.radl.h};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(A.rad, nullptr, &dst, &sz, A.radl.dc, &src, 0, &bf, ULW_ALPHA);
}
int hit(int lx, int ly) {
  float c = A.radl.w / 2.f;
  for (int i = (int)items.size() - 1; i >= 0; i--) {
    float dx = lx - (c + items[i].x), dy = ly - (c + items[i].y);
    if (std::hypot(dx, dy) <= items[i].r * 1.25f) return i;
  }
  return -1;
}
void run(const Item& it) {
  if (it.kind == 1) { canvasQuickColor(COLORS[it.id]); return; }
  if (it.kind == 2) return;
  switch (it.id) {
    case 0: canvasPickTool(sp::Tool::Pen); break; case 1: canvasPickTool(sp::Tool::Hl); break; case 2: canvasPickTool(sp::Tool::Eraser); break;
    case 3: canvasPickTool(sp::Tool::Arrow); break; case 4: canvasPickTool(sp::Tool::Circle); break; case 5: canvasPickTool(sp::Tool::Text); break;
    case 6: canvasPickTool(sp::Tool::Marker); break; case 7: canvasUndo(); break;
  }
}
}  // namespace

bool radialIsOpen() { return open_; }
void radialClose() { if (open_) { open_ = false; hov = -1; ShowWindow(A.rad, SW_HIDE); } }

void radialOpen(int sx, int sy) {
  if (!A.rad) return;
  float S = uiScale();
  int W = (int)std::lround(290 * S);
  MONITORINFO mi = {}; mi.cbSize = sizeof(mi);
  GetMonitorInfo(MonitorFromPoint(POINT{sx, sy}, MONITOR_DEFAULTTOPRIMARY), &mi);
  winX = std::max((int)mi.rcWork.left, std::min(sx - W / 2, (int)mi.rcWork.right - W));
  winY = std::max((int)mi.rcWork.top, std::min(sy - W / 2, (int)mi.rcWork.bottom - W));
  if (A.radl.w != W) A.radl.create(W, W);
  items.clear();
  const float PI2 = 6.2831853f;
  for (int i = 0; i < 8; i++) {
    float a = -PI2 / 4 + i * PI2 / 8;
    items.push_back({0, i, std::cos(a) * 66 * S, std::sin(a) * 66 * S, 19 * S});
  }
  for (int i = 0; i < 8; i++) {
    float a = -PI2 / 4 + (i + 0.5f) * PI2 / 8;
    items.push_back({1, i, std::cos(a) * 109 * S, std::sin(a) * 109 * S, 12.5f * S});
  }
  items.push_back({2, 0, 0, 0, 14 * S});
  hov = -1; open_ = true;
  paint(); present();
  ShowWindow(A.rad, SW_SHOWNA);
  SetWindowPos(A.rad, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

LRESULT CALLBACK RadProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_POINTERUPDATE: case WM_POINTERDOWN: case WM_POINTERLEAVE: {
      if (m == WM_POINTERLEAVE) { if (hov != -1) { hov = -1; paint(); present(); } return 0; }
      POINTER_INFO pi;
      if (!GetPointerInfo(GET_POINTERID_WPARAM(wp), &pi)) return 0;
      int lx = pi.ptPixelLocation.x - winX, ly = pi.ptPixelLocation.y - winY;
      int i = hit(lx, ly);
      if (m == WM_POINTERUPDATE) { if (i != hov) { hov = i; paint(); present(); } return 0; }
      if (pi.pointerType == PT_MOUSE && !(pi.pointerFlags & (POINTER_FLAG_FIRSTBUTTON))) return 0;
      Item it = i >= 0 ? items[i] : Item{2, 0, 0, 0, 0};
      radialClose();
      run(it);
      return 0;
    }
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
  }
  return DefWindowProcW(h, m, wp, lp);
}
