#include "app.h"
#include <commdlg.h>
#include <shellscalingapi.h>
#include <climits>
#include <cmath>
using namespace Gdiplus;

/* ---------------- strings ---------------- */
enum Str {
  S_MOUSE, S_PEN, S_HL, S_ERASER, S_SHAPES, S_PROPS, S_UNDO, S_REDO, S_HIDE, S_SHOW, S_MORE, S_MINI, S_OPEN, S_GRIP,
  S_LINE, S_ARROW, S_CIRCLE, S_RECT, S_CROSS, S_CHECK, S_SIZE, S_SMOOTH, S_PRESSURE, S_SNAP, S_FADE, S_FADESECS,
  S_PIXEL, S_STROKE, S_CLEAR, S_SAVEPNG, S_ORIENT, S_LANG, S_QUIT, S_CUSTOM,
  S_SELECT, S_TEXT, S_MARKER, S_PTOOLS, S_LASER, S_SPOT, S_LOUPE, S_HALO, S_RADIUS, S_TEXTSIZE, S_ZOOM, S_PTHINT,
  S_SHOT, S_COPYSHOT, S_SAVEPROJ, S_OPENPROJ, S_SETTINGS, S_PRESETS, S_PRESETADD, S_SPEN, S_SBTN, S_SB0, S_SB1, S_SB2, S_SB3, S_TOUCH, S_STARTUP,
  S_KEYSHINT, S_RESETKEYS, S_BUILTIN, S_F_UNDO, S_F_REDO, S_F_SHOT, S_F_PNG, S_F_PROJ, S_F_OPEN, S_F_COPY, S_F_CLEAR, S_F_DEL, S_F_SIZE, S_F_HOLD, S_F_ESC, S_F_SET,
  S_F_PRESET, S_LANGLABEL, S_CLOSE, S_COUNT
};
static const wchar_t* STR[2][S_COUNT] = {
  {L"Mouse: use Windows normally (drawings stay)", L"Pen", L"Highlighter", L"Eraser",
   L"Shapes: line, arrow, circle, rectangle, cross, check", L"Color, size and tool options", L"Undo  [Ctrl+Z]", L"Redo  [Ctrl+Y]",
   L"Hide drawings (they are not deleted)  [Ctrl+Shift+D]", L"Show drawings  [Ctrl+Shift+D]", L"Save, language and more",
   L"Minimize to a small icon  [Ctrl+Shift+M]", L"Open toolbar", L"Move toolbar",
   L"Line", L"Arrow", L"Circle", L"Rectangle", L"Cross", L"Check",
   L"Size", L"Smoothing", L"Pen pressure", L"Shape recognition", L"Fading ink", L"Fade after",
   L"Pixel", L"Whole stroke", L"Clear all", L"Save drawings as PNG", L"Switch horizontal / vertical bar", L"Language: فارسی", L"Quit maz_pen",
   L"Custom color",
   L"Select, move & resize", L"Text", L"Numbering 1, 2, 3", L"Presentation tools: laser, spotlight, magnifier, halo",
   L"Laser pointer", L"Spotlight", L"Magnifier", L"Mouse halo", L"Radius", L"Text size", L"Zoom",
   L"Clicks pass through to the app below",
   L"Save screenshot with drawings", L"Copy screenshot to clipboard", L"Save project", L"Open project", L"Settings & shortcuts",
   L"Presets (keys 1-9, right-click to delete)", L"Save current settings as a preset", L"Pen & drawing", L"Pen side button",
   L"Radial menu", L"Eraser (while held)", L"Undo", L"Nothing", L"Ignore finger touch (pen & mouse only)", L"Start with Windows (as the small icon)",
   L"Tool shortcuts: click a key, then press the new key (Backspace = clear)", L"Reset shortcuts", L"Built-in shortcuts",
   L"Undo", L"Redo", L"Save screenshot with drawings", L"Save drawings as PNG", L"Save project", L"Open project", L"Copy screenshot", L"Clear all",
   L"Delete selected", L"Smaller / larger size", L"Hold a tool key = temporary tool", L"Mouse mode / close menus", L"Settings",
   L"Apply preset", L"Language", L"Close"},
  {L"موس: کار عادی با ویندوز (نوشته‌ها می‌مانند)", L"قلم", L"هایلایت", L"پاک‌کن",
   L"شکل‌ها: خط، فلش، دایره، مربع، ضربدر، تیک", L"رنگ، اندازه و گزینه‌های ابزار", L"برگرداندن  [Ctrl+Z]", L"جلو  [Ctrl+Y]",
   L"مخفی کردن نوشته‌ها (حذف نمی‌شوند)  [Ctrl+Shift+D]", L"نمایش نوشته‌ها  [Ctrl+Shift+D]", L"ذخیره، زبان و بیشتر",
   L"تبدیل به آیکون کوچک  [Ctrl+Shift+M]", L"باز کردن نوار ابزار", L"جابه‌جایی نوار",
   L"خط", L"فلش", L"دایره", L"مربع", L"ضربدر", L"تیک",
   L"اندازه", L"نرم‌سازی", L"فشار قلم", L"تشخیص شکل", L"جوهر محوشونده", L"محو شدن بعد از",
   L"پیکسلی", L"کل خط", L"پاک کردن همه", L"ذخیره‌ی نوشته‌ها به‌صورت PNG", L"تغییر نوار افقی / عمودی", L"Language: English", L"خروج از برنامه",
   L"رنگ دلخواه",
   L"انتخاب و جابه‌جایی", L"متن", L"شماره‌گذاری ۱، ۲، ۳", L"ابزارهای ارائه: لیزر، نور نقطه‌ای، ذره‌بین، هاله",
   L"لیزر", L"نور نقطه‌ای", L"ذره‌بین", L"هاله‌ی موس", L"شعاع", L"اندازه‌ی متن", L"بزرگ‌نمایی",
   L"کلیک موس به برنامه‌ی زیر می‌رسد",
   L"ذخیره‌ی اسکرین‌شات همراه نوشته‌ها", L"کپی اسکرین‌شات در کلیپ‌بورد", L"ذخیره‌ی پروژه", L"باز کردن پروژه", L"تنظیمات و میان‌برها",
   L"پریست‌ها (کلیدهای ۱ تا ۹، راست‌کلیک = حذف)", L"ذخیره‌ی تنظیمات فعلی به‌عنوان پریست", L"قلم و رسم", L"دکمه‌ی کناری قلم",
   L"منوی شعاعی", L"پاک‌کن (تا وقتی نگه دارید)", L"برگرداندن", L"هیچ", L"نادیده گرفتن لمس انگشت (فقط قلم و موس)", L"اجرا همراه ویندوز (به‌صورت آیکون کوچک)",
   L"میان‌برهای ابزار: روی کلید کلیک کنید و کلید جدید را بزنید (Backspace = حذف)", L"بازنشانی میان‌برها", L"میان‌برهای ثابت",
   L"برگرداندن", L"جلو", L"ذخیره‌ی اسکرین‌شات همراه نوشته‌ها", L"ذخیره‌ی نوشته‌ها به‌صورت PNG", L"ذخیره‌ی پروژه", L"باز کردن پروژه", L"کپی اسکرین‌شات", L"پاک کردن همه",
   L"حذف مورد انتخاب‌شده", L"کوچک‌تر / بزرگ‌تر کردن اندازه", L"نگه داشتن کلید ابزار = ابزار موقت", L"حالت موس / بستن منوها", L"تنظیمات",
   L"اعمال پریست", L"زبان", L"بستن"}
};
static const wchar_t* ACTNAME[2][ACT_COUNT] = {
  {L"Mouse", L"Select & move", L"Pen", L"Highlighter", L"Eraser", L"Line", L"Arrow", L"Circle", L"Rectangle", L"Cross", L"Check", L"Text", L"Numbering",
   L"Laser pointer", L"Spotlight", L"Magnifier", L"Mouse halo", L"Fading ink", L"Shape recognition", L"Copy screenshot"},
  {L"موس", L"انتخاب و جابه‌جایی", L"قلم", L"هایلایت", L"پاک‌کن", L"خط", L"فلش", L"دایره", L"مربع", L"ضربدر", L"تیک", L"متن", L"شماره‌گذاری",
   L"لیزر", L"نور نقطه‌ای", L"ذره‌بین", L"هاله‌ی موس", L"جوهر محوشونده", L"تشخیص شکل", L"کپی اسکرین‌شات"}};
std::wstring credit() { return std::wstring(APP_NAME) + L"  v" + APP_VERSION + L"  \u2014  by " + APP_AUTHOR; }
std::wstring keyName(int vk) { return (vk >= 'A' && vk <= 'Z') ? std::wstring(1, (wchar_t)vk) : std::wstring(); }
const wchar_t* T(int id) { return STR[A.lang == L_FA ? 1 : 0][id]; }

