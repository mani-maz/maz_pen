#include "app.h"
#include <commdlg.h>
#include <shlobj.h>
#include <cmath>
using namespace Gdiplus;

namespace {

struct PtrInfo {
  UINT id = 0; POINTER_INPUT_TYPE type = PT_MOUSE;
  float x = 0, y = 0, pressure = -1;
  bool eraserEnd = false, barrel = false, contact = false, left = false, right = false;
  int touchW = 0;
};

struct Live {
  bool active = false;
  sp::Stroke s;
  sp::Smoother sm;
  sp::Pt raw;
  bool strokeErase = false, moved = false;
  std::vector<std::pair<int, sp::Stroke>> acc;
  float lastX = 0, lastY = 0;
  RECT lastBox = {0, 0, 0, 0};
} L;

struct SelDrag {
  bool on = false, changed = false; int kind = 0;            // 1 move, 2 resize
  sp::Stroke before, cur; float sx = 0, sy = 0, ax = 0, ay = 0, cx = 0, cy = 0;
} SD;
sp::Stroke textS;                       // text being typed
// "hold a tool key = temporary tool": remember what was active before
struct HoldPrev { bool drawMode, selectMode, ptoolOn; sp::Tool tool; int ptool; } holdPrev = {true, false, false, sp::Tool::Pen, 0};
int holdKey = 0; DWORD holdT0 = 0;
sp::Stroke editBefore; bool editHas = false;   // pending colour / size edit of the selection

struct FadeItem { sp::Stroke s; DWORD t0; };
std::vector<FadeItem> fades;
RECT fadeBox = {0, 0, 0, 0};
bool firstPresent = true;
bool ringOn = false; float ringX = 0, ringY = 0, ringR = 0;
DWORD lastPenTime = 0;
const int FADE_OUT_MS = 900;

RECT rc(float x0, float y0, float x1, float y1, float pad) {
  RECT r; r.left = (LONG)std::floor(std::min(x0, x1) - pad); r.top = (LONG)std::floor(std::min(y0, y1) - pad);
  r.right = (LONG)std::ceil(std::max(x0, x1) + pad); r.bottom = (LONG)std::ceil(std::max(y0, y1) + pad);
  return r;
}
RECT unite(const RECT& a, const RECT& b) {
  if (a.right <= a.left || a.bottom <= a.top) return b;
  if (b.right <= b.left || b.bottom <= b.top) return a;
  RECT r = {std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right), std::max(a.bottom, b.bottom)};
  return r;
}
bool visibleNow() { return !A.hidden && !A.mini; }
bool strokeTool() { return A.drawMode && !A.selectMode && sp::isPointTool(A.tool); }

bool readPointer(WPARAM wp, PtrInfo& o) {
  o.id = GET_POINTERID_WPARAM(wp);
  POINTER_INFO pi;
  if (!GetPointerInfo(o.id, &pi)) return false;
  o.type = pi.pointerType;
  o.x = (float)pi.ptPixelLocation.x - A.vx;
  o.y = (float)pi.ptPixelLocation.y - A.vy;
  o.contact = (pi.pointerFlags & POINTER_FLAG_INCONTACT) != 0;
  o.left = (pi.pointerFlags & POINTER_FLAG_FIRSTBUTTON) != 0;
  o.right = (pi.pointerFlags & POINTER_FLAG_SECONDBUTTON) != 0;
  if (o.type == PT_PEN) {
    POINTER_PEN_INFO pe;
    if (GetPointerPenInfo(o.id, &pe)) {
      if (pe.penMask & PEN_MASK_PRESSURE) o.pressure = pe.pressure / 1024.f;
      o.eraserEnd = (pe.penFlags & (PEN_FLAG_ERASER | PEN_FLAG_INVERTED)) != 0;
      o.barrel = (pe.penFlags & PEN_FLAG_BARREL) != 0;
    }
    o.left = o.contact;
  } else if (o.type == PT_TOUCH) {
    POINTER_TOUCH_INFO ti;
    if (GetPointerTouchInfo(o.id, &ti)) o.touchW = std::max(ti.rcContact.right - ti.rcContact.left, ti.rcContact.bottom - ti.rcContact.top);
    o.left = o.contact;
  }
  return true;
}

void updateRing(float x, float y, bool on, float r) {
  RECT oldR = ringOn ? rc(ringX, ringY, ringX, ringY, ringR + 4) : RECT{0, 0, 0, 0};
  ringOn = on; ringX = x; ringY = y; ringR = r;
  RECT nr = on ? rc(x, y, x, y, r + 4) : RECT{0, 0, 0, 0};
  RECT u = unite(oldR, nr);
  if (u.right > u.left) canvasPresent(&u);
}

void startFadeTimer() { SetTimer(A.canvas, 2, 16, nullptr); }

