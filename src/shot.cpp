// Screenshots (screen + drawings), project files and "start with Windows".
#include "app.h"
#include <commdlg.h>
using namespace Gdiplus;

namespace {
// Grabs the whole virtual screen (our own windows are excluded from capture) and paints the drawings on top.
bool captureComposite(Layer& out) {
  if (!out.create(A.vw, A.vh)) return false;
  HDC sdc = GetDC(nullptr);
  BitBlt(out.dc, 0, 0, A.vw, A.vh, sdc, A.vx, A.vy, SRCCOPY | CAPTUREBLT);
  ReleaseDC(nullptr, sdc);
  size_t n = (size_t)A.vw * A.vh;
  for (size_t i = 0; i < n; i++) out.bits[i] |= 0xFF000000u;
  if (!A.hidden && !A.doc.strokes.empty()) {
    Bitmap d(A.vw, A.vh, PixelFormat32bppARGB);
    Graphics dg(&d);
    dg.SetSmoothingMode(SmoothingModeAntiAlias);
    dg.Clear(Color(0, 0, 0, 0));
    for (auto& s : A.doc.strokes) drawStroke(dg, s, false, 1.f, 0);
    out.g->DrawImage(&d, Rect(0, 0, A.vw, A.vh), 0, 0, A.vw, A.vh, UnitPixel);
  }
  return true;
}

bool askPath(bool save, wchar_t* path, const wchar_t* filter, const wchar_t* ext) {
  OPENFILENAMEW ofn = {};
  ofn.lStructSize = sizeof(ofn); ofn.hwndmani-maz = A.ui; ofn.lpstrFilter = filter; ofn.lpstrFile = path; ofn.nMaxFile = MAX_PATH;
  ofn.lpstrDefExt = ext; ofn.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
  bool ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
  SetWindowPos(A.canvas, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  return ok;
}
bool writeFile(const wchar_t* path, const std::string& data) {
  HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  DWORD w = 0; bool ok = WriteFile(h, data.data(), (DWORD)data.size(), &w, nullptr) && w == data.size();
  CloseHandle(h); return ok;
}
bool readFile(const wchar_t* path, std::string& out) {
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER sz; GetFileSizeEx(h, &sz);
  if (sz.QuadPart > 400000000LL) { CloseHandle(h); return false; }
  out.resize((size_t)sz.QuadPart); DWORD r = 0;
  bool ok = ReadFile(h, &out[0], (DWORD)out.size(), &r, nullptr) && r == out.size();
  CloseHandle(h); return ok;
}
const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* RUNNAME = L"maz_pen";
const wchar_t* RUNNAME_OLD = L"Screen Pen Native";   // value written by earlier builds
struct Guard { Layer& l; ~Guard() { l.destroy(); } };
}  // namespace

void doSaveShot() {
  Layer shot; Guard gd{shot};
  if (!captureComposite(shot)) { MessageBoxW(A.ui, L"Could not capture the screen.", APP_NAME, MB_ICONWARNING); return; }
  wchar_t path[MAX_PATH] = L"screenshot.png";
  if (askPath(true, path, L"PNG\0*.png\0", L"png")) saveBitmapPng(*shot.gb, path);
}

void doCopyShot() {
  Layer shot; Guard gd{shot};
  if (!captureComposite(shot)) return;
  HBITMAP hb = nullptr;
  if (shot.gb->GetHBITMAP(Color(255, 0, 0, 0), &hb) != Ok || !hb) return;
  if (OpenClipboard(A.ui)) {
    EmptyClipboard();
    if (!SetClipboardData(CF_BITMAP, hb)) DeleteObject(hb);   // on success the clipboard owns the bitmap
    CloseClipboard();
  } else DeleteObject(hb);
}

void doSaveProject() {
  wchar_t path[MAX_PATH] = L"drawings.spen";
  if (!askPath(true, path, L"maz_pen project\0*.spen\0", L"spen")) return;
  if (!writeFile(path, sp::serialize(A.doc.strokes, A.vw, A.vh))) MessageBoxW(A.ui, L"Could not save the project.", APP_NAME, MB_ICONWARNING);
}

void doOpenProject() {
  wchar_t path[MAX_PATH] = L"";
  if (!askPath(false, path, L"maz_pen project\0*.spen\0", L"spen")) return;
  std::string data; std::vector<sp::Stroke> list; int w = 0, h = 0;
  if (!readFile(path, data) || !sp::deserialize(data, list, w, h) || w <= 0 || h <= 0) {
    MessageBoxW(A.ui, L"This is not a valid project file.", APP_NAME, MB_ICONWARNING); return;
  }
  float fx = (float)A.vw / w, fy = (float)A.vh / h;
  if (std::fabs(fx - 1) > 0.001f || std::fabs(fy - 1) > 0.001f) for (auto& s : list) sp::scaleStroke(s, 0, 0, fx, fy);
  A.sel = -1; A.hidden = false;
  A.doc.replaceAll(std::move(list));
  canvasRedrawBase(); canvasApplyMode();
}

bool startupGet() {
  HKEY k;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, KEY_READ, &k) != ERROR_SUCCESS) return false;
  bool ok = RegQueryValueExW(k, RUNNAME, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
  RegCloseKey(k); return ok;
}
void startupSet(bool on) {
  HKEY k;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
  RegDeleteValueW(k, RUNNAME_OLD);
  if (on) {
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring v = std::wstring(L"\"") + exe + L"\" --hidden";
    RegSetValueExW(k, RUNNAME, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
  } else RegDeleteValueW(k, RUNNAME);
  RegCloseKey(k);
}
