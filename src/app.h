// Shared declarations for the Windows shell (canvas window, toolbar window, tray, hotkeys).
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <algorithm>
#include <climits>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <string>
#include <vector>
#include "engine.h"

#define APP_NAME L"maz_pen"
#define APP_AUTHOR L"mani_maz"
#define APP_VERSION L"2.0.2"

enum Lang { L_EN = 0, L_FA = 1 };
enum Fly { F_NONE = 0, F_SHAPES, F_PROPS, F_MORE, F_PTOOLS };
enum PTool { P_LASER = 0, P_SPOT, P_LOUPE, P_HALO };
// Actions that can be bound to a single key (configurable in Settings)
enum Act { ACT_MOUSE, ACT_SELECT, ACT_PEN, ACT_HL, ACT_ERASER, ACT_LINE, ACT_ARROW, ACT_CIRCLE, ACT_RECT, ACT_CROSS, ACT_CHECK, ACT_TEXT, ACT_MARKER,
           ACT_LASER, ACT_SPOT, ACT_LOUPE, ACT_HALO, ACT_FADE, ACT_SNAP, ACT_COPYSHOT, ACT_COUNT };
struct Preset { int kind = 2; uint32_t color = 0xFFFF3B30u; float size = 4; bool fade = false; };   // kind: sp::Tool value, or 100 + PTool

// A 32-bit premultiplied-alpha DIB with a GDI+ Graphics bound to it.
struct Layer {
  int w = 0, h = 0;
  HDC dc = nullptr; HBITMAP bmp = nullptr, old = nullptr;
  uint32_t* bits = nullptr;
  Gdiplus::Bitmap* gb = nullptr; Gdiplus::Graphics* g = nullptr;
  bool create(int W, int H);
  void destroy();
  void clear(uint32_t premulArgb);
};

struct App {
  HINSTANCE hi = nullptr;
  HWND canvas = nullptr, ui = nullptr, tip = nullptr, msg = nullptr, ptr = nullptr, dim = nullptr, rad = nullptr, set = nullptr;
  int vx = 0, vy = 0, vw = 0, vh = 0;          // virtual screen
  Layer base, frame, uil, tipl, ptrl, radl, setl;
  sp::Doc doc;

  // persisted settings
  int lang = L_EN;
  bool vertical = true;
  int barX = INT_MIN, barY = INT_MIN;   // INT_MIN = not placed yet
  sp::Tool tool = sp::Tool::Pen, lastShape = sp::Tool::Arrow;
  uint32_t penColor = 0xFFFF3B30u, hlColor = 0xFFFFEB3Bu, customPen = 0xFFFF00FFu, customHl = 0xFFFF00FFu;
  float sizePen = 4, sizeHl = 22, sizeEraser = 28, sizeShape = 4;
  int smooth = 4;
  bool pressure = true, snap = false, fade = false, touchOff = false;
  int fadeSecs = 4;
  int eraserMode = 0;      // 0 pixel, 1 whole stroke
  int penButton = 1;       // 0 radial menu, 1 eraser while held, 2 undo, 3 nothing
  float sizeText = 28, sizeMarker = 16, sizeLaser = 9, sizeSpot = 180, sizeLoupe = 130, sizeHalo = 42, zoom = 2.5f;
  uint32_t colorLaser = 0xFFFF1744u, colorHalo = 0xFFFFEB3Bu;
  int ptool = P_LASER;
  int keys[ACT_COUNT] = {};
  std::vector<Preset> presets;

  // runtime
  bool drawMode = true, hidden = false, mini = false;
  bool selectMode = false;   // select / move tool active (within draw mode)
  bool ptoolOn = false;      // a presentation tool (laser, spotlight...) is active (within mouse mode)
  bool textEditing = false;
  int sel = -1;              // selected stroke index
  Fly fly = F_NONE;
  int flyAnchor = -1;
};
extern App A;

/* gfx.cpp */
void drawStroke(Gdiplus::Graphics& g, const sp::Stroke& s, bool live, float alphaMul, int eraseAlpha);
void measureText(sp::Stroke& s);
void loadFonts();
const Gdiplus::FontFamily* fontFor(bool persian);
void textCaret(const sp::Stroke& s, float* cx, float* cy, float* ch);
void drawIcon(Gdiplus::Graphics& g, const wchar_t* spec, float x, float y, float size, Gdiplus::Color c, float lineWidth);
bool saveBitmapPng(Gdiplus::Bitmap& b, const wchar_t* path);
bool exportDrawingsPng(const wchar_t* path);
extern const wchar_t* ICON_SPECS[];
enum IconId { IC_MOUSE, IC_PEN, IC_HL, IC_ERASER, IC_LINE, IC_ARROW, IC_CIRCLE, IC_RECT, IC_CROSS, IC_CHECK, IC_UNDO, IC_REDO, IC_TRASH,
              IC_EYE, IC_EYEOFF, IC_PNG, IC_MINI, IC_POWER, IC_MORE, IC_SLIDERS, IC_SHAPES, IC_ORIENT, IC_GLOBE,
              IC_SELECT, IC_TEXT, IC_MARKER, IC_LASER, IC_SPOT, IC_LOUPE, IC_HALO, IC_PTOOLS, IC_COUNT };

/* canvas.cpp */
void canvasCreateLayers();
void canvasRedrawBase(int skipIdx = -1);
void canvasPresent(const RECT* dirty);
void canvasPresentAll();
void canvasApplyMode();
LRESULT CALLBACK CanvasProc(HWND, UINT, WPARAM, LPARAM);
void canvasUndo(); void canvasRedo(); void canvasClear();
void canvasPickTool(sp::Tool t);
void canvasQuickColor(uint32_t c);
void canvasRunAction(int act);
void applyPreset(int i);
void resetKeys();
void canvasPickSelect();
void canvasPickMouse();
void canvasPickPointer(int p);
void canvasDeleteSelection();
void canvasEditSel(bool color, uint32_t c, float size, bool final);
void canvasCommitEdit();
void canvasCommitText();
bool canvasVisible();
void canvasAdjustSize(int dir);
float& toolSize(sp::Tool t);
float& pointerSize();
uint32_t* pointerColor();
uint32_t& toolColor(sp::Tool t);
void doSavePng();

/* shot.cpp: screenshots, projects, start with Windows */
void doSaveShot();
void doCopyShot();
void doSaveProject();
void doOpenProject();
bool startupGet();
void startupSet(bool on);

/* radial.cpp: right-click quick menu */
LRESULT CALLBACK RadProc(HWND, UINT, WPARAM, LPARAM);
void radialOpen(int sx, int sy);
void radialClose();
bool radialIsOpen();

/* pointer.cpp (laser, spotlight, magnifier, halo) */
LRESULT CALLBACK PtrProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK DimProc(HWND, UINT, WPARAM, LPARAM);
void pointerApply();
void pointerTick();
void pointerRelayout();

/* ui.cpp */
LRESULT CALLBACK UiProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TipProc(HWND, UINT, WPARAM, LPARAM);
void uiRefresh();                 // re-layout + repaint toolbar window
void uiCloseFly();
float uiScale();
const wchar_t* T(int id);
void uiToggleMini();
void uiToggleHidden();
void uiToggleDraw();

/* settings window (ui.cpp) */
LRESULT CALLBACK SetProc(HWND, UINT, WPARAM, LPARAM);
void settingsOpen();
void settingsClose();
void addPresetFromCurrent();
std::wstring keyName(int vk);

/* main.cpp */
void prefsSave();
void prefsFlush();
void prefsLoad();
void updateHotkeys();
void quitApp();