void eraseStrokeAt(float x, float y) {
  float tol = std::max(4.f, L.s.size / 2);
  if (A.doc.eraseAt(x, y, tol, L.acc)) { canvasRedrawBase(); canvasPresent(nullptr); }
}

sp::Stroke* selStroke() { return (A.sel >= 0 && A.sel < (int)A.doc.strokes.size()) ? &A.doc.strokes[A.sel] : nullptr; }

void selectDown(const PtrInfo& o) {
  float x = o.x, y = o.y, sc = uiScale();
  SD = SelDrag();
  if (sp::Stroke* st = selStroke()) {
    sp::Box b = sp::bboxOf(*st);
    float cx[4] = {b.x0, b.x1, b.x0, b.x1}, cy[4] = {b.y0, b.y0, b.y1, b.y1};   // nw ne sw se
    for (int k = 0; k < 4; k++) {
      if (std::hypot(x - cx[k], y - cy[k]) < 12 * sc) {
        SD.on = true; SD.kind = 2; SD.before = *st; SD.cur = *st;
        SD.ax = cx[3 - k]; SD.ay = cy[3 - k]; SD.cx = cx[k]; SD.cy = cy[k];
        canvasRedrawBase(A.sel); canvasPresent(nullptr);
        return;
      }
    }
  }
  int hit = -1;
  if (sp::Stroke* st = selStroke()) {
    sp::Box b = sp::bboxOf(*st);
    if (x >= b.x0 - 4 && x <= b.x1 + 4 && y >= b.y0 - 4 && y <= b.y1 + 4) hit = A.sel;
  }
  if (hit < 0) for (int i = (int)A.doc.strokes.size() - 1; i >= 0; i--) if (sp::hitStroke(A.doc.strokes[i], x, y, 8 * sc)) { hit = i; break; }
  A.sel = hit;
  if (hit >= 0) {
    SD.on = true; SD.kind = 1; SD.before = A.doc.strokes[hit]; SD.cur = SD.before; SD.sx = x; SD.sy = y;
    canvasRedrawBase(hit);
  }
  canvasPresent(nullptr); uiRefresh();
}

void selectMove(const PtrInfo& o) {
  if (!SD.on) return;
  sp::Box ob = sp::bboxOf(SD.cur);
  RECT oldR = rc(ob.x0, ob.y0, ob.x1, ob.y1, 20);
  SD.cur = SD.before;
  if (SD.kind == 1) {
    float dx = o.x - SD.sx, dy = o.y - SD.sy;
    if (std::hypot(dx, dy) > 0.5f) SD.changed = true;
    sp::translateStroke(SD.cur, dx, dy);
  } else {
    float dx = SD.cx - SD.ax, dy = SD.cy - SD.ay;
    float sx = std::fabs(dx) > 1 ? (o.x - SD.ax) / dx : 1.f, sy = std::fabs(dy) > 1 ? (o.y - SD.ay) / dy : 1.f;
    sx = std::max(sx, 0.08f); sy = std::max(sy, 0.08f);
    bool uniform = SD.before.t == sp::Tool::Text || SD.before.t == sp::Tool::Marker;
    if (uniform) sx = sy = std::max(sx, sy);
    sp::scaleStroke(SD.cur, SD.ax, SD.ay, sx, sy);
    if (uniform) { SD.cur.size = std::max(4.f, SD.before.size * sx); if (SD.cur.t == sp::Tool::Text) measureText(SD.cur); }
    SD.changed = true;
  }
  sp::Box nb = sp::bboxOf(SD.cur);
  RECT r = unite(oldR, rc(nb.x0, nb.y0, nb.x1, nb.y1, 20));
  canvasPresent(&r);
}

void selectUp() {
  if (!SD.on) return;
  SD.on = false;
  if (sp::Stroke* st = selStroke()) {
    if (SD.changed) { *st = SD.cur; A.doc.commitEdit(A.sel, SD.before); }
  }
  canvasRedrawBase(); canvasPresent(nullptr); uiRefresh();
}

void textBegin(float x, float y) {
  textS = sp::Stroke(); textS.t = sp::Tool::Text; textS.x = x; textS.y = y; textS.size = A.sizeText; textS.color = A.penColor;
  A.textEditing = true;
  updateHotkeys();
  SetForegroundWindow(A.canvas); SetFocus(A.canvas);
  canvasPresent(nullptr);
}
void textCancel() {
  if (!A.textEditing) return;
  A.textEditing = false; updateHotkeys(); canvasPresent(nullptr);
}
void placeMarker(float x, float y) {
  sp::Stroke m; m.t = sp::Tool::Marker; m.x = x; m.y = y; m.n = A.doc.nextMarker(); m.size = A.sizeMarker; m.color = A.penColor;
  drawStroke(*A.base.g, m, false, 1.f, 1);
  A.doc.add(m);
  canvasPresent(nullptr); uiRefresh();
}