/* ---------------- layout state ---------------- */
namespace {

enum BarId { B_GRIP = 1, B_MOUSE, B_SELECT, B_PEN, B_HL, B_ERASER, B_SHAPES, B_TEXT, B_MARKER, B_PTOOLS, B_PROPS, B_UNDO, B_REDO, B_HIDE, B_MORE, B_MINI, B_SEP };
enum WK { K_BTN, K_SWATCH, K_CUSTOM, K_SLIDER, K_TOGGLE, K_MENU, K_SEG, K_LABEL, K_HEAD, K_KEY, K_INFO, K_CHIP, K_CHIPADD };
enum WId {
  W_SHAPE = 100, W_PTOOL = 130, W_ZOOM = 140, W_SWATCH = 200, W_CUSTOM = 250, W_SIZE = 300, W_SMOOTH, W_FADESECS, W_PRESS = 310, W_SNAP, W_FADE, W_ERPIXEL = 320, W_ERSTROKE,
  M_CLEAR = 400, M_PNG, M_ORIENT, M_LANG, M_QUIT, M_SHOT, M_COPYSHOT, M_SAVEPROJ, M_OPENPROJ, M_SETTINGS,
  W_PRESET = 500, W_PRESETADD = 520,
  SW_CLOSE = 600, SW_LANG = 601, SW_SMOOTH = 605, SW_PRESS = 606, SW_SB = 610, SW_TOUCH = 615, SW_STARTUP = 616, SW_KEY = 620, SW_RESETKEYS = 650
};
const uint32_t PEN_COLORS[8] = {0xFFFF3B30u, 0xFFFF9500u, 0xFFFFCC00u, 0xFF34C759u, 0xFF0A84FFu, 0xFFAF52DEu, 0xFF000000u, 0xFFFFFFFFu};
const uint32_t HL_COLORS[4] = {0xFFFFEB3Bu, 0xFF69F0AEu, 0xFFFF80ABu, 0xFF40C4FFu};
const sp::Tool SHAPE_ORDER[6] = {sp::Tool::Line, sp::Tool::Arrow, sp::Tool::Circle, sp::Tool::Rect, sp::Tool::Cross, sp::Tool::Check};

struct BarItem { int id; RECT r; };
struct Widget {
  WK k; int id; RECT r; std::wstring text, text2; uint32_t color = 0; int icon = -1; float v = 0, mn = 0, mx = 1; bool on = false; float lw = 0;
};

std::vector<BarItem> items;
std::vector<Widget> fw;
float S = 1.f;
SIZE barSize = {0, 0}, flySize = {0, 0};
POINT flyPos = {0, 0};
RECT uiRect = {0, 0, 0, 0};
RECT miniRect = {0, 0, 0, 0};
int hoverBar = -1, hoverFly = -1;
DWORD hoverStart = 0;
bool tipShown = false;
int dragSlider = -1;          // widget index
bool dragBar = false; POINT dragOff = {0, 0};
bool needPrefsSave = false;

int iconOfTool(sp::Tool t) {
  switch (t) {
    case sp::Tool::Line: return IC_LINE; case sp::Tool::Arrow: return IC_ARROW; case sp::Tool::Circle: return IC_CIRCLE;
    case sp::Tool::Rect: return IC_RECT; case sp::Tool::Cross: return IC_CROSS; case sp::Tool::Check: return IC_CHECK;
    case sp::Tool::Pen: return IC_PEN; case sp::Tool::Hl: return IC_HL; case sp::Tool::Eraser: return IC_ERASER;
    case sp::Tool::Text: return IC_TEXT; case sp::Tool::Marker: return IC_MARKER;
    default: return IC_PEN;
  }
}
RECT mk(float x, float y, float w, float h) { RECT r; r.left = (LONG)std::lround(x); r.top = (LONG)std::lround(y); r.right = (LONG)std::lround(x + w); r.bottom = (LONG)std::lround(y + h); return r; }
bool inR(const RECT& r, int x, int y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }
int RW(const RECT& r) { return r.right - r.left; }
int RH(const RECT& r) { return r.bottom - r.top; }
bool rtl() { return A.lang == L_FA; }
void mirrorWidgets(std::vector<Widget>& v, int cw) {
  for (auto& w : v) { LONG l = cw - w.r.right, r = cw - w.r.left; w.r.left = l; w.r.right = r; }
}

RECT monitorWork(int x, int y) {
  MONITORINFO mi = {}; mi.cbSize = sizeof(mi);
  HMONITOR m = MonitorFromPoint(POINT{x, y}, MONITOR_DEFAULTTOPRIMARY);
  GetMonitorInfo(m, &mi);
  return mi.rcWork;
}

/* ---- bar ---- */
void buildBarItems() {
  items.clear();
  static const int order[] = {B_GRIP, B_MOUSE, B_SELECT, B_SEP, B_PEN, B_HL, B_ERASER, B_SHAPES, B_TEXT, B_MARKER, B_PTOOLS, B_SEP, B_PROPS, B_UNDO, B_REDO, B_SEP, B_HIDE, B_MORE, B_MINI};
  float btn = 32 * S, gap = 2 * S, pad = 4 * S, grip = 12 * S, sep = 7 * S, pos = pad;
  std::vector<int> seq(std::begin(order), std::end(order));
  if (!A.vertical && rtl()) std::reverse(seq.begin(), seq.end());
  for (int id : seq) {
    float len = id == B_GRIP ? grip : id == B_SEP ? sep : btn;
    BarItem it; it.id = id;
    if (A.vertical) it.r = mk(pad, pos, btn, len); else it.r = mk(pos, pad, len, btn);
    items.push_back(it);
    pos += len + gap;
  }
  float total = pos - gap + pad, cross = btn + 2 * pad;
  barSize.cx = (LONG)std::lround(A.vertical ? cross : total);
  barSize.cy = (LONG)std::lround(A.vertical ? total : cross);
}

/* ---- flyout ---- */
void addW(WK k, int id, RECT r, const std::wstring& text = L"", uint32_t color = 0, int icon = -1, float v = 0, float mn = 0, float mx = 1, bool on = false) {
  Widget w; w.k = k; w.id = id; w.r = r; w.text = text; w.color = color; w.icon = icon; w.v = v; w.mn = mn; w.mx = mx; w.on = on; fw.push_back(w);
}

enum PK { PK_PEN, PK_HL, PK_ERASER, PK_SHAPE, PK_TEXT, PK_MARKER, PK_SELECT, PK_LASER, PK_SPOT, PK_LOUPE, PK_HALO };
PK propKind() {
  if (!A.drawMode && A.ptoolOn) {
    switch (A.ptool) { case P_LASER: return PK_LASER; case P_SPOT: return PK_SPOT; case P_LOUPE: return PK_LOUPE; default: return PK_HALO; }
  }
  if (A.drawMode && A.selectMode) return PK_SELECT;
  switch (A.tool) {
    case sp::Tool::Hl: return PK_HL; case sp::Tool::Eraser: return PK_ERASER; case sp::Tool::Text: return PK_TEXT;
    case sp::Tool::Marker: return PK_MARKER; case sp::Tool::Pen: return PK_PEN; default: return PK_SHAPE;
  }
}
const sp::Stroke* selected() { return (A.sel >= 0 && A.sel < (int)A.doc.strokes.size()) ? &A.doc.strokes[A.sel] : nullptr; }
bool hasPalette(PK k) { return k != PK_ERASER && k != PK_SPOT && k != PK_LOUPE; }
uint32_t curColorOf(PK k) {
  switch (k) {
    case PK_HL: return A.hlColor; case PK_LASER: return A.colorLaser; case PK_HALO: return A.colorHalo;
    case PK_SELECT: if (auto* st = selected()) return st->color; return A.penColor;
    default: return A.penColor;
  }
}
void setPropColor(PK k, uint32_t c) {
  switch (k) {
    case PK_HL: A.hlColor = c; break; case PK_LASER: A.colorLaser = c; break; case PK_HALO: A.colorHalo = c; break;
    case PK_SELECT: canvasEditSel(true, c, 0, true); break;
    default: A.penColor = c; break;
  }
}
float getPropSize(PK k) {
  switch (k) {
    case PK_PEN: return A.sizePen; case PK_HL: return A.sizeHl; case PK_ERASER: return A.sizeEraser; case PK_SHAPE: return A.sizeShape;
    case PK_TEXT: return A.sizeText; case PK_MARKER: return A.sizeMarker; case PK_LASER: return A.sizeLaser; case PK_SPOT: return A.sizeSpot;
    case PK_LOUPE: return A.sizeLoupe; case PK_HALO: return A.sizeHalo;
    case PK_SELECT: if (auto* st = selected()) return st->size; return 4;
  }
  return 4;
}
void setPropSize(PK k, float v, bool final) {
  switch (k) {
    case PK_PEN: A.sizePen = v; break; case PK_HL: A.sizeHl = v; break; case PK_ERASER: A.sizeEraser = v; break; case PK_SHAPE: A.sizeShape = v; break;
    case PK_TEXT: A.sizeText = v; break; case PK_MARKER: A.sizeMarker = v; break; case PK_LASER: A.sizeLaser = v; break; case PK_SPOT: A.sizeSpot = v; break;
    case PK_LOUPE: A.sizeLoupe = v; break; case PK_HALO: A.sizeHalo = v; break;
    case PK_SELECT: canvasEditSel(false, 0, v, final); break;
  }
}
void propRange(PK k, float* mn, float* mx) {
  switch (k) {
    case PK_PEN: *mn = 1; *mx = 60; break; case PK_HL: *mn = 6; *mx = 80; break; case PK_ERASER: *mn = 6; *mx = 120; break;
    case PK_SHAPE: *mn = 1; *mx = 40; break; case PK_TEXT: *mn = 12; *mx = 120; break; case PK_MARKER: *mn = 10; *mx = 50; break;
    case PK_SELECT: *mn = 1; *mx = 120; break; case PK_LASER: *mn = 4; *mx = 30; break; case PK_SPOT: *mn = 80; *mx = 600; break;
    case PK_LOUPE: *mn = 60; *mx = 300; break; case PK_HALO: *mn = 20; *mx = 120; break;
  }
}

void buildFlyLtr() {
  fw.clear(); flySize = {0, 0};
  if (A.fly == F_NONE || A.mini) return;
  float pad = 8 * S, rowH = 28 * S, W = 224 * S, y = pad;
  if (A.fly == F_SHAPES) {
    float b = 32 * S, g = 3 * S;
    for (int i = 0; i < 6; i++)
      addW(K_BTN, W_SHAPE + i, mk(pad + (i % 3) * (b + g), pad + (i / 3) * (b + g), b, b), L"", 0, iconOfTool(SHAPE_ORDER[i]), 0, 0, 1, A.drawMode && !A.selectMode && A.tool == SHAPE_ORDER[i]);
    flySize.cx = (LONG)std::lround(2 * pad + 3 * b + 2 * g); flySize.cy = (LONG)std::lround(2 * pad + 2 * b + g);
    return;
  }
  if (A.fly == F_PTOOLS) {
    float b = 32 * S, g = 3 * S; static const int ic[4] = {IC_LASER, IC_SPOT, IC_LOUPE, IC_HALO};
    for (int i = 0; i < 4; i++) addW(K_BTN, W_PTOOL + i, mk(pad + i * (b + g), pad, b, b), L"", 0, ic[i], 0, 0, 1, !A.drawMode && A.ptoolOn && A.ptool == i);
    float w = 2 * pad + 4 * b + 3 * g;
    addW(K_LABEL, 0, mk(pad, pad + b + 4 * S, w - 2 * pad, 18 * S), T(S_PTHINT));
    flySize.cx = (LONG)std::lround(std::max(w, 190.f * S)); flySize.cy = (LONG)std::lround(pad + b + 4 * S + 18 * S + pad);
    return;
  }
  if (A.fly == F_MORE) {
    float mw = 250 * S, mh = 30 * S;
    struct M { int id; int icon; const wchar_t* t; } ms[] = {
      {M_CLEAR, IC_TRASH, T(S_CLEAR)}, {M_PNG, IC_PNG, T(S_SAVEPNG)}, {M_SHOT, IC_PNG, T(S_SHOT)}, {M_COPYSHOT, IC_PNG, T(S_COPYSHOT)},
      {M_SAVEPROJ, IC_PNG, T(S_SAVEPROJ)}, {M_OPENPROJ, IC_PNG, T(S_OPENPROJ)}, {M_SETTINGS, IC_SLIDERS, T(S_SETTINGS)},
      {M_ORIENT, IC_ORIENT, T(S_ORIENT)}, {M_LANG, IC_GLOBE, T(S_LANG)}, {M_QUIT, IC_POWER, T(S_QUIT)}};
    for (auto& m : ms) { addW(K_MENU, m.id, mk(pad, y, mw, mh), m.t, 0, m.icon); y += mh; }
    addW(K_LABEL, 0, mk(pad, y + 2 * S, mw, 16 * S), credit()); y += 20 * S;
    flySize.cx = (LONG)std::lround(mw + 2 * pad); flySize.cy = (LONG)std::lround(y + pad);
    return;
  }
  // F_PROPS
  PK k = propKind();
  {
    addW(K_LABEL, 0, mk(pad, y, W - 2 * pad, 16 * S), T(S_PRESETS)); y += 17 * S;
    float cs = 34 * S, cg = 5 * S; int per = std::max(1, (int)((W - 2 * pad + cg) / (cs + cg)));
    int n = (int)A.presets.size(), total = n + (n < 9 ? 1 : 0);
    for (int i = 0; i < total; i++) {
      RECT r = mk(pad + (i % per) * (cs + cg), y + (i / per) * (cs + cg), cs, cs);
      if (i < n) {
        const Preset& pr = A.presets[i];
        int ic = pr.kind >= 100 ? (int[]){IC_LASER, IC_SPOT, IC_LOUPE, IC_HALO}[std::max(0, std::min(3, pr.kind - 100))] : iconOfTool((sp::Tool)std::max(0, std::min((int)sp::Tool::Marker, pr.kind)));
        Widget w; w.k = K_CHIP; w.id = W_PRESET + i; w.r = r; w.icon = ic; w.color = pr.color; w.v = (float)(i + 1); fw.push_back(w);
      } else addW(K_CHIPADD, W_PRESETADD, r, T(S_PRESETADD));
    }
    y += ((total + per - 1) / per) * (cs + cg) + 3 * S;
  }
  if (hasPalette(k)) {
    bool hl = k == PK_HL;
    int n = hl ? 4 : 8; float sw = 24 * S, sg = 8 * S; uint32_t cur = curColorOf(k);
    bool inList = false;
    for (int i = 0; i < n; i++) {
      uint32_t c = hl ? HL_COLORS[i] : PEN_COLORS[i]; if (c == cur) inList = true;
      addW(K_SWATCH, W_SWATCH + i, mk(pad + (i % 5) * (sw + sg), y + (i / 5) * (sw + sg), sw, sw), L"", c, -1, 0, 0, 1, c == cur);
    }
    uint32_t cc = hl ? A.customHl : A.customPen; int ci = n;
    addW(K_CUSTOM, W_CUSTOM, mk(pad + (ci % 5) * (sw + sg), y + (ci / 5) * (sw + sg), sw, sw), T(S_CUSTOM), inList ? cc : cur, -1, 0, 0, 1, !inList);
    y += ((n + 1 + 4) / 5) * (sw + sg) + 2 * S;
  }
  auto slider = [&](int id, const wchar_t* label, float v, float mn, float mx) {
    addW(K_SLIDER, id, mk(pad, y, W - 2 * pad, rowH), label, 0, -1, v, mn, mx); y += rowH;
  };
  auto toggle = [&](int id, const wchar_t* label, bool on) { addW(K_TOGGLE, id, mk(pad, y, W - 2 * pad, rowH), label, 0, -1, 0, 0, 1, on); y += rowH; };
  float mn = 1, mx = 60; propRange(k, &mn, &mx);
  const wchar_t* lbl = (k == PK_SPOT || k == PK_LOUPE || k == PK_HALO) ? T(S_RADIUS) : k == PK_TEXT ? T(S_TEXTSIZE) : T(S_SIZE);
  slider(W_SIZE, lbl, getPropSize(k), mn, mx);
  if (k == PK_PEN || k == PK_HL) slider(W_SMOOTH, T(S_SMOOTH), (float)A.smooth, 0, 10);
  if (k == PK_PEN) toggle(W_PRESS, T(S_PRESSURE), A.pressure);
  if (k == PK_PEN || k == PK_HL) toggle(W_SNAP, T(S_SNAP), A.snap);
  if (k == PK_PEN || k == PK_HL || k == PK_SHAPE) {
    toggle(W_FADE, T(S_FADE), A.fade);
    if (A.fade) slider(W_FADESECS, T(S_FADESECS), (float)A.fadeSecs, 1, 15);
  }
  if (k == PK_ERASER) {
    float hw = (W - 2 * pad) / 2;
    addW(K_SEG, W_ERPIXEL, mk(pad, y, hw, rowH), T(S_PIXEL), 0, -1, 0, 0, 1, A.eraserMode == 0);
    addW(K_SEG, W_ERSTROKE, mk(pad + hw, y, hw, rowH), T(S_STROKE), 0, -1, 0, 0, 1, A.eraserMode == 1);
    y += rowH;
  }
  if (k == PK_LOUPE) {
    float hw = (W - 2 * pad) / 3; static const wchar_t* zl[3] = {L"2x", L"3x", L"4x"}; static const float zv[3] = {2, 3, 4};
    for (int i = 0; i < 3; i++) addW(K_SEG, W_ZOOM + i, mk(pad + i * hw, y, hw, rowH), zl[i], 0, -1, zv[i], 0, 1, std::fabs(A.zoom - zv[i]) < 0.3f);
    y += rowH;
  }
  flySize.cx = (LONG)std::lround(W); flySize.cy = (LONG)std::lround(y + pad);
}

void buildFly() {
  buildFlyLtr();
  if (rtl() && flySize.cx > 0) mirrorWidgets(fw, (int)flySize.cx);
}

void layoutAll() {
  S = uiScale();
  buildBarItems();
  if (A.barX == INT_MIN || A.barY == INT_MIN) {
    RECT wa = monitorWork(0, 0);
    if (A.vertical) { A.barX = rtl() ? wa.right - barSize.cx - (int)(10 * S) : wa.left + (int)(10 * S); A.barY = wa.top + (RH(wa) - barSize.cy) / 2; }
    else { A.barX = wa.left + (RW(wa) - barSize.cx) / 2; A.barY = wa.top + (int)(10 * S); }
  }
  // keep the bar fully inside the virtual screen
  A.barX = std::max(A.vx, std::min(A.barX, A.vx + A.vw - (int)barSize.cx));
  A.barY = std::max(A.vy, std::min(A.barY, A.vy + A.vh - (int)barSize.cy));
  if (A.mini) {
    RECT wa = monitorWork(0, 0); int sz = (int)(42 * S);
    miniRect = {wa.right - sz, wa.top + (int)(RH(wa) * 0.42), wa.right, wa.top + (int)(RH(wa) * 0.42) + sz};
    uiRect = miniRect; fw.clear(); flySize = {0, 0};
    return;
  }
  buildFly();
  RECT bar = {A.barX, A.barY, A.barX + barSize.cx, A.barY + barSize.cy};
  uiRect = bar;
  if (A.fly != F_NONE && flySize.cx > 0) {
    int ai = -1;
    int want = A.fly == F_SHAPES ? B_SHAPES : A.fly == F_PROPS ? B_PROPS : A.fly == F_PTOOLS ? B_PTOOLS : B_MORE;
    for (size_t i = 0; i < items.size(); i++) if (items[i].id == want) ai = (int)i;
    RECT wa = monitorWork(A.barX + barSize.cx / 2, A.barY + barSize.cy / 2);
    int g = (int)(8 * S);
    if (A.vertical) {
      bool right = A.barX + barSize.cx / 2 < (wa.left + wa.right) / 2;
      flyPos.x = right ? bar.right + g : bar.left - g - flySize.cx;
      flyPos.y = A.barY + (ai >= 0 ? items[ai].r.top : 0) - (int)(4 * S);
      flyPos.y = std::max((int)wa.top, std::min((int)flyPos.y, (int)wa.bottom - (int)flySize.cy));
    } else {
      bool below = A.barY + barSize.cy / 2 < (wa.top + wa.bottom) / 2;
      flyPos.y = below ? bar.bottom + g : bar.top - g - flySize.cy;
      flyPos.x = A.barX + (ai >= 0 ? items[ai].r.left : 0) - (int)(4 * S);
      flyPos.x = std::max((int)wa.left, std::min((int)flyPos.x, (int)wa.right - (int)flySize.cx));
    }
    RECT fr = {flyPos.x, flyPos.y, flyPos.x + flySize.cx, flyPos.y + flySize.cy};
    uiRect = {std::min(bar.left, fr.left), std::min(bar.top, fr.top), std::max(bar.right, fr.right), std::max(bar.bottom, fr.bottom)};
  }
}

/* ---------------- painting ---------------- */
void roundRect(GraphicsPath& p, float x, float y, float w, float h, float r) {
  float d = r * 2;
  p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
}
void fillRound(Graphics& g, float x, float y, float w, float h, float r, Color fill, Color border = Color(0, 0, 0, 0), float bw = 1.f) {
  GraphicsPath p; roundRect(p, x, y, w, h, r);
  SolidBrush b(fill); g.FillPath(&b, &p);
  if (border.GetAlpha()) { Pen pn(border, bw); g.DrawPath(&pn, &p); }
}
const FontFamily* family() { return fontFor(rtl()); }
float fpx(float px) { return rtl() ? px * 1.08f : px; }   // Vazirmatn has a smaller x-height
std::wstring num(int v) {
  wchar_t b[16]; swprintf(b, 16, L"%d", v); std::wstring t = b;
  if (rtl()) for (auto& c : t) if (c >= L'0' && c <= L'9') c = (wchar_t)(0x06F0 + (c - L'0'));
  return t;
}
bool hasPersian(const std::wstring& s) {
  for (wchar_t c : s) if ((c >= 0x0600 && c <= 0x06FF) || (c >= 0xFB50 && c <= 0xFEFF)) return true;
  return false;
}
void drawText(Graphics& g, const std::wstring& s, float x, float y, float w, float h, float px, Color c, StringAlignment al = StringAlignmentNear) {
  bool fa = rtl() || hasPersian(s);   // Persian words (e.g. the language switch) always use the Persian font
  Font f(fontFor(fa), fa ? px * 1.08f : px, FontStyleRegular, UnitPixel);
  StringFormat sf; sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter);
  sf.SetFormatFlags(StringFormatFlagsNoWrap | (rtl() ? StringFormatFlagsDirectionRightToLeft : 0));
  SolidBrush b(c);
  g.DrawString(s.c_str(), -1, &f, RectF(x, y, w, h), &sf, &b);
}
Color argb(uint32_t c) { return Color((BYTE)(c >> 24), (BYTE)(c >> 16), (BYTE)(c >> 8), (BYTE)c); }

