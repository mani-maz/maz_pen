// maz_pen (by mani_maz) - entry point: windows, tray icon, global hotkeys, preferences.
#include "app.h"
#include <shellapi.h>
#include <shlobj.h>
#include <cstdio>

App A;

namespace {
const UINT WM_TRAY = WM_APP + 10;
ULONG_PTR gdiToken = 0;
NOTIFYICONDATAW nid = {};
bool undoKeysOn = false;
enum { HK_HIDE = 1, HK_MINI, HK_DRAW, HK_UNDO = 10, HK_REDO, HK_REDO2 };
enum { CMD_HIDE = 1, CMD_MINI, CMD_DRAW, CMD_QUIT };

std::wstring iniPath() {
  wchar_t dir[MAX_PATH] = L"";
  SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, dir);
  std::wstring root = dir, d = root + L"\\maz_pen", ini = d + L"\\settings.ini";
  static bool checked = false;
  if (!checked) {   // first call: create the folder and carry settings over from the old "ScreenPen" name
    checked = true;
    CreateDirectoryW(d.c_str(), nullptr);
    std::wstring old = root + L"\\ScreenPen\\settings.ini";
    if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES) CopyFileW(old.c_str(), ini.c_str(), TRUE);
  }
  return ini;
}
int getInt(const wchar_t* k, int def) { return (int)GetPrivateProfileIntW(L"app", k, def, iniPath().c_str()); }
void putInt(const wchar_t* k, long long v) { wchar_t b[32]; swprintf(b, 32, L"%lld", v); WritePrivateProfileStringW(L"app", k, b, iniPath().c_str()); }

LRESULT CALLBACK MsgProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_HOTKEY:
      switch (wp) {
        case HK_HIDE: uiToggleHidden(); break;
        case HK_MINI: uiToggleMini(); break;
        case HK_DRAW: uiToggleDraw(); break;
        case HK_UNDO: canvasUndo(); break;
        case HK_REDO: case HK_REDO2: canvasRedo(); break;
      }
      return 0;
    case WM_TIMER:
      if (wp == 99) { KillTimer(h, 99); prefsFlush(); }
      return 0;
    case WM_TRAY:
      if (LOWORD(lp) == WM_LBUTTONUP) uiToggleMini();
      else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) {
        bool fa = A.lang == L_FA;
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, CMD_HIDE, fa ? L"مخفی / نمایش نوشته‌ها" : L"Hide / show drawings");
        AppendMenuW(menu, MF_STRING, CMD_MINI, fa ? L"کوچک / باز کردن نوار ابزار" : L"Minimize / open toolbar");
        AppendMenuW(menu, MF_STRING, CMD_DRAW, fa ? L"حالت نوشتن ⇄ موس" : L"Draw ⇄ mouse mode");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, CMD_QUIT, fa ? L"خروج" : L"Quit");
        POINT pt; GetCursorPos(&pt);
        SetForegroundWindow(h);
        TrackPopupMenu(menu, TPM_RIGHTBUTTON | (fa ? TPM_LAYOUTRTL : 0), pt.x, pt.y, 0, h, nullptr);
        DestroyMenu(menu);
        PostMessage(h, WM_NULL, 0, 0);
      }
      return 0;
    case WM_COMMAND:
      switch (LOWORD(wp)) {
        case CMD_HIDE: uiToggleHidden(); break;
        case CMD_MINI: uiToggleMini(); break;
        case CMD_DRAW: uiToggleDraw(); break;
        case CMD_QUIT: quitApp(); break;
      }
      return 0;
  }
  return DefWindowProcW(h, m, wp, lp);
}
}  // namespace

void updateHotkeys() {
  bool need = A.drawMode && !A.hidden && !A.mini && !A.textEditing;
  if (need == undoKeysOn || !A.msg) return;
  undoKeysOn = need;
  if (need) {
    RegisterHotKey(A.msg, HK_UNDO, MOD_CONTROL | MOD_NOREPEAT, 'Z');
    RegisterHotKey(A.msg, HK_REDO, MOD_CONTROL | MOD_NOREPEAT, 'Y');
    RegisterHotKey(A.msg, HK_REDO2, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, 'Z');
  } else {
    UnregisterHotKey(A.msg, HK_UNDO); UnregisterHotKey(A.msg, HK_REDO); UnregisterHotKey(A.msg, HK_REDO2);
  }
}