void beginStroke(const PtrInfo& o, sp::Tool t) {
  L = Live();
  L.active = true;
  L.s.t = t;
  L.s.size = toolSize(t);
  L.s.color = (t == sp::Tool::Eraser) ? 0xFF000000u : toolColor(t);
  if (sp::isPointTool(t)) {
    sp::Pt p; p.x = o.x; p.y = o.y; p.p = (o.type == PT_PEN && A.pressure && o.pressure > 0) ? o.pressure : -1.f;
    L.s.pts.push_back(p); L.sm.reset(p); L.raw = p; L.lastX = o.x; L.lastY = o.y;
    if (t == sp::Tool::Eraser) {
      if (A.eraserMode == 1) { L.strokeErase = true; eraseStrokeAt(o.x, o.y); }
      else {
        drawStroke(*A.base.g, L.s, false, 1.f, 1);
        RECT r = rc(o.x, o.y, o.x, o.y, L.s.size); canvasPresent(&r);
      }
    } else { RECT r = rc(o.x, o.y, o.x, o.y, L.s.size * 2 + 4); canvasPresent(&r); }
  } else {
    L.s.x0 = L.s.x1 = o.x; L.s.y0 = L.s.y1 = o.y;
  }
}

void moveStroke(const PtrInfo& o) {
  if (!L.active) return;
  if (sp::isPointTool(L.s.t)) {
    sp::Pt raw; raw.x = o.x; raw.y = o.y; raw.p = (o.type == PT_PEN && A.pressure && o.pressure > 0) ? o.pressure : -1.f;
    L.raw = raw;
    if (L.strokeErase) {
      float d = std::hypot(o.x - L.lastX, o.y - L.lastY); int steps = std::max(1, (int)std::ceil(d / 6.f));
      for (int i = 1; i <= steps; i++) eraseStrokeAt(L.lastX + (o.x - L.lastX) * i / steps, L.lastY + (o.y - L.lastY) * i / steps);
      L.lastX = o.x; L.lastY = o.y;
      return;
    }
    sp::Pt p = (L.s.t == sp::Tool::Eraser) ? raw : L.sm.feed(raw, A.smooth);
    const sp::Pt& prev = L.s.pts.back();
    if (std::hypot(p.x - prev.x, p.y - prev.y) < 0.8f) return;
    L.s.pts.push_back(p);
    size_t n = L.s.pts.size();
    if (L.s.t == sp::Tool::Eraser) {
      sp::Stroke seg = L.s; seg.pts = {L.s.pts[n - 2], L.s.pts[n - 1]};
      drawStroke(*A.base.g, seg, false, 1.f, 1);
      RECT r = rc(seg.pts[0].x, seg.pts[0].y, seg.pts[1].x, seg.pts[1].y, L.s.size);
      canvasPresent(&r);
    } else {
      size_t from = n > 5 ? n - 5 : 0;
      float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
      for (size_t i = from; i < n; i++) { x0 = std::min(x0, L.s.pts[i].x); y0 = std::min(y0, L.s.pts[i].y); x1 = std::max(x1, L.s.pts[i].x); y1 = std::max(y1, L.s.pts[i].y); }
      RECT r = rc(x0, y0, x1, y1, L.s.size * 2 + 8);
      canvasPresent(&r);
    }
  } else {
    RECT oldR = rc(L.s.x0, L.s.y0, L.s.x1, L.s.y1, L.s.size * 4 + 6);
    L.s.x1 = o.x; L.s.y1 = o.y;
    if (std::hypot(L.s.x1 - L.s.x0, L.s.y1 - L.s.y0) > 4) L.moved = true;
    RECT r = unite(oldR, rc(L.s.x0, L.s.y0, L.s.x1, L.s.y1, L.s.size * 4 + 6));
    canvasPresent(&r);
  }
}

void endStroke(const PtrInfo& o) {
  if (!L.active) return;
  sp::Stroke s = L.s;
  Live done = L;
  L.active = false;
  if (done.strokeErase) {
    A.doc.commitDel(done.acc);
    canvasPresent(nullptr); uiRefresh();
    return;
  }
  if (sp::isPointTool(s.t)) {
    if (s.t != sp::Tool::Eraser) {
      const sp::Pt& last = s.pts.back();
      if (std::hypot(done.raw.x - last.x, done.raw.y - last.y) > 1.5f) s.pts.push_back(done.raw);
      bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
      if (A.snap || shift) {
        sp::Recognized r = sp::recognize(s.pts);
        if (r.ok) {
          bool wasHl = s.t == sp::Tool::Hl;
          s.t = r.t; s.x0 = r.x0; s.y0 = r.y0; s.x1 = r.x1; s.y1 = r.y1; s.pts.clear();
          if (wasHl) s.alpha = 0.4f;
        }
      }
    }
  } else {
    if (!done.moved) {
      if (s.t == sp::Tool::Line || s.t == sp::Tool::Arrow) { canvasPresent(nullptr); return; }
      float r = 26 + s.size * 1.5f, x = s.x0, y = s.y0;
      s.x0 = x - r; s.y0 = y - r; s.x1 = x + r; s.y1 = y + r;
    }
  }
  (void)o;
  if (A.fade && s.t != sp::Tool::Eraser) {
    fades.push_back({s, GetTickCount()});
    startFadeTimer();
    canvasPresent(nullptr);
  } else {
    if (s.t != sp::Tool::Eraser) drawStroke(*A.base.g, s, false, 1.f, 1);
    A.doc.add(s);
    canvasPresent(nullptr);
  }
  uiRefresh();
}