bool drawTool(sp::Tool t) { return A.drawMode && !A.selectMode && A.tool == t; }
bool barActive(int id) {
  switch (id) {
    case B_MOUSE: return !A.drawMode && !A.ptoolOn;
    case B_SELECT: return A.drawMode && A.selectMode;
    case B_PEN: return drawTool(sp::Tool::Pen);
    case B_HL: return drawTool(sp::Tool::Hl);
    case B_ERASER: return drawTool(sp::Tool::Eraser);
    case B_TEXT: return drawTool(sp::Tool::Text);
    case B_MARKER: return drawTool(sp::Tool::Marker);
    case B_SHAPES: return A.drawMode && !A.selectMode && sp::isShapeTool(A.tool);
    case B_PTOOLS: return !A.drawMode && A.ptoolOn;
    case B_PROPS: return A.fly == F_PROPS;
    case B_HIDE: return A.hidden;
    case B_MORE: return A.fly == F_MORE;
  }
  return false;
}
std::wstring withKey(int strId, int act) {
  std::wstring t = T(strId), k = keyName(A.keys[act]);
  if (!k.empty()) t += L"  [" + k + L"]";
  return t;
}
std::wstring barTip(int id) {
  switch (id) {
    case B_GRIP: return T(S_GRIP); case B_MOUSE: return withKey(S_MOUSE, ACT_MOUSE) + L"  [Esc]"; case B_SELECT: return withKey(S_SELECT, ACT_SELECT);
    case B_PEN: return withKey(S_PEN, ACT_PEN); case B_HL: return withKey(S_HL, ACT_HL); case B_ERASER: return withKey(S_ERASER, ACT_ERASER);
    case B_SHAPES: return T(S_SHAPES); case B_TEXT: return withKey(S_TEXT, ACT_TEXT); case B_MARKER: return withKey(S_MARKER, ACT_MARKER);
    case B_PTOOLS: return T(S_PTOOLS); case B_PROPS: return T(S_PROPS); case B_UNDO: return T(S_UNDO); case B_REDO: return T(S_REDO);
    case B_HIDE: return A.hidden ? T(S_SHOW) : T(S_HIDE); case B_MORE: return T(S_MORE); case B_MINI: return T(S_MINI);
  }
  return L"";
}