static const int DEFAULT_KEYS[ACT_COUNT] = {'M', 'V', 'P', 'H', 'E', 'L', 'A', 'O', 'R', 'X', 'K', 'T', 'N', 'J', 'S', 'G', 'D', 'F', 'Q', 'C'};
void resetKeys() { for (int i = 0; i < ACT_COUNT; i++) A.keys[i] = DEFAULT_KEYS[i]; }

static void defaultPresets() {
  A.presets.clear();
  Preset a; a.kind = (int)sp::Tool::Pen; a.color = 0xFFFF3B30u; a.size = 4; A.presets.push_back(a);
  Preset b; b.kind = (int)sp::Tool::Hl; b.color = 0xFFFFEB3Bu; b.size = 22; A.presets.push_back(b);
  Preset c; c.kind = (int)sp::Tool::Arrow; c.color = 0xFF0A84FFu; c.size = 5; A.presets.push_back(c);
}

void prefsSave() {   // debounced: many setting changes (e.g. slider drags) produce one disk write
  if (A.msg) SetTimer(A.msg, 99, 500, nullptr);
}

void prefsFlush() {
  { // key bindings and presets
    std::wstring ks, ps; wchar_t b[96];
    for (int i = 0; i < ACT_COUNT; i++) { swprintf(b, 96, L"%d,", A.keys[i]); ks += b; }
    for (auto& p : A.presets) { swprintf(b, 96, L"%d,%u,%d,%d;", p.kind, (unsigned)p.color, (int)std::lround(p.size), p.fade ? 1 : 0); ps += b; }
    WritePrivateProfileStringW(L"app", L"keys", ks.c_str(), iniPath().c_str());
    WritePrivateProfileStringW(L"app", L"presets", ps.empty() ? L"none" : ps.c_str(), iniPath().c_str());
  }
  putInt(L"lang", A.lang); putInt(L"vertical", A.vertical);
  putInt(L"barSet", A.barX != INT_MIN && A.barY != INT_MIN); putInt(L"barX", A.barX == INT_MIN ? 0 : A.barX); putInt(L"barY", A.barY == INT_MIN ? 0 : A.barY);
  putInt(L"tool", (int)A.tool); putInt(L"lastShape", (int)A.lastShape);
  putInt(L"penColor", A.penColor); putInt(L"hlColor", A.hlColor); putInt(L"customPen", A.customPen); putInt(L"customHl", A.customHl);
  putInt(L"sizePen", (int)A.sizePen); putInt(L"sizeHl", (int)A.sizeHl); putInt(L"sizeEraser", (int)A.sizeEraser); putInt(L"sizeShape", (int)A.sizeShape);
  putInt(L"smooth", A.smooth); putInt(L"pressure", A.pressure); putInt(L"snap", A.snap); putInt(L"fade", A.fade); putInt(L"fadeSecs", A.fadeSecs);
  putInt(L"sizeText", (int)A.sizeText); putInt(L"sizeMarker", (int)A.sizeMarker); putInt(L"sizeLaser", (int)A.sizeLaser); putInt(L"sizeSpot", (int)A.sizeSpot);
  putInt(L"sizeLoupe", (int)A.sizeLoupe); putInt(L"sizeHalo", (int)A.sizeHalo); putInt(L"zoom10", (int)std::lround(A.zoom * 10)); putInt(L"colorLaser", A.colorLaser); putInt(L"colorHalo", A.colorHalo); putInt(L"ptool", A.ptool);
  putInt(L"eraserMode", A.eraserMode); putInt(L"penButton", A.penButton); putInt(L"touchOff", A.touchOff);
}
void prefsLoad() {
  resetKeys();
  {
    wchar_t buf[2048] = L"";
    GetPrivateProfileStringW(L"app", L"keys", L"", buf, 2048, iniPath().c_str());
    wchar_t* c = buf; int i = 0;
    while (*c && i < ACT_COUNT) { A.keys[i++] = (int)wcstol(c, &c, 10); if (*c == L',') c++; }
    GetPrivateProfileStringW(L"app", L"presets", L"", buf, 2048, iniPath().c_str());
    if (!buf[0]) defaultPresets();
    else if (wcscmp(buf, L"none") == 0) A.presets.clear();
    else {
      A.presets.clear(); c = buf;
      while (*c && A.presets.size() < 9) {
        Preset p; wchar_t* e;
        p.kind = (int)wcstol(c, &e, 10); if (*e != L',') break; c = e + 1;
        p.color = (uint32_t)wcstoul(c, &e, 10) | 0xFF000000u; if (*e != L',') break; c = e + 1;
        p.size = (float)wcstol(c, &e, 10); if (*e != L',') break; c = e + 1;
        p.fade = wcstol(c, &e, 10) != 0; c = e; if (*c == L';') c++;
        A.presets.push_back(p);
      }
    }
  }
  A.lang = getInt(L"lang", L_EN) == L_FA ? L_FA : L_EN; A.vertical = getInt(L"vertical", 1) != 0;
  if (getInt(L"barSet", 0)) { A.barX = getInt(L"barX", 0); A.barY = getInt(L"barY", 0); } else { A.barX = INT_MIN; A.barY = INT_MIN; }
  int t = getInt(L"tool", 0); A.tool = (t >= 0 && t <= (int)sp::Tool::Marker && t != (int)sp::Tool::Eraser) ? (sp::Tool)t : sp::Tool::Pen;
  if (A.tool == sp::Tool::Eraser) A.tool = sp::Tool::Pen;
  int ls = getInt(L"lastShape", (int)sp::Tool::Arrow); A.lastShape = (ls >= (int)sp::Tool::Line && ls <= (int)sp::Tool::Check) ? (sp::Tool)ls : sp::Tool::Arrow;
  A.penColor = (uint32_t)getInt(L"penColor", (int)A.penColor) | 0xFF000000u; A.hlColor = (uint32_t)getInt(L"hlColor", (int)A.hlColor) | 0xFF000000u;
  A.customPen = (uint32_t)getInt(L"customPen", (int)A.customPen) | 0xFF000000u; A.customHl = (uint32_t)getInt(L"customHl", (int)A.customHl) | 0xFF000000u;
  A.sizePen = (float)getInt(L"sizePen", 4); A.sizeHl = (float)getInt(L"sizeHl", 22); A.sizeEraser = (float)getInt(L"sizeEraser", 28); A.sizeShape = (float)getInt(L"sizeShape", 4);
  A.smooth = std::max(0, std::min(10, getInt(L"smooth", 4))); A.pressure = getInt(L"pressure", 1) != 0; A.snap = getInt(L"snap", 0) != 0;
  A.fade = getInt(L"fade", 0) != 0; A.fadeSecs = std::max(1, std::min(15, getInt(L"fadeSecs", 4)));
  A.sizeText = (float)getInt(L"sizeText", 28); A.sizeMarker = (float)getInt(L"sizeMarker", 16); A.sizeLaser = (float)getInt(L"sizeLaser", 9); A.sizeSpot = (float)getInt(L"sizeSpot", 180);
  A.sizeLoupe = (float)getInt(L"sizeLoupe", 130); A.sizeHalo = (float)getInt(L"sizeHalo", 42); A.zoom = std::max(1.5f, std::min(6.f, getInt(L"zoom10", 25) / 10.f));
  A.colorLaser = (uint32_t)getInt(L"colorLaser", (int)A.colorLaser) | 0xFF000000u; A.colorHalo = (uint32_t)getInt(L"colorHalo", (int)A.colorHalo) | 0xFF000000u;
  { int pt = getInt(L"ptool", 0); A.ptool = (pt >= 0 && pt <= 3) ? pt : 0; }
  A.eraserMode = getInt(L"eraserMode", 0) ? 1 : 0; A.penButton = std::max(0, std::min(3, getInt(L"penButton", 1))); A.touchOff = getInt(L"touchOff", 0) != 0;
}