void onPointer(UINT msg, WPARAM wp) {
  PtrInfo o;
  if (!readPointer(wp, o)) return;
  if (o.type == PT_PEN) lastPenTime = GetTickCount();
  if (!A.drawMode || !visibleNow()) { if (ringOn) updateRing(0, 0, false, 0); return; }

  if (msg == WM_POINTERDOWN) {
    uiCloseFly(); radialClose();
    sp::Tool t = A.tool;
    if (o.type == PT_TOUCH) {
      if (A.touchOff || GetTickCount() - lastPenTime < 900 || o.touchW > (int)(40 * uiScale())) return;
    }
    if (o.type == PT_PEN) {
      if (o.eraserEnd) t = sp::Tool::Eraser;
      else if (o.barrel) {
        if (A.penButton == 1) t = sp::Tool::Eraser;
        else {
          if (A.penButton == 2) canvasUndo();
          else if (A.penButton == 0) radialOpen((int)o.x + A.vx, (int)o.y + A.vy);
          return;
        }
      } else if (!o.contact) return;
    } else if (o.type == PT_MOUSE) {
      if (o.right && !o.left) { radialOpen((int)o.x + A.vx, (int)o.y + A.vy); return; }
      if (!o.left) return;
      SetCapture(A.canvas);
    }
    if (GetForegroundWindow() != A.canvas) SetForegroundWindow(A.canvas);
    if (A.textEditing) canvasCommitText();
    if (A.selectMode && t == A.tool) { selectDown(o); return; }
    if (t == sp::Tool::Text) { textBegin(o.x, o.y); return; }
    if (t == sp::Tool::Marker) { placeMarker(o.x, o.y); return; }
    beginStroke(o, t);
  } else if (msg == WM_POINTERUPDATE) {
    if (SD.on) selectMove(o);
    else if (L.active) { moveStroke(o); }
    bool ring = (L.active ? sp::isPointTool(L.s.t) : strokeTool()) && o.type != PT_TOUCH;
    if (ring) updateRing(o.x, o.y, true, std::max((L.active ? L.s.size : toolSize(A.tool)) / 2.f, 3.f));
    else if (ringOn) updateRing(0, 0, false, 0);
  } else if (msg == WM_POINTERUP) {
    if (SD.on) selectUp();
    else if (L.active) endStroke(o);
    if (o.type == PT_MOUSE) ReleaseCapture();
  }
}

void layoutVirtualScreen() {
  A.vx = GetSystemMetrics(SM_XVIRTUALSCREEN); A.vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
  A.vw = GetSystemMetrics(SM_CXVIRTUALSCREEN); A.vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
}

void fadeTick() {
  DWORD now = GetTickCount(); DWORD hold = (DWORD)A.fadeSecs * 1000;
  RECT cover = fadeBox;
  std::vector<FadeItem> keep;
  RECT nb = {0, 0, 0, 0};
  for (auto& f : fades) {
    if (now - f.t0 < hold + FADE_OUT_MS) {
      keep.push_back(f);
      sp::Box b = sp::bboxOf(f.s); nb = unite(nb, rc(b.x0, b.y0, b.x1, b.y1, 6));
    }
  }
  bool empty = keep.empty();
  fades.swap(keep);
  fadeBox = nb;
  RECT u = unite(cover, nb);
  if (u.right > u.left) canvasPresent(&u);
  if (empty) KillTimer(A.canvas, 2);
}

}  // namespace

/* ---------------- tool helpers ---------------- */
float& toolSize(sp::Tool t) {
  switch (t) {
    case sp::Tool::Hl: return A.sizeHl;
    case sp::Tool::Eraser: return A.sizeEraser;
    case sp::Tool::Pen: return A.sizePen;
    case sp::Tool::Text: return A.sizeText;
    case sp::Tool::Marker: return A.sizeMarker;
    default: return A.sizeShape;
  }
}
float& pointerSize() {
  switch (A.ptool) { case P_SPOT: return A.sizeSpot; case P_LOUPE: return A.sizeLoupe; case P_HALO: return A.sizeHalo; default: return A.sizeLaser; }
}
uint32_t* pointerColor() { return A.ptool == P_LASER ? &A.colorLaser : A.ptool == P_HALO ? &A.colorHalo : nullptr; }
bool canvasVisible() { return visibleNow(); }
uint32_t& toolColor(sp::Tool t) { return t == sp::Tool::Hl ? A.hlColor : A.penColor; }