void paintBarOrFly(Graphics& g, int ox, int oy) {
  // ---- bar ----
  fillRound(g, (float)ox, (float)oy, (float)barSize.cx, (float)barSize.cy, 14 * S, Color(236, 24, 26, 32), Color(38, 255, 255, 255));
  for (size_t i = 0; i < items.size(); i++) {
    const BarItem& it = items[i]; RECT r = it.r;
    float x = (float)(ox + r.left), y = (float)(oy + r.top), w = (float)RW(r), h = (float)RH(r);
    if (it.id == B_SEP) {
      Pen p(Color(40, 255, 255, 255), 1.f);
      if (A.vertical) g.DrawLine(&p, x + 6 * S, y + h / 2, x + w - 6 * S, y + h / 2); else g.DrawLine(&p, x + w / 2, y + 6 * S, x + w / 2, y + h - 6 * S);
      continue;
    }
    if (it.id == B_GRIP) {
      SolidBrush b(Color(120, 255, 255, 255));
      for (int k = -1; k <= 1; k++) { float cx = A.vertical ? x + w / 2 + k * 5 * S : x + w / 2, cy = A.vertical ? y + h / 2 : y + h / 2 + k * 5 * S; g.FillEllipse(&b, cx - 1.3f * S, cy - 1.3f * S, 2.6f * S, 2.6f * S); }
      continue;
    }
    bool active = barActive(it.id), hov = (int)i == hoverBar;
    bool disabled = (it.id == B_UNDO && !A.doc.canUndo()) || (it.id == B_REDO && !A.doc.canRedo());
    if (active) fillRound(g, x, y, w, h, 8 * S, Color(255, 10, 132, 255));
    else if (hov && !disabled) fillRound(g, x, y, w, h, 8 * S, Color(36, 255, 255, 255));
    Color ic = active ? Color(255, 255, 255, 255) : disabled ? Color(70, 221, 221, 221) : Color(255, 221, 221, 221);
    float isz = 18 * S, ix = x + (w - isz) / 2, iy = y + (h - isz) / 2;
    int icon = -1;
    switch (it.id) {
      case B_MOUSE: icon = IC_MOUSE; break; case B_SELECT: icon = IC_SELECT; break; case B_TEXT: icon = IC_TEXT; break; case B_MARKER: icon = IC_MARKER; break;
      case B_PTOOLS: { static const int pi[4] = {IC_LASER, IC_SPOT, IC_LOUPE, IC_HALO}; icon = pi[A.ptool & 3]; break; }
      case B_PEN: icon = IC_PEN; break; case B_HL: icon = IC_HL; break; case B_ERASER: icon = IC_ERASER; break;
      case B_SHAPES: icon = iconOfTool(A.lastShape); break; case B_UNDO: icon = IC_UNDO; break; case B_REDO: icon = IC_REDO; break;
      case B_HIDE: icon = A.hidden ? IC_EYEOFF : IC_EYE; break; case B_MORE: icon = IC_MORE; break; case B_MINI: icon = IC_MINI; break;
      case B_PROPS:
        if (!hasPalette(propKind())) icon = IC_SLIDERS;
        else {
          SolidBrush b(argb(curColorOf(propKind()))); float d = 18 * S;
          g.FillEllipse(&b, x + (w - d) / 2, y + (h - d) / 2, d, d);
          Pen wp(Color(220, 255, 255, 255), 2.f * S); g.DrawEllipse(&wp, x + (w - d) / 2, y + (h - d) / 2, d, d);
        }
        break;
    }
    if (icon >= 0) drawIcon(g, ICON_SPECS[icon], ix, iy, isz, ic, 2.f);
  }
}