void quitApp() {
  prefsFlush();
  if (nid.cbSize) Shell_NotifyIconW(NIM_DELETE, &nid);
  UnregisterHotKey(A.msg, HK_HIDE); UnregisterHotKey(A.msg, HK_MINI); UnregisterHotKey(A.msg, HK_DRAW);
  UnregisterHotKey(A.msg, HK_UNDO); UnregisterHotKey(A.msg, HK_REDO); UnregisterHotKey(A.msg, HK_REDO2);
  PostQuitMessage(0);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR cmd, int) {
  A.hi = hi;
  HANDLE mtx = CreateMutexW(nullptr, TRUE, L"maz_pen.SingleInstance");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

  Gdiplus::GdiplusStartupInput gi;
  Gdiplus::GdiplusStartup(&gdiToken, &gi, nullptr);
  loadFonts();
  EnableMouseInPointer(TRUE);   // mouse, pen and touch all arrive as WM_POINTER* messages

  auto reg = [&](const wchar_t* name, WNDPROC proc) {
    WNDCLASSEXW wc = {}; wc.cbSize = sizeof(wc); wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = name;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hIcon = LoadIcon(hi, MAKEINTRESOURCE(1)); wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);
  };
  reg(L"SPMsg", MsgProc); reg(L"SPCanvas", CanvasProc); reg(L"SPUi", UiProc); reg(L"SPTip", TipProc); reg(L"SPPtr", PtrProc); reg(L"SPDim", DimProc); reg(L"SPRad", RadProc); reg(L"SPSet", SetProc);

  A.msg = CreateWindowExW(WS_EX_TOOLWINDOW, L"SPMsg", L"maz_pen", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hi, nullptr);
  prefsLoad();
  if (cmd && wcsstr(cmd, L"--hidden")) A.mini = true;
  A.drawMode = true;

  canvasCreateLayers();
  A.canvas = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"SPCanvas", L"maz_pen canvas", WS_POPUP,
                             A.vx, A.vy, A.vw, A.vh, nullptr, nullptr, hi, nullptr);
  A.ui = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"SPUi", L"maz_pen toolbar", WS_POPUP,
                         0, 0, 10, 10, A.canvas, nullptr, hi, nullptr);
  A.tip = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"SPTip", L"", WS_POPUP,
                          0, 0, 10, 10, A.ui, nullptr, hi, nullptr);
  A.ptr = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"SPPtr", L"", WS_POPUP,
                          0, 0, 10, 10, A.canvas, nullptr, hi, nullptr);
  A.dim = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"SPDim", L"", WS_POPUP,
                          A.vx, A.vy, A.vw, A.vh, A.canvas, nullptr, hi, nullptr);
  A.rad = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"SPRad", L"", WS_POPUP, 0, 0, 10, 10, A.canvas, nullptr, hi, nullptr);
  A.set = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"SPSet", L"maz_pen settings", WS_POPUP, 0, 0, 10, 10, A.canvas, nullptr, hi, nullptr);
  if (A.dim) SetLayeredWindowAttributes(A.dim, 0, 190, LWA_ALPHA);
  // Keep our own windows out of screen captures (magnifier, screenshots). 0x11 = WDA_EXCLUDEFROMCAPTURE (Windows 10 2004+)
  for (HWND w : {A.canvas, A.ui, A.tip, A.ptr, A.dim, A.rad}) if (w) SetWindowDisplayAffinity(w, 0x11);
  if (!A.canvas || !A.ui || !A.tip || !A.ptr || !A.dim || !A.rad || !A.set) { MessageBoxW(nullptr, L"Could not create windows.", APP_NAME, MB_ICONERROR); return 1; }
  SetTimer(A.ui, 1, 100, nullptr);

  nid.cbSize = sizeof(nid); nid.hWnd = A.msg; nid.uID = 1; nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  nid.uCallbackMessage = WM_TRAY; nid.hIcon = LoadIcon(hi, MAKEINTRESOURCE(1)); wcscpy(nid.szTip, L"maz_pen - by mani_maz");
  Shell_NotifyIconW(NIM_ADD, &nid);

  RegisterHotKey(A.msg, HK_HIDE, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, 'D');
  RegisterHotKey(A.msg, HK_MINI, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, 'M');
  RegisterHotKey(A.msg, HK_DRAW, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, VK_SPACE);

  canvasApplyMode();

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }

  Gdiplus::GdiplusShutdown(gdiToken);
  if (mtx) CloseHandle(mtx);
  return 0;
}