void canvasQuickColor(uint32_t c) {
  if (A.drawMode && A.selectMode) { canvasEditSel(true, c, 0, true); return; }
  if (!A.drawMode || A.tool == sp::Tool::Eraser) canvasPickTool(A.tool == sp::Tool::Eraser ? sp::Tool::Pen : A.tool);
  if (A.tool == sp::Tool::Hl) A.hlColor = c; else A.penColor = c;
  prefsSave(); uiRefresh();
}

void canvasRunAction(int a) {
  switch (a) {
    case ACT_MOUSE: canvasPickMouse(); break; case ACT_SELECT: canvasPickSelect(); break;
    case ACT_PEN: canvasPickTool(sp::Tool::Pen); break; case ACT_HL: canvasPickTool(sp::Tool::Hl); break; case ACT_ERASER: canvasPickTool(sp::Tool::Eraser); break;
    case ACT_LINE: canvasPickTool(sp::Tool::Line); break; case ACT_ARROW: canvasPickTool(sp::Tool::Arrow); break; case ACT_CIRCLE: canvasPickTool(sp::Tool::Circle); break;
    case ACT_RECT: canvasPickTool(sp::Tool::Rect); break; case ACT_CROSS: canvasPickTool(sp::Tool::Cross); break; case ACT_CHECK: canvasPickTool(sp::Tool::Check); break;
    case ACT_TEXT: canvasPickTool(sp::Tool::Text); break; case ACT_MARKER: canvasPickTool(sp::Tool::Marker); break;
    case ACT_LASER: canvasPickPointer(P_LASER); break; case ACT_SPOT: canvasPickPointer(P_SPOT); break;
    case ACT_LOUPE: canvasPickPointer(P_LOUPE); break; case ACT_HALO: canvasPickPointer(P_HALO); break;
    case ACT_FADE: A.fade = !A.fade; prefsSave(); uiRefresh(); break;
    case ACT_SNAP: A.snap = !A.snap; prefsSave(); uiRefresh(); break;
    case ACT_COPYSHOT: doCopyShot(); break;
  }
}

void addPresetFromCurrent() {
  if (A.presets.size() >= 9) return;
  Preset p;
  if (!A.drawMode && A.ptoolOn) { p.kind = 100 + A.ptool; uint32_t* c = pointerColor(); p.color = c ? *c : 0xFFFFFFFFu; p.size = pointerSize(); }
  else if (A.selectMode) return;
  else { p.kind = (int)A.tool; p.color = toolColor(A.tool); p.size = toolSize(A.tool); p.fade = A.fade; }
  A.presets.push_back(p); prefsSave(); uiRefresh();
}
void applyPreset(int i) {
  if (i < 0 || i >= (int)A.presets.size()) return;
  Preset p = A.presets[i];
  if (p.kind >= 100) {
    int pt = std::max(0, std::min(3, p.kind - 100)); A.ptool = pt;
    if (uint32_t* c = pointerColor()) *c = p.color;
    pointerSize() = p.size;
    canvasPickPointer(pt);
  } else {
    sp::Tool t = (sp::Tool)std::max(0, std::min((int)sp::Tool::Marker, p.kind));
    toolColor(t) = p.color; toolSize(t) = p.size;
    if (t == sp::Tool::Pen || t == sp::Tool::Hl || sp::isShapeTool(t)) A.fade = p.fade;
    canvasPickTool(t);
  }
}