void sliderGeom(const Widget& w, float* tx, float* tw);

float textWidth(const std::wstring& t, float px) {
  HDC dc = GetDC(nullptr); Graphics mg(dc); Font f(family(), fpx(px), FontStyleRegular, UnitPixel);
  RectF r; mg.MeasureString(t.c_str(), -1, &f, PointF(0, 0), &r); ReleaseDC(nullptr, dc); return r.Width;
}

void paintWidgets(Graphics& g, const std::vector<Widget>& ws, int hoverIdx, int ox, int oy) {
  const bool R = rtl();
  for (size_t i = 0; i < ws.size(); i++) {
    const Widget& w = ws[i]; bool hov = (int)i == hoverIdx;
    float x = (float)(ox + w.r.left), y = (float)(oy + w.r.top), wd = (float)RW(w.r), ht = (float)RH(w.r);
    switch (w.k) {
      case K_BTN: {
        if (w.on) fillRound(g, x, y, wd, ht, 8 * S, Color(255, 10, 132, 255)); else if (hov) fillRound(g, x, y, wd, ht, 8 * S, Color(36, 255, 255, 255));
        drawIcon(g, ICON_SPECS[w.icon], x + (wd - 20 * S) / 2, y + (ht - 20 * S) / 2, 20 * S, w.on ? Color(255, 255, 255, 255) : Color(255, 221, 221, 221), 2.f);
        break;
      }
      case K_SWATCH: {
        SolidBrush b(argb(w.color)); g.FillEllipse(&b, x, y, wd, ht);
        Pen p(Color(90, 255, 255, 255), 1.5f * S); g.DrawEllipse(&p, x, y, wd, ht);
        if (w.on) { Pen sel(Color(255, 10, 132, 255), 2.5f * S); g.DrawEllipse(&sel, x - 3 * S, y - 3 * S, wd + 6 * S, ht + 6 * S); }
        break;
      }
      case K_CUSTOM: {
        static const Color hues[6] = {Color(255, 255, 59, 48), Color(255, 255, 204, 0), Color(255, 52, 199, 89), Color(255, 0, 199, 190), Color(255, 10, 132, 255), Color(255, 175, 82, 222)};
        for (int k = 0; k < 6; k++) { SolidBrush b(hues[k]); g.FillPie(&b, x, y, wd, ht, (REAL)(k * 60), 60.f); }
        if (w.on) { SolidBrush b(argb(w.color)); g.FillEllipse(&b, x + wd * 0.25f, y + ht * 0.25f, wd * 0.5f, ht * 0.5f); }
        Pen p(Color(90, 255, 255, 255), 1.5f * S); g.DrawEllipse(&p, x, y, wd, ht);
        if (w.on) { Pen sel(Color(255, 10, 132, 255), 2.5f * S); g.DrawEllipse(&sel, x - 3 * S, y - 3 * S, wd + 6 * S, ht + 6 * S); }
        break;
      }
      case K_SLIDER: {
        float lw = w.lw > 0 ? w.lw : 74 * S, vw = 32 * S, tx0, tw; sliderGeom(w, &tx0, &tw);
        float tx = x + (tx0 - w.r.left), ty = y + ht / 2;
        drawText(g, w.text, R ? x + wd - lw : x, y, lw, ht, 12.5f * S, Color(255, 200, 205, 210));
        SolidBrush trk(Color(70, 255, 255, 255)); g.FillRectangle(&trk, tx, ty - 2 * S, tw, 4 * S);
        float f = (w.v - w.mn) / (w.mx - w.mn); f = std::max(0.f, std::min(1.f, f));
        SolidBrush fill(Color(255, 10, 132, 255)); g.FillRectangle(&fill, tx, ty - 2 * S, tw * f, 4 * S);
        SolidBrush knob(Color(255, 255, 255, 255)); g.FillEllipse(&knob, tx + tw * f - 7 * S, ty - 7 * S, 14 * S, 14 * S);
        drawText(g, num((int)std::lround(w.v)), R ? x : x + wd - vw, y, vw, ht, 12.5f * S, Color(255, 255, 255, 255), StringAlignmentFar);
        break;
      }
      case K_TOGGLE: {
        if (hov) fillRound(g, x - 2 * S, y, wd + 4 * S, ht, 7 * S, Color(24, 255, 255, 255));
        float pw = 32 * S, ph = 17 * S, px = R ? x + 2 * S : x + wd - pw - 2 * S, py = y + (ht - ph) / 2;
        drawText(g, w.text, R ? x + 42 * S : x + 2 * S, y, wd - 44 * S, ht, 12.5f * S, Color(255, 215, 220, 225));
        fillRound(g, px, py, pw, ph, ph / 2, w.on ? Color(255, 10, 132, 255) : Color(255, 85, 85, 90));
        SolidBrush k(Color(255, 255, 255, 255)); float d = ph - 4 * S;
        bool atRight = R ? !w.on : w.on;
        g.FillEllipse(&k, atRight ? px + pw - d - 2 * S : px + 2 * S, py + 2 * S, d, d);
        break;
      }
      case K_MENU: {
        if (hov) fillRound(g, x, y, wd, ht, 8 * S, w.id == M_CLEAR || w.id == M_QUIT ? Color(255, 215, 58, 48) : Color(36, 255, 255, 255));
        if (w.icon >= 0) drawIcon(g, ICON_SPECS[w.icon], R ? x + wd - 6 * S - 17 * S : x + 6 * S, y + (ht - 17 * S) / 2, 17 * S, Color(255, 221, 221, 221), 2.f);
        drawText(g, w.text, R ? x + 4 * S : x + 32 * S, y, wd - 36 * S, ht, 13 * S, Color(255, 235, 238, 240));
        break;
      }
      case K_LABEL: {
        Font f(family(), fpx(11.5f * S), FontStyleRegular, UnitPixel);
        StringFormat sf; sf.SetAlignment(StringAlignmentNear); sf.SetLineAlignment(StringAlignmentCenter);
        if (R) sf.SetFormatFlags(StringFormatFlagsDirectionRightToLeft);
        SolidBrush b(Color(255, 150, 165, 160));
        g.DrawString(w.text.c_str(), -1, &f, RectF(x, y, wd, ht), &sf, &b);
        break;
      }
      case K_HEAD: drawText(g, w.text, x, y, wd, ht, 12.5f * S, Color(255, 120, 205, 170)); break;
      case K_KEY: {
        float kw = 44 * S;
        drawText(g, w.text, R ? x + kw + 6 * S : x, y, wd - kw - 6 * S, ht, 12.5f * S, Color(255, 215, 220, 225));
        float kx = R ? x : x + wd - kw;
        fillRound(g, kx, y + 3 * S, kw, ht - 6 * S, 6 * S, w.on ? Color(255, 10, 132, 255) : (hov ? Color(70, 255, 255, 255) : Color(34, 255, 255, 255)), Color(60, 255, 255, 255));
        drawText(g, w.on ? L"..." : w.text2, kx, y, kw, ht, 12.5f * S, Color(255, 255, 255, 255), StringAlignmentCenter);
        break;
      }
      case K_INFO: {
        float kw = textWidth(w.text2, 11.5f * S) + 14 * S;
        drawText(g, w.text, R ? x + kw + 6 * S : x, y, wd - kw - 6 * S, ht, 12 * S, Color(255, 190, 196, 200));
        float kx = R ? x : x + wd - kw;
        fillRound(g, kx, y + 2 * S, kw, ht - 4 * S, 6 * S, Color(30, 255, 255, 255), Color(50, 255, 255, 255));
        drawText(g, w.text2, kx, y, kw, ht, 11.5f * S, Color(255, 235, 238, 240), StringAlignmentCenter);
        break;
      }
      case K_CHIP: {
        int rr = (w.color >> 16) & 255, gg = (w.color >> 8) & 255, bb = w.color & 255;
        bool dark = 0.299 * rr + 0.587 * gg + 0.114 * bb < 70;
        fillRound(g, x, y, wd, ht, 9 * S, dark ? Color(255, 216, 219, 224) : (hov ? Color(60, 255, 255, 255) : Color(30, 255, 255, 255)), hov ? Color(255, 10, 132, 255) : Color(50, 255, 255, 255));
        drawIcon(g, ICON_SPECS[w.icon], x + (wd - 18 * S) / 2, y + (ht - 18 * S) / 2, 18 * S, Color(255, rr, gg, bb), 2.2f);
        drawText(g, num((int)w.v), R ? x + wd - 15 * S : x + 3 * S, y + ht - 13 * S, 12 * S, 12 * S, 9.5f * S, dark ? Color(255, 60, 60, 60) : Color(255, 170, 180, 185), StringAlignmentCenter);
        break;
      }
      case K_CHIPADD: {
        Pen dp(hov ? Color(255, 10, 132, 255) : Color(110, 255, 255, 255), 1.3f * S); dp.SetDashStyle(DashStyleDash);
        GraphicsPath pth; roundRect(pth, x, y, wd, ht, 9 * S); g.DrawPath(&dp, &pth);
        drawText(g, L"+", x, y, wd, ht, 20 * S, Color(255, 215, 220, 225), StringAlignmentCenter);
        break;
      }
      case K_SEG: {
        fillRound(g, x + 1, y + 1, wd - 2, ht - 2, 7 * S, w.on ? Color(255, 10, 132, 255) : (hov ? Color(40, 255, 255, 255) : Color(22, 255, 255, 255)));
        drawText(g, w.text, x, y, wd, ht, 12.5f * S, Color(255, 235, 238, 240), StringAlignmentCenter);
        break;
      }
    }
  }
}

void paintFlyout(Graphics& g, int ox, int oy) {
  if (fw.empty()) return;
  fillRound(g, (float)ox, (float)oy, (float)flySize.cx, (float)flySize.cy, 12 * S, Color(244, 24, 26, 32), Color(38, 255, 255, 255));
  paintWidgets(g, fw, hoverFly, ox, oy);
}

void paintUi() {
  Graphics& g = *A.uil.g;
  A.uil.clear(0);
  if (A.mini) {
    fillRound(g, 0, 0, (float)RW(uiRect), (float)RH(uiRect), 21 * S, hoverBar == 0 ? Color(255, 10, 132, 255) : Color(245, 24, 26, 32), Color(60, 255, 255, 255));
    drawIcon(g, ICON_SPECS[IC_PEN], (RW(uiRect) - 20 * S) / 2, (RH(uiRect) - 20 * S) / 2, 20 * S, Color(255, 255, 255, 255), 2.f);
    return;
  }
  paintBarOrFly(g, A.barX - uiRect.left, A.barY - uiRect.top);
  if (A.fly != F_NONE) paintFlyout(g, flyPos.x - uiRect.left, flyPos.y - uiRect.top);
}

/* ---------------- tooltip ---------------- */
void hideTip() { if (tipShown && A.tip) { ShowWindow(A.tip, SW_HIDE); } tipShown = false; }
void showTip(const std::wstring& text, RECT anchor) {
  if (!A.tip || text.empty()) return;
  float px = 12.5f * S;
  HDC dc = GetDC(nullptr); Graphics mg(dc);
  Font f(family(), fpx(px), FontStyleRegular, UnitPixel);
  RectF tr; mg.MeasureString(text.c_str(), -1, &f, PointF(0, 0), &tr);
  ReleaseDC(nullptr, dc);
  int w = (int)std::ceil(tr.Width + 18 * S), h = (int)std::ceil(tr.Height + 10 * S);
  if (A.tipl.w != w || A.tipl.h != h) A.tipl.create(w, h);
  A.tipl.clear(0);
  fillRound(*A.tipl.g, 0.5f, 0.5f, (float)w - 1, (float)h - 1, 7 * S, Color(245, 14, 15, 19), Color(70, 255, 255, 255));
  drawText(*A.tipl.g, text, 0, 0, (float)w, (float)h, px, Color(255, 240, 242, 245), StringAlignmentCenter);
  RECT wa = monitorWork((anchor.left + anchor.right) / 2, (anchor.top + anchor.bottom) / 2);
  int x, y;
  if (A.vertical) {
    bool right = (anchor.left + anchor.right) / 2 < (wa.left + wa.right) / 2;
    x = right ? anchor.right + (int)(8 * S) : anchor.left - w - (int)(8 * S); y = (anchor.top + anchor.bottom) / 2 - h / 2;
  } else {
    bool below = (anchor.top + anchor.bottom) / 2 < (wa.top + wa.bottom) / 2;
    y = below ? anchor.bottom + (int)(8 * S) : anchor.top - h - (int)(8 * S); x = (anchor.left + anchor.right) / 2 - w / 2;
  }
  x = std::max((int)wa.left, std::min(x, (int)wa.right - w)); y = std::max((int)wa.top, std::min(y, (int)wa.bottom - h));
  POINT dst = {x, y}, src = {0, 0}; SIZE sz = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(A.tip, nullptr, &dst, &sz, A.tipl.dc, &src, 0, &bf, ULW_ALPHA);
  ShowWindow(A.tip, SW_SHOWNA);
  tipShown = true;
}

/* ---------------- interaction ---------------- */
RECT barItemScreen(int i) { RECT r = items[i].r; return {A.barX + r.left, A.barY + r.top, A.barX + r.right, A.barY + r.bottom}; }

int hitBarAt(int lx, int ly) {   // lx,ly: UI-window local
  if (A.mini) return inR({0, 0, RW(uiRect), RH(uiRect)}, lx, ly) ? 0 : -1;
  int bx = lx - (A.barX - uiRect.left), by = ly - (A.barY - uiRect.top);
  for (size_t i = 0; i < items.size(); i++) if (items[i].id != B_SEP && inR(items[i].r, bx, by)) return (int)i;
  return -1;
}
int hitFlyAt(int lx, int ly) {
  if (A.fly == F_NONE) return -1;
  int fx = lx - (flyPos.x - uiRect.left), fy = ly - (flyPos.y - uiRect.top);
  for (size_t i = 0; i < fw.size(); i++) if (inR(fw[i].r, fx, fy)) return (int)i;
  return -1;
}
void sliderGeom(const Widget& w, float* tx, float* tw) {
  float lw = w.lw > 0 ? w.lw : 74 * S, vw = 32 * S;
  *tx = w.r.left + (rtl() ? vw : lw); *tw = (float)RW(w.r) - lw - vw;
}
float sliderVal(const Widget& w, float fx) {
  float tx, tw; sliderGeom(w, &tx, &tw);
  float f = std::max(0.f, std::min(1.f, (fx - tx) / tw));
  return std::round(w.mn + f * (w.mx - w.mn));
}
void setSliderFromX(int idx, int lx) {
  Widget& w = fw[idx];
  float v = sliderVal(w, (float)(lx - (flyPos.x - uiRect.left)));
  w.v = v;
  if (w.id == W_SIZE) setPropSize(propKind(), v, false);
  else if (w.id == W_SMOOTH) A.smooth = (int)v;
  else if (w.id == W_FADESECS) A.fadeSecs = (int)v;
  needPrefsSave = true;
}
void toggleLang() { A.lang = A.lang == L_EN ? L_FA : L_EN; }

void flyAction(const Widget& w) {
  if (w.id >= W_SHAPE && w.id < W_SHAPE + 6) { canvasPickTool(SHAPE_ORDER[w.id - W_SHAPE]); return; }
  if (w.id >= W_SWATCH && w.id < W_SWATCH + 8) { setPropColor(propKind(), w.color); prefsSave(); return; }
  if (w.id >= W_PRESET && w.id < W_PRESET + 9) { applyPreset(w.id - W_PRESET); return; }
  if (w.id == W_PRESETADD) { addPresetFromCurrent(); return; }
  if (w.id >= W_PTOOL && w.id < W_PTOOL + 4) { A.fly = F_NONE; canvasPickPointer(w.id - W_PTOOL); return; }
  if (w.id >= W_ZOOM && w.id < W_ZOOM + 3) { A.zoom = w.v; prefsSave(); return; }
  switch (w.id) {
    case W_CUSTOM: PostMessage(A.ui, WM_APP + 1, 0, 0); return;
    case W_PRESS: A.pressure = !A.pressure; break;
    case W_SNAP: A.snap = !A.snap; break;
    case W_FADE: A.fade = !A.fade; break;
    case W_ERPIXEL: A.eraserMode = 0; break;
    case W_ERSTROKE: A.eraserMode = 1; break;
    case M_CLEAR: A.fly = F_NONE; canvasClear(); return;
    case M_PNG: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 2, 0, 0); return;
    case M_SHOT: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 3, 0, 0); return;
    case M_COPYSHOT: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 4, 0, 0); return;
    case M_SAVEPROJ: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 5, 0, 0); return;
    case M_OPENPROJ: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 6, 0, 0); return;
    case M_SETTINGS: A.fly = F_NONE; PostMessage(A.ui, WM_APP + 7, 0, 0); return;
    case M_ORIENT: A.vertical = !A.vertical; A.barX = INT_MIN; A.fly = F_NONE; break;
    case M_LANG: toggleLang(); break;
    case M_QUIT: quitApp(); return;
  }
  prefsSave();
}