void canvasPickTool(sp::Tool t) {
  if (A.textEditing) canvasCommitText();
  A.tool = t; A.selectMode = false; A.ptoolOn = false; A.sel = -1;
  if (sp::isShapeTool(t)) A.lastShape = t;
  A.drawMode = true; A.hidden = false;
  uiCloseFly();
  canvasApplyMode();
  canvasRedrawBase(); canvasPresent(nullptr);
}
void canvasPickSelect() {
  if (A.textEditing) canvasCommitText();
  A.selectMode = true; A.ptoolOn = false; A.drawMode = true; A.hidden = false;
  uiCloseFly(); canvasApplyMode();
}
void canvasPickMouse() {
  if (A.textEditing) canvasCommitText();
  A.drawMode = false; A.ptoolOn = false; A.sel = -1; uiCloseFly(); canvasApplyMode();
}
void canvasPickPointer(int p) {
  if (A.textEditing) canvasCommitText();
  A.ptool = p; A.ptoolOn = true; A.drawMode = false; A.hidden = false; A.selectMode = false; A.sel = -1;
  uiCloseFly(); canvasApplyMode();
}
void canvasCommitText() {
  if (!A.textEditing) return;
  A.textEditing = false;
  bool any = false; for (wchar_t c : textS.txt) if (c != L' ' && c != L'\n' && c != L'\t') any = true;
  if (any) { measureText(textS); drawStroke(*A.base.g, textS, false, 1.f, 1); A.doc.add(textS); }
  updateHotkeys(); canvasPresent(nullptr); uiRefresh();
}
void canvasDeleteSelection() {
  sp::Stroke* st = selStroke();
  if (!st) return;
  std::vector<std::pair<int, sp::Stroke>> items; items.push_back({A.sel, *st});
  A.doc.strokes.erase(A.doc.strokes.begin() + A.sel);
  A.doc.commitDel(items);
  A.sel = -1; canvasRedrawBase(); canvasPresent(nullptr); uiRefresh();
}
void canvasEditSel(bool color, uint32_t c, float size, bool final) {
  sp::Stroke* st = selStroke();
  if (!st) return;
  if (!editHas) { editBefore = *st; editHas = true; }
  if (color) st->color = c; else { st->size = size; if (st->t == sp::Tool::Text) measureText(*st); }
  canvasRedrawBase(); canvasPresent(nullptr);
  if (final) canvasCommitEdit();
}
void canvasCommitEdit() {
  if (editHas && selStroke()) A.doc.commitEdit(A.sel, editBefore);
  editHas = false; uiRefresh();
}
void canvasAdjustSize(int dir) {
  float& s = toolSize(A.tool);
  float mn = A.tool == sp::Tool::Hl ? 6.f : A.tool == sp::Tool::Eraser ? 6.f : A.tool == sp::Tool::Text ? 12.f : A.tool == sp::Tool::Marker ? 10.f : 1.f;
  float mx = A.tool == sp::Tool::Eraser ? 120.f : A.tool == sp::Tool::Hl ? 80.f : A.tool == sp::Tool::Text ? 120.f : A.tool == sp::Tool::Marker ? 50.f : 60.f;
  s = std::max(mn, std::min(mx, s + dir * std::max(1.f, std::round(s * 0.15f))));
  prefsSave(); uiRefresh();
}