void barAction(int id) {
  switch (id) {
    case B_MOUSE: canvasPickMouse(); return;
    case B_SELECT: canvasPickSelect(); return;
    case B_TEXT: canvasPickTool(sp::Tool::Text); return;
    case B_MARKER: canvasPickTool(sp::Tool::Marker); return;
    case B_PTOOLS: A.fly = A.fly == F_PTOOLS ? F_NONE : F_PTOOLS; return;
    case B_PEN: canvasPickTool(sp::Tool::Pen); return;
    case B_HL: canvasPickTool(sp::Tool::Hl); return;
    case B_ERASER: canvasPickTool(sp::Tool::Eraser); return;
    case B_SHAPES: A.fly = A.fly == F_SHAPES ? F_NONE : F_SHAPES; return;
    case B_PROPS: A.fly = A.fly == F_PROPS ? F_NONE : F_PROPS; return;
    case B_MORE: A.fly = A.fly == F_MORE ? F_NONE : F_MORE; return;
    case B_UNDO: canvasUndo(); return;
    case B_REDO: canvasRedo(); return;
    case B_HIDE: A.fly = F_NONE; uiToggleHidden(); return;
    case B_MINI: A.fly = F_NONE; uiToggleMini(); return;
  }
}

void pickCustomColor() {
  static COLORREF custom[16] = {};
  PK k = propKind();
  uint32_t cur = curColorOf(k);
  CHOOSECOLORW cc = {};
  cc.lStructSize = sizeof(cc); cc.hwndmani-maz = A.ui; cc.lpCustColors = custom;
  cc.rgbResult = RGB((cur >> 16) & 255, (cur >> 8) & 255, cur & 255); cc.Flags = CC_FULLOPEN | CC_RGBINIT;
  if (ChooseColorW(&cc)) {
    uint32_t c = 0xFF000000u | (GetRValue(cc.rgbResult) << 16) | (GetGValue(cc.rgbResult) << 8) | GetBValue(cc.rgbResult);
    if (k == PK_HL) A.customHl = c; else A.customPen = c;
    setPropColor(k, c);
    prefsSave();
  }
  uiRefresh();
}

/* ---------------- settings window ---------------- */
std::vector<Widget> sw;
SIZE setSz = {0, 0};
POINT setPos = {0, 0};
int setHover = -1, setDrag = -1, capturingAct = -1;
bool startupOn = false;
struct FixedKey { const wchar_t* keys; int label; };
const FixedKey FIXED[] = {{L"Ctrl+Z", S_F_UNDO}, {L"Ctrl+Y", S_F_REDO}, {L"Ctrl+S", S_F_SHOT}, {L"Ctrl+Shift+S", S_F_PNG}, {L"Ctrl+Alt+S", S_F_PROJ},
  {L"Ctrl+O", S_F_OPEN}, {L"Ctrl+C", S_F_COPY}, {L"Ctrl+Delete", S_F_CLEAR}, {L"Delete", S_F_DEL}, {L"[  ]", S_F_SIZE}, {L"1 - 9", S_F_PRESET},
  {L"Esc", S_F_ESC}, {L"Ctrl+,", S_F_SET}};

void addS(WK k, int id, RECT r, const std::wstring& t = L"", const std::wstring& t2 = L"", bool on = false, float v = 0, float mn = 0, float mx = 1, float lw = 0) {
  Widget w; w.k = k; w.id = id; w.r = r; w.text = t; w.text2 = t2; w.on = on; w.v = v; w.mn = mn; w.mx = mx; w.lw = lw; sw.push_back(w);
}

void buildSettingsLtr() {
  sw.clear(); S = uiScale();
  float pad = 18 * S, c1 = 290 * S, c2 = 380 * S, gap = 26 * S, row = 28 * S, x1 = pad, x2 = pad + c1 + gap, W = pad * 2 + c1 + c2 + gap, y = pad;
  addS(K_HEAD, 0, mk(x1, y, 400 * S, 28 * S), T(S_SETTINGS));
  { Widget c; c.k = K_BTN; c.id = SW_CLOSE; c.r = mk(W - pad - 28 * S, y, 28 * S, 28 * S); c.icon = IC_CROSS; sw.push_back(c); }
  y += 40 * S;
  float yl = y, yr = y;
  // ---- left column
  addS(K_HEAD, 0, mk(x1, yl, c1, 20 * S), T(S_LANGLABEL)); yl += 22 * S;
  addS(K_SEG, SW_LANG, mk(x1, yl, c1 / 2, row), L"English", L"", A.lang == L_EN);
  addS(K_SEG, SW_LANG + 1, mk(x1 + c1 / 2, yl, c1 / 2, row), L"فارسی", L"", A.lang == L_FA); yl += row + 12 * S;
  addS(K_HEAD, 0, mk(x1, yl, c1, 20 * S), T(S_SPEN)); yl += 22 * S;
  addS(K_SLIDER, SW_SMOOTH, mk(x1, yl, c1, row), T(S_SMOOTH), L"", false, (float)A.smooth, 0, 10, 100 * S); yl += row;
  addS(K_TOGGLE, SW_PRESS, mk(x1, yl, c1, row), T(S_PRESSURE), L"", A.pressure); yl += row;
  addS(K_LABEL, 0, mk(x1, yl, c1, 20 * S), T(S_SBTN)); yl += 20 * S;
  for (int i = 0; i < 4; i++) addS(K_SEG, SW_SB + i, mk(x1 + (i % 2) * c1 / 2, yl + (i / 2) * row, c1 / 2, row), T(S_SB0 + i), L"", A.penButton == i);
  yl += row * 2 + 6 * S;
  addS(K_TOGGLE, SW_TOUCH, mk(x1, yl, c1, row), T(S_TOUCH), L"", A.touchOff); yl += row;
  addS(K_TOGGLE, SW_STARTUP, mk(x1, yl, c1, row), T(S_STARTUP), L"", startupOn); yl += row + 10 * S;
  addS(K_HEAD, 0, mk(x1, yl, c1, 20 * S), T(S_BUILTIN)); yl += 22 * S;
  for (auto& f : FIXED) { addS(K_INFO, 0, mk(x1, yl, c1, 22 * S), T(f.label), f.keys); yl += 22 * S; }
  addS(K_LABEL, 0, mk(x1, yl + 2 * S, c1, 32 * S), T(S_F_HOLD)); yl += 36 * S;
  // ---- right column: configurable tool keys
  addS(K_HEAD, 0, mk(x2, yr, c2, 20 * S), T(S_SETTINGS)); sw.back().text = T(S_KEYSHINT); sw.back().k = K_LABEL; sw.back().r = mk(x2, yr, c2, 34 * S); yr += 38 * S;
  float cw = (c2 - 8 * S) / 2;
  for (int a = 0; a < ACT_COUNT; a++) {
    addS(K_KEY, SW_KEY + a, mk(x2 + (a % 2) * (cw + 8 * S), yr + (a / 2) * row, cw, row), ACTNAME[A.lang == L_FA ? 1 : 0][a], keyName(A.keys[a]), capturingAct == a);
  }
  yr += ((ACT_COUNT + 1) / 2) * row + 8 * S;
  addS(K_SEG, SW_RESETKEYS, mk(x2, yr, c2, row), T(S_RESETKEYS)); yr += row;
  float yb = std::max(yl, yr) + 6 * S;
  addS(K_LABEL, 0, mk(x1, yb, W - 2 * pad, 18 * S), credit());
  setSz.cx = (LONG)std::lround(W); setSz.cy = (LONG)std::lround(yb + 18 * S + pad);
}

void buildSettings() {
  buildSettingsLtr();
  if (rtl()) mirrorWidgets(sw, (int)setSz.cx);
}

void paintSettings() {
  if (A.setl.w != setSz.cx || A.setl.h != setSz.cy) A.setl.create(setSz.cx, setSz.cy);
  Graphics& g = *A.setl.g;
  A.setl.clear(0);
  fillRound(g, 0.5f, 0.5f, (float)setSz.cx - 1, (float)setSz.cy - 1, 14 * S, Color(250, 22, 24, 30), Color(70, 255, 255, 255));
  paintWidgets(g, sw, setHover, 0, 0);
  POINT src = {0, 0}; SIZE sz = {setSz.cx, setSz.cy}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(A.set, nullptr, &setPos, &sz, A.setl.dc, &src, 0, &bf, ULW_ALPHA);
}
void refreshSettings() { buildSettings(); paintSettings(); }

void settingsAction(const Widget& w) {
  if (w.id == SW_CLOSE) { settingsClose(); return; }
  if (w.id == SW_LANG) A.lang = L_EN;
  else if (w.id == SW_LANG + 1) A.lang = L_FA;
  else if (w.id == SW_PRESS) A.pressure = !A.pressure;
  else if (w.id >= SW_SB && w.id < SW_SB + 4) A.penButton = w.id - SW_SB;
  else if (w.id == SW_TOUCH) A.touchOff = !A.touchOff;
  else if (w.id == SW_STARTUP) { startupOn = !startupOn; startupSet(startupOn); }
  else if (w.id >= SW_KEY && w.id < SW_KEY + ACT_COUNT) { capturingAct = w.id - SW_KEY; refreshSettings(); return; }
  else if (w.id == SW_RESETKEYS) { resetKeys(); capturingAct = -1; }
  prefsSave(); refreshSettings(); uiRefresh();
}
int settingsHit(int lx, int ly) {
  for (size_t i = 0; i < sw.size(); i++) {
    WK k = sw[i].k;
    if (k == K_HEAD || k == K_LABEL || k == K_INFO) continue;
    if (inR(sw[i].r, lx, ly)) return (int)i;
  }
  return -1;
}

}  // namespace

/* ---------------- public ---------------- */
float uiScale() {
  bool placed = A.barX != INT_MIN && A.barY != INT_MIN;
  int cx = placed ? A.barX + 20 : 0, cy = placed ? A.barY + 20 : 0;
  HMONITOR m = MonitorFromPoint(POINT{cx, cy}, MONITOR_DEFAULTTOPRIMARY);
  UINT dx = 96, dy = 96;
  if (FAILED(GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy)) || dx == 0) dx = 96;
  return dx / 96.f;
}
void uiCloseFly() { if (A.fly != F_NONE) { A.fly = F_NONE; uiRefresh(); } }
void uiRefresh() {
  if (!A.ui) return;
  layoutAll();
  int w = RW(uiRect), h = RH(uiRect);
  if (w <= 0 || h <= 0) return;
  if (A.uil.w != w || A.uil.h != h) A.uil.create(w, h);
  paintUi();
  POINT dst = {uiRect.left, uiRect.top}, src = {0, 0}; SIZE sz = {w, h};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(A.ui, nullptr, &dst, &sz, A.uil.dc, &src, 0, &bf, ULW_ALPHA);
  if (!IsWindowVisible(A.ui)) ShowWindow(A.ui, SW_SHOWNA);
}
void uiToggleMini() { A.mini = !A.mini; A.fly = F_NONE; hideTip(); canvasApplyMode(); }
void uiToggleHidden() { A.hidden = !A.hidden; if (A.mini) A.mini = false; canvasApplyMode(); }
void uiToggleDraw() { A.drawMode = !A.drawMode; A.hidden = false; A.mini = false; canvasApplyMode(); }

void settingsOpen() {
  if (!A.set) return;
  startupOn = startupGet(); capturingAct = -1; setHover = -1; setDrag = -1;
  buildSettings();
  RECT wa = monitorWork(A.barX == INT_MIN ? 0 : A.barX, A.barY == INT_MIN ? 0 : A.barY);
  setPos.x = wa.left + (RW(wa) - setSz.cx) / 2; setPos.y = wa.top + std::max(10, (RH(wa) - (int)setSz.cy) / 2);
  paintSettings();
  ShowWindow(A.set, SW_SHOW);
  SetWindowPos(A.set, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
  SetForegroundWindow(A.set); SetFocus(A.set);
}
void settingsClose() {
  capturingAct = -1;
  if (A.set) ShowWindow(A.set, SW_HIDE);
  if (A.canvas) SetWindowPos(A.canvas, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

LRESULT CALLBACK SetProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_POINTERUPDATE: case WM_POINTERDOWN: case WM_POINTERUP: case WM_POINTERLEAVE: {
      if (m == WM_POINTERLEAVE) { if (setHover != -1) { setHover = -1; paintSettings(); } return 0; }
      POINTER_INFO pi;
      if (!GetPointerInfo(GET_POINTERID_WPARAM(wp), &pi)) return 0;
      int lx = pi.ptPixelLocation.x - setPos.x, ly = pi.ptPixelLocation.y - setPos.y;
      if (m == WM_POINTERUPDATE) {
        if (setDrag >= 0 && setDrag < (int)sw.size()) {
          Widget& w = sw[setDrag]; float v = sliderVal(w, (float)lx); w.v = v;
          if (w.id == SW_SMOOTH) A.smooth = (int)v;
          paintSettings(); return 0;
        }
        int hi = settingsHit(lx, ly);
        if (hi != setHover) { setHover = hi; paintSettings(); }
        return 0;
      }
      if (m == WM_POINTERDOWN) {
        if (pi.pointerType == PT_MOUSE && !(pi.pointerFlags & POINTER_FLAG_FIRSTBUTTON)) return 0;
        if (pi.pointerType == PT_MOUSE) SetCapture(h);
        int hi = settingsHit(lx, ly);
        if (hi < 0) return 0;
        Widget w = sw[hi];
        if (w.k == K_SLIDER) {
          setDrag = hi; sw[hi].v = sliderVal(w, (float)lx);
          if (w.id == SW_SMOOTH) A.smooth = (int)sw[hi].v;
          paintSettings(); return 0;
        }
        settingsAction(w);
        return 0;
      }
      if (pi.pointerType == PT_MOUSE) ReleaseCapture();
      if (setDrag >= 0) { setDrag = -1; prefsSave(); }
      return 0;
    }
    case WM_KEYDOWN:
      if (capturingAct >= 0) {
        if (wp == VK_ESCAPE) capturingAct = -1;
        else if (wp == VK_BACK || wp == VK_DELETE) { A.keys[capturingAct] = 0; capturingAct = -1; }
        else if (wp >= 'A' && wp <= 'Z') {
          for (int a = 0; a < ACT_COUNT; a++) if (A.keys[a] == (int)wp) A.keys[a] = 0;
          A.keys[capturingAct] = (int)wp; capturingAct = -1;
        } else return 0;
        prefsSave(); refreshSettings(); uiRefresh();
        return 0;
      }
      if (wp == VK_ESCAPE) settingsClose();
      return 0;
    case WM_CLOSE: settingsClose(); return 0;
    case WM_ERASEBKGND: return 1;
  }
  return DefWindowProcW(h, m, wp, lp);
}

LRESULT CALLBACK TipProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  if (m == WM_NCHITTEST) return HTTRANSPARENT;
  return DefWindowProcW(h, m, wp, lp);
}

LRESULT CALLBACK UiProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP: case WM_POINTERLEAVE: {
      UINT id = GET_POINTERID_WPARAM(wp);
      POINTER_INFO pi;
      if (m == WM_POINTERLEAVE) { hoverBar = hoverFly = -1; hideTip(); uiRefresh(); return 0; }
      if (!GetPointerInfo(id, &pi)) return 0;
      int sx = pi.ptPixelLocation.x, sy = pi.ptPixelLocation.y;
      int lx = sx - uiRect.left, ly = sy - uiRect.top;
      if (m == WM_POINTERUPDATE) {
        if (dragBar) { A.barX = sx - dragOff.x; A.barY = sy - dragOff.y; uiRefresh(); return 0; }
        if (dragSlider >= 0 && dragSlider < (int)fw.size()) { setSliderFromX(dragSlider, lx); uiRefresh(); return 0; }
        int hb = hitBarAt(lx, ly), hf = hitFlyAt(lx, ly);
        if (hb != hoverBar || hf != hoverFly) {
          hoverBar = hb; hoverFly = hf; hoverStart = GetTickCount(); hideTip();
          uiRefresh();
        }
        return 0;
      }
      if (m == WM_POINTERDOWN) {
        if (pi.pointerFlags & POINTER_FLAG_SECONDBUTTON) {
          int hf = hitFlyAt(lx, ly);
          if (hf >= 0 && fw[hf].k == K_CHIP) {
            int idx = fw[hf].id - W_PRESET;
            if (idx >= 0 && idx < (int)A.presets.size()) { A.presets.erase(A.presets.begin() + idx); prefsSave(); uiRefresh(); }
          }
          return 0;
        }
        if (pi.pointerType == PT_MOUSE && !(pi.pointerFlags & POINTER_FLAG_FIRSTBUTTON)) return 0;
        hideTip();
        if (pi.pointerType == PT_MOUSE) SetCapture(h);
        int hf = hitFlyAt(lx, ly);
        if (hf >= 0) {
          Widget w = fw[hf];
          if (w.k == K_SLIDER) { dragSlider = hf; setSliderFromX(hf, lx); uiRefresh(); }
          else { flyAction(w); uiRefresh(); }
          return 0;
        }
        int hb = hitBarAt(lx, ly);
        if (hb >= 0) {
          if (A.mini) { uiToggleMini(); return 0; }
          int bid = items[hb].id;
          if (bid == B_GRIP) { dragBar = true; dragOff = {sx - A.barX, sy - A.barY}; A.fly = F_NONE; uiRefresh(); return 0; }
          barAction(bid); uiRefresh();
        }
        return 0;
      }
      if (m == WM_POINTERUP) {
        if (pi.pointerType == PT_MOUSE) ReleaseCapture();
        bool was = dragBar || dragSlider >= 0;
        dragBar = false; dragSlider = -1;
        if (was) canvasCommitEdit();
        if (was || needPrefsSave) { needPrefsSave = false; prefsSave(); }
        return 0;
      }
      return 0;
    }
    case WM_TIMER:
      if (wp == 1 && hoverBar >= 0 && !tipShown && !dragBar && dragSlider < 0 && A.fly == F_NONE && !A.mini && GetTickCount() - hoverStart > 450) {
        if (hoverBar < (int)items.size()) showTip(barTip(items[hoverBar].id), barItemScreen(hoverBar));
      }
      return 0;
    case WM_APP + 1: pickCustomColor(); return 0;
    case WM_APP + 2: doSavePng(); return 0;
    case WM_APP + 3: doSaveShot(); return 0;
    case WM_APP + 4: doCopyShot(); return 0;
    case WM_APP + 5: doSaveProject(); return 0;
    case WM_APP + 6: doOpenProject(); return 0;
    case WM_APP + 7: settingsOpen(); return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_SETCURSOR: SetCursor(LoadCursor(nullptr, IDC_ARROW)); return TRUE;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
  }
  return DefWindowProcW(h, m, wp, lp);
}