/* ---------------- rendering ---------------- */
void canvasCreateLayers() {
  layoutVirtualScreen();
  A.base.create(A.vw, A.vh);
  A.frame.create(A.vw, A.vh);
  firstPresent = true;
  canvasRedrawBase();
}
void canvasRedrawBase(int skipIdx) {
  if (!A.base.bits) return;
  A.base.clear(0x01000000u);   // alpha=1 so the window still receives pointer input everywhere
  for (size_t i = 0; i < A.doc.strokes.size(); i++) {
    if ((int)i == skipIdx) continue;
    sp::Stroke& s = A.doc.strokes[i];
    if (s.t == sp::Tool::Text && s.tw <= 0) measureText(s);
    drawStroke(*A.base.g, s, false, 1.f, 1);
  }
}
void canvasPresentAll() { canvasPresent(nullptr); }
void canvasPresent(const RECT* dirty) {
  if (!A.canvas || !A.frame.bits || !A.base.bits) return;
  RECT d = {0, 0, A.vw, A.vh};
  if (dirty && !firstPresent) d = *dirty;
  d.left = std::max<LONG>(d.left, 0); d.top = std::max<LONG>(d.top, 0);
  d.right = std::min<LONG>(d.right, A.vw); d.bottom = std::min<LONG>(d.bottom, A.vh);
  if (d.right <= d.left || d.bottom <= d.top) return;
  size_t rowBytes = (size_t)(d.right - d.left) * 4;
  for (LONG y = d.top; y < d.bottom; y++)
    memcpy(A.frame.bits + (size_t)y * A.vw + d.left, A.base.bits + (size_t)y * A.vw + d.left, rowBytes);

  Graphics& g = *A.frame.g;
  g.SetClip(Rect(d.left, d.top, d.right - d.left, d.bottom - d.top));
  DWORD now = GetTickCount(), hold = (DWORD)A.fadeSecs * 1000;
  for (auto& f : fades) {
    DWORD age = now - f.t0;
    float al = age < hold ? 1.f : 1.f - (float)(age - hold) / FADE_OUT_MS;
    if (al > 0) drawStroke(g, f.s, true, al, 1);
  }
  if (L.active && L.s.t != sp::Tool::Eraser && !L.strokeErase) drawStroke(g, L.s, true, 1.f, 1);
  if (SD.on) drawStroke(g, SD.cur, true, 1.f, 1);
  if (A.textEditing) {
    measureText(textS);
    drawStroke(g, textS, true, 1.f, 1);
    sp::Box b = sp::bboxOf(textS);
    Pen dash(Color(200, 10, 132, 255), 1.f); dash.SetDashStyle(DashStyleDash);
    g.DrawRectangle(&dash, b.x0 - 3, b.y0 - 2, std::max(b.x1 - b.x0, 8.f) + 6, std::max(b.y1 - b.y0, textS.size) + 4);
    float cx, cy, ch; textCaret(textS, &cx, &cy, &ch);
    Pen caret(Color(255, 255, 255, 255), 1.5f); g.DrawLine(&caret, cx + 1, cy + 2, cx + 1, cy + ch - 2);
  }
  if (A.selectMode && A.drawMode && visibleNow()) {
    const sp::Stroke* ss = SD.on ? &SD.cur : (A.sel >= 0 && A.sel < (int)A.doc.strokes.size() ? &A.doc.strokes[A.sel] : nullptr);
    if (ss) {
      sp::Box b = sp::bboxOf(*ss);
      Pen dash(Color(255, 10, 132, 255), 1.5f); dash.SetDashStyle(DashStyleDash);
      g.DrawRectangle(&dash, b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);
      float hs = 9 * uiScale();
      float cxs[4] = {b.x0, b.x1, b.x0, b.x1}, cys[4] = {b.y0, b.y0, b.y1, b.y1};
      SolidBrush wb(Color(255, 255, 255, 255)); Pen hb(Color(255, 10, 132, 255), 1.5f);
      for (int k = 0; k < 4; k++) { g.FillRectangle(&wb, cxs[k] - hs / 2, cys[k] - hs / 2, hs, hs); g.DrawRectangle(&hb, cxs[k] - hs / 2, cys[k] - hs / 2, hs, hs); }
    }
  }
  if (ringOn && A.drawMode && visibleNow()) {
    Pen dark(Color(150, 0, 0, 0), 1.f), light(Color(255, 255, 255, 255), 1.5f);
    g.DrawEllipse(&dark, ringX - ringR - 1, ringY - ringR - 1, 2 * ringR + 2, 2 * ringR + 2);
    g.DrawEllipse(&light, ringX - ringR, ringY - ringR, 2 * ringR, 2 * ringR);
  }
  g.ResetClip();

  POINT dst = {A.vx, A.vy}, src = {0, 0}; SIZE sz = {A.vw, A.vh};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)(visibleNow() ? 255 : 0), AC_SRC_ALPHA};
  UPDATELAYEREDWINDOWINFO info = {};
  info.cbSize = sizeof(info); info.pptDst = &dst; info.psize = &sz; info.hdcSrc = A.frame.dc; info.pptSrc = &src;
  info.pblend = &bf; info.dwFlags = ULW_ALPHA; info.prcDirty = firstPresent ? nullptr : &d;
  UpdateLayeredWindowIndirect(A.canvas, &info);
  firstPresent = false;
}

void canvasApplyMode() {
  bool vis = visibleNow();
  // The canvas window is never hidden (the toolbar window is owned by it). When drawings are
  // hidden / minimized it is made fully transparent and click-through instead.
  LONG_PTR ex = GetWindowLongPtr(A.canvas, GWL_EXSTYLE);
  if (A.drawMode && vis) ex &= ~(LONG_PTR)WS_EX_TRANSPARENT; else ex |= WS_EX_TRANSPARENT;
  SetWindowLongPtr(A.canvas, GWL_EXSTYLE, ex);
  SetWindowPos(A.canvas, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  if (!IsWindowVisible(A.canvas)) ShowWindow(A.canvas, SW_SHOWNA);
  if (!(A.drawMode && vis)) ringOn = false;
  firstPresent = true;
  canvasPresent(nullptr);
  pointerApply();
  updateHotkeys();
  uiRefresh();
  prefsSave();
}

void canvasUndo() { A.sel = -1; if (A.doc.undo()) { canvasRedrawBase(); canvasPresent(nullptr); uiRefresh(); } }
void canvasRedo() { A.sel = -1; if (A.doc.redo()) { canvasRedrawBase(); canvasPresent(nullptr); uiRefresh(); } }
void canvasClear() {
  fades.clear(); fadeBox = {0, 0, 0, 0}; A.sel = -1;
  A.doc.clearAll(); canvasRedrawBase(); canvasPresent(nullptr); uiRefresh();
}

void doSavePng() {
  wchar_t path[MAX_PATH] = L"drawings.png";
  OPENFILENAMEW ofn = {};
  ofn.lStructSize = sizeof(ofn); ofn.hwndmani-maz = A.ui; ofn.lpstrFilter = L"PNG (transparent)\0*.png\0";
  ofn.lpstrFile = path; ofn.nMaxFile = MAX_PATH; ofn.lpstrDefExt = L"png"; ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
  if (GetSaveFileNameW(&ofn)) { if (!exportDrawingsPng(path)) MessageBoxW(A.ui, L"Could not save the image.", APP_NAME, MB_ICONWARNING); }
  SetWindowPos(A.canvas, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

/* ---------------- window procedure ---------------- */
LRESULT CALLBACK CanvasProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP:
      onPointer(m, wp);
      return 0;
    case WM_POINTERLEAVE: if (ringOn) updateRing(0, 0, false, 0); return 0;
    case WM_SETCURSOR:
      if (A.drawMode && visibleNow() && LOWORD(lp) == HTCLIENT) {
        SetCursor(strokeTool() ? nullptr : LoadCursor(nullptr, A.selectMode ? IDC_ARROW : A.tool == sp::Tool::Text ? IDC_IBEAM : IDC_CROSS));
        return TRUE;
      }
      break;
    case WM_SYSKEYDOWN:
      if (A.drawMode && !A.textEditing && (GetKeyState(VK_CONTROL) & 0x8000) && wp == 'S') { doSaveProject(); return 0; }
      break;
    case WM_KEYUP: {
      if (holdKey && (int)wp == holdKey) {
        holdKey = 0;
        if (GetTickCount() - holdT0 > 350) {
          A.drawMode = holdPrev.drawMode; A.selectMode = holdPrev.selectMode; A.ptoolOn = holdPrev.ptoolOn; A.tool = holdPrev.tool; A.ptool = holdPrev.ptool;
          canvasApplyMode();
        }
      }
      break;
    }
    case WM_KEYDOWN: {
      if (!A.drawMode) break;
      bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
      if (A.textEditing) {
        if (wp == VK_ESCAPE) { textCancel(); return 0; }
        if (ctrl && wp == 'V') {
          if (OpenClipboard(h)) {
            HANDLE hd = GetClipboardData(CF_UNICODETEXT);
            if (hd) { const wchar_t* t = (const wchar_t*)GlobalLock(hd); if (t) { for (const wchar_t* c = t; *c; c++) if (*c != L'\r') textS.txt += *c; GlobalUnlock(hd); } }
            CloseClipboard();
            canvasPresent(nullptr);
          }
          return 0;
        }
        break;   // regular typing arrives through WM_CHAR
      }
      if (ctrl) {
        switch (wp) {
          case 'S': if (shift) doSavePng(); else doSaveShot(); return 0;
          case 'O': doOpenProject(); return 0;
          case 'C': doCopyShot(); return 0;
          case VK_DELETE: canvasClear(); return 0;
          case VK_OEM_COMMA: settingsOpen(); return 0;
        }
        break;
      }
      if (wp == VK_ESCAPE) {
        if (radialIsOpen()) radialClose();
        else if (A.fly != F_NONE) uiCloseFly();
        else if (A.sel >= 0) { A.sel = -1; canvasPresent(nullptr); uiRefresh(); }
        else canvasPickMouse();
        return 0;
      }
      if (wp == VK_DELETE) { canvasDeleteSelection(); return 0; }
      if (wp == VK_OEM_4) { canvasAdjustSize(-1); return 0; }   // [
      if (wp == VK_OEM_6) { canvasAdjustSize(+1); return 0; }   // ]
      if (wp >= '1' && wp <= '9') { if (!(lp & (1 << 30))) applyPreset((int)wp - '1'); return 0; }
      for (int a = 0; a < ACT_COUNT; a++) {
        if (A.keys[a] && A.keys[a] == (int)wp) {
          if (lp & (1 << 30)) return 0;   // auto-repeat
          if (a <= ACT_HALO) { holdKey = (int)wp; holdT0 = GetTickCount(); holdPrev = {A.drawMode, A.selectMode, A.ptoolOn, A.tool, A.ptool}; }
          canvasRunAction(a);
          return 0;
        }
      }
      break;
    }
    case WM_CHAR:
      if (A.textEditing) {
        wchar_t c = (wchar_t)wp;
        if (c == L'\b') { if (!textS.txt.empty()) textS.txt.pop_back(); }
        else if (c == L'\r') { if (GetKeyState(VK_SHIFT) & 0x8000) textS.txt += L'\n'; else { canvasCommitText(); return 0; } }
        else if (c >= 32 || c == L'\t') textS.txt += c;
        else return 0;
        canvasPresent(nullptr);
        return 0;
      }
      break;
    case WM_KILLFOCUS: if (A.textEditing) canvasCommitText(); break;
    case WM_TIMER: if (wp == 2) fadeTick(); return 0;
    case WM_DISPLAYCHANGE: {
      canvasCreateLayers();
      SetWindowPos(h, HWND_TOPMOST, A.vx, A.vy, A.vw, A.vh, SWP_NOACTIVATE);
      pointerRelayout();
      if (visibleNow()) canvasPresent(nullptr);
      uiRefresh();
      return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
  }
  return DefWindowProcW(h, m, wp, lp);
}
