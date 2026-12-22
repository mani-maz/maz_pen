#include "app.h"
#include <cmath>
#include <sstream>
using namespace Gdiplus;

/* ---------------- Layer ---------------- */
bool Layer::create(int W, int H) {
  destroy();
  if (W <= 0 || H <= 0) return false;
  w = W; h = H;
  HDC sdc = GetDC(nullptr);
  dc = CreateCompatibleDC(sdc);
  BITMAPINFO bi = {};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H;   // top-down
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
  void* p = nullptr;
  bmp = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
  ReleaseDC(nullptr, sdc);
  if (!bmp || !p) { destroy(); return false; }
  bits = (uint32_t*)p;
  old = (HBITMAP)SelectObject(dc, bmp);
  gb = new Bitmap(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits);
  g = new Graphics(gb);
  g->SetSmoothingMode(SmoothingModeAntiAlias);
  g->SetPixelOffsetMode(PixelOffsetModeHalf);
  g->SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  return true;
}
void Layer::destroy() {
  delete g; g = nullptr;
  delete gb; gb = nullptr;
  if (dc && old) SelectObject(dc, old);
  if (bmp) DeleteObject(bmp);
  if (dc) DeleteDC(dc);
  dc = nullptr; bmp = nullptr; old = nullptr; bits = nullptr; w = h = 0;
}
void Layer::clear(uint32_t v) { if (bits) std::fill(bits, bits + (size_t)w * h, v); }

/* ---------------- fonts ---------------- */
// Vazirmatn (SIL Open Font License) is embedded as resource 2 and used for Persian text.
static Gdiplus::PrivateFontCollection* g_pfc = nullptr;
static Gdiplus::FontFamily* g_vazir = nullptr;
void loadFonts() {
  HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(2), RT_RCDATA);
  if (!r) return;
  HGLOBAL h = LoadResource(nullptr, r);
  void* p = h ? LockResource(h) : nullptr;
  DWORD sz = SizeofResource(nullptr, r);
  if (!p || !sz) return;
  g_pfc = new Gdiplus::PrivateFontCollection();
  if (g_pfc->AddMemoryFont(p, sz) != Gdiplus::Ok || g_pfc->GetFamilyCount() < 1) { delete g_pfc; g_pfc = nullptr; return; }
  Gdiplus::FontFamily fam[1]; INT found = 0;
  g_pfc->GetFamilies(1, fam, &found);
  if (found > 0) g_vazir = fam[0].Clone();
}
const Gdiplus::FontFamily* fontFor(bool persian) {
  static Gdiplus::FontFamily* seg = new Gdiplus::FontFamily(L"Segoe UI");
  return (persian && g_vazir) ? g_vazir : seg;
}

/* ---------------- stroke rendering ---------------- */
static Color toColor(uint32_t argb, float alphaMul) {
  int a = (int)std::lround(((argb >> 24) & 255) * alphaMul);
  a = std::max(0, std::min(255, a));
  return Color((BYTE)a, (BYTE)((argb >> 16) & 255), (BYTE)((argb >> 8) & 255), (BYTE)(argb & 255));
}
static bool hasRtl(const std::wstring& s) {
  for (wchar_t c : s) if ((c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFEFF)) return true;
  return false;
}

void measureText(sp::Stroke& s) {
  HDC dc = GetDC(nullptr);
  Graphics g(dc);
  Font f(fontFor(hasRtl(s.txt)), s.size, FontStyleRegular, UnitPixel);
  RectF r; g.MeasureString(s.txt.c_str(), (INT)s.txt.size(), &f, PointF(0, 0), &r);
  ReleaseDC(nullptr, dc);
  s.tw = r.Width; s.th = r.Height;
}

// Position of the caret (end of the last line) for text being edited.
void textCaret(const sp::Stroke& s, float* cx, float* cy, float* ch) {
  HDC dc = GetDC(nullptr); Graphics g(dc);
  Font f(fontFor(hasRtl(s.txt)), s.size, FontStyleRegular, UnitPixel);
  size_t nl = 0, last = 0;
  for (size_t i = 0; i < s.txt.size(); i++) if (s.txt[i] == L'\n') { nl++; last = i + 1; }
  std::wstring line = s.txt.substr(last);
  float w = 0;
  if (!line.empty()) {
    StringFormat sf(StringFormat::GenericTypographic()); sf.SetFormatFlags(StringFormatFlagsMeasureTrailingSpaces | StringFormatFlagsNoWrap);
    RectF r; g.MeasureString(line.c_str(), (INT)line.size(), &f, PointF(0, 0), &sf, &r); w = r.Width;
  }
  ReleaseDC(nullptr, dc);
  float lh = s.size * 1.25f;
  *cx = hasRtl(s.txt) ? s.x : s.x + w; *cy = s.y + nl * lh; *ch = lh;
}

// eraseAlpha: alpha written by the eraser (1 on the interactive canvas so the window still
// catches the mouse, 0 when exporting a transparent PNG).
void drawStroke(Graphics& g, const sp::Stroke& s, bool live, float alphaMul, int eraseAlpha) {
  (void)live;
  GraphicsState st = g.Save();
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  float a = alphaMul * s.alpha;
  if (s.t == sp::Tool::Hl) a *= 0.4f;
  Color col = toColor(s.color, a);
  if (s.t == sp::Tool::Eraser) { g.SetCompositingMode(CompositingModeSourceCopy); col = Color((BYTE)eraseAlpha, 0, 0, 0); }
  Pen pen(col, std::max(0.5f, s.size));
  pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
  pen.SetLineJoin(LineJoinRound);
  SolidBrush br(col);

  if (sp::isPointTool(s.t)) {
    const auto& p = s.pts;
    if (p.empty()) { g.Restore(st); return; }
    if (p.size() == 1) {
      float pf = (s.t == sp::Tool::Pen && p[0].p >= 0) ? 0.3f + 1.4f * p[0].p : 1.f;
      float r = s.size * pf / 2;
      g.FillEllipse(&br, p[0].x - r, p[0].y - r, 2 * r, 2 * r);
    } else if (s.t == sp::Tool::Pen && p[0].p >= 0) {
      for (size_t i = 1; i < p.size(); i++) {
        float pr = ((p[i - 1].p >= 0 ? p[i - 1].p : 0.5f) + (p[i].p >= 0 ? p[i].p : 0.5f)) / 2;
        Pen sp2(col, std::max(0.5f, s.size * (0.3f + 1.4f * pr)));
        sp2.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawLine(&sp2, p[i - 1].x, p[i - 1].y, p[i].x, p[i].y);
      }
    } else {
      std::vector<PointF> v; v.reserve(p.size());
      for (auto& q : p) v.push_back(PointF(q.x, q.y));
      if (v.size() >= 3) g.DrawCurve(&pen, v.data(), (INT)v.size(), 0.5f);
      else g.DrawLines(&pen, v.data(), (INT)v.size());
    }
  } else if (sp::isShapeTool(s.t)) {
    float bx = std::min(s.x0, s.x1), by = std::min(s.y0, s.y1), bw = std::fabs(s.x1 - s.x0), bh = std::fabs(s.y1 - s.y0);
    switch (s.t) {
      case sp::Tool::Line: g.DrawLine(&pen, s.x0, s.y0, s.x1, s.y1); break;
      case sp::Tool::Arrow: {
        float ang = std::atan2(s.y1 - s.y0, s.x1 - s.x0), hd = std::max(14.f, s.size * 4.5f);
        g.DrawLine(&pen, s.x0, s.y0, s.x1, s.y1);
        PointF h[3] = {PointF(s.x1 - hd * std::cos(ang - 0.45f), s.y1 - hd * std::sin(ang - 0.45f)), PointF(s.x1, s.y1),
                       PointF(s.x1 - hd * std::cos(ang + 0.45f), s.y1 - hd * std::sin(ang + 0.45f))};
        g.DrawLines(&pen, h, 3);
        break;
      }
      case sp::Tool::Circle: g.DrawEllipse(&pen, bx, by, std::max(bw, 1.f), std::max(bh, 1.f)); break;
      case sp::Tool::Rect: g.DrawRectangle(&pen, bx, by, bw, bh); break;
      case sp::Tool::Cross: g.DrawLine(&pen, bx, by, bx + bw, by + bh); g.DrawLine(&pen, bx + bw, by, bx, by + bh); break;
      case sp::Tool::Check: {
        PointF c[3] = {PointF(bx + bw * .08f, by + bh * .55f), PointF(bx + bw * .38f, by + bh * .88f), PointF(bx + bw * .94f, by + bh * .12f)};
        g.DrawLines(&pen, c, 3);
        break;
      }
      default: break;
    }
  } else if (s.t == sp::Tool::Text) {
    Font f(fontFor(hasRtl(s.txt)), s.size, FontStyleRegular, UnitPixel);
    StringFormat sf; if (hasRtl(s.txt)) sf.SetFormatFlags(StringFormatFlagsDirectionRightToLeft);
    g.SetTextRenderingHint(TextRenderingHintAntiAlias);
    if (hasRtl(s.txt)) { RectF lay(s.x, s.y, std::max(s.tw, 10.f), std::max(s.th, 10.f)); g.DrawString(s.txt.c_str(), (INT)s.txt.size(), &f, lay, &sf, &br); }
    else g.DrawString(s.txt.c_str(), (INT)s.txt.size(), &f, PointF(s.x, s.y), &sf, &br);
  } else if (s.t == sp::Tool::Marker) {
    float r = s.size;
    g.FillEllipse(&br, s.x - r, s.y - r, 2 * r, 2 * r);
    Pen ring(Color(230, 255, 255, 255), 2.f); g.DrawEllipse(&ring, s.x - r, s.y - r, 2 * r, 2 * r);
    int rr = (s.color >> 16) & 255, gg = (s.color >> 8) & 255, bb = s.color & 255;
    bool light = 0.299 * rr + 0.587 * gg + 0.114 * bb > 150;
    SolidBrush tb(light ? Color(255, 0, 0, 0) : Color(255, 255, 255, 255));
    FontFamily ff(L"Segoe UI"); Font f(&ff, r * 1.1f, FontStyleBold, UnitPixel);
    StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter);
    wchar_t num[16]; swprintf(num, 16, L"%d", s.n);
    g.DrawString(num, -1, &f, RectF(s.x - r, s.y - r, 2 * r, 2 * r), &sf, &tb);
  }
  g.Restore(st);
}

/* ---------------- vector icons (tiny path language) ----------------
   Commands (space separated, 24x24 grid):  M x y | L x y | Z | E cx cy rx ry | R x y w h | D cx cy r */
const wchar_t* ICON_SPECS[IC_COUNT] = {
  /* MOUSE   */ L"M 5 3 L 19 11 L 13 13 L 11 19 Z",
  /* PEN     */ L"M 4 20 L 5 16 L 16 5 L 19 8 L 8 19 Z M 14 7 L 17 10",
  /* HL      */ L"M 4 21 L 11 21 M 8 17 L 16 9 L 19 12 L 11 20 L 8 20 Z",
  /* ERASER  */ L"M 8 20 L 19 20 M 5 13 L 12 6 L 18 12 L 12 18 L 9 18 Z M 9 9 L 15 15",
  /* LINE    */ L"M 5 19 L 19 5",
  /* ARROW   */ L"M 5 19 L 19 5 M 9 5 L 19 5 L 19 15",
  /* CIRCLE  */ L"E 12 12 8 8",
  /* RECT    */ L"R 4 5 16 14",
  /* CROSS   */ L"M 6 6 L 18 18 M 18 6 L 6 18",
  /* CHECK   */ L"M 4 13 L 9 18 L 20 6",
  /* UNDO    */ L"M 9 14 L 4 9 L 9 4 M 4 9 L 14 9 L 17 10 L 19 13 L 19 16 L 17 19 L 14 21 L 11 21",
  /* REDO    */ L"M 15 14 L 20 9 L 15 4 M 20 9 L 10 9 L 7 10 L 5 13 L 5 16 L 7 19 L 10 21 L 13 21",
  /* TRASH   */ L"M 4 7 L 20 7 M 9 7 L 9 4 L 15 4 L 15 7 M 6 7 L 7 20 L 17 20 L 18 7",
  /* EYE     */ L"M 2 12 L 7 7 L 12 5 L 17 7 L 22 12 L 17 17 L 12 19 L 7 17 Z E 12 12 3 3",
  /* EYEOFF  */ L"M 2 12 L 7 7 L 12 5 L 17 7 L 22 12 L 17 17 L 12 19 L 7 17 Z E 12 12 3 3 M 3 3 L 21 21",
  /* PNG     */ L"R 3 4 18 16 E 9 10 1.5 1.5 M 21 16 L 16 11 L 8 19",
  /* MINI    */ L"M 9 5 L 16 12 L 9 19",
  /* POWER   */ L"M 12 3 L 12 11 M 7 6 L 5.5 9 L 5 12 L 6 16 L 9 19 L 12 20 L 15 19 L 18 16 L 19 12 L 18.5 9 L 17 6",
  /* MORE    */ L"D 5 12 1.6 D 12 12 1.6 D 19 12 1.6",
  /* SLIDERS */ L"M 4 7 L 14 7 M 18 7 L 20 7 M 4 17 L 6 17 M 10 17 L 20 17 E 16 7 2 2 E 8 17 2 2",
  /* SHAPES  */ L"R 3 11 9 9 E 16 8 5 5",
  /* ORIENT  */ L"R 3 4 18 16 M 9 4 L 9 20",
  /* GLOBE   */ L"E 12 12 9 9 M 3 12 L 21 12 M 12 3 L 12 21 E 12 12 4 9",
  /* SELECT  */ L"R 3 3 12 12 M 12 12 L 20 15 L 16.5 16.5 L 15 20 Z",
  /* TEXT    */ L"M 5 7 L 5 4 L 19 4 L 19 7 M 12 4 L 12 20 M 9 20 L 15 20",
  /* MARKER  */ L"E 12 12 9 9 M 10 10 L 12 8.5 L 12 16",
  /* LASER   */ L"D 12 12 3 M 12 3 L 12 6 M 12 18 L 12 21 M 3 12 L 6 12 M 18 12 L 21 12 M 5.6 5.6 L 7.7 7.7 M 16.3 16.3 L 18.4 18.4 M 18.4 5.6 L 16.3 7.7 M 7.7 16.3 L 5.6 18.4",
  /* SPOT    */ L"E 12 12 9 9 D 12 12 3.5",
  /* LOUPE   */ L"E 10 10 6 6 M 15 15 L 21 21 M 8 10 L 12 10 M 10 8 L 10 12",
  /* HALO    */ L"E 12 12 8 8 D 12 12 2",
  /* PTOOLS  */ L"D 12 12 3 M 12 3 L 12 6 M 12 18 L 12 21 M 3 12 L 6 12 M 18 12 L 21 12"
};

void drawIcon(Graphics& g, const wchar_t* spec, float x, float y, float size, Color c, float lw) {
  float k = size / 24.f;
  Pen pen(c, lw * k);
  pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
  pen.SetLineJoin(LineJoinRound);
  SolidBrush br(c);
  std::wistringstream in(spec);
  std::wstring tok;
  std::vector<PointF> poly;
  auto flush = [&](bool close) {
    if (poly.size() > 1) { if (close) poly.push_back(poly[0]); g.DrawLines(&pen, poly.data(), (INT)poly.size()); }
    poly.clear();
  };
  while (in >> tok) {
    wchar_t c0 = tok[0];
    float a = 0, b = 0, c2 = 0, d = 0;
    if (c0 == L'M') { flush(false); in >> a >> b; poly.push_back(PointF(x + a * k, y + b * k)); }
    else if (c0 == L'L') { in >> a >> b; poly.push_back(PointF(x + a * k, y + b * k)); }
    else if (c0 == L'Z') flush(true);
    else if (c0 == L'E') { flush(false); in >> a >> b >> c2 >> d; g.DrawEllipse(&pen, x + (a - c2) * k, y + (b - d) * k, 2 * c2 * k, 2 * d * k); }
    else if (c0 == L'R') { flush(false); in >> a >> b >> c2 >> d; g.DrawRectangle(&pen, x + a * k, y + b * k, c2 * k, d * k); }
    else if (c0 == L'D') { flush(false); in >> a >> b >> c2; g.FillEllipse(&br, x + (a - c2) * k, y + (b - c2) * k, 2 * c2 * k, 2 * c2 * k); }
  }
  flush(false);
}

/* ---------------- PNG ---------------- */
static bool pngClsid(CLSID* out) {
  UINT n = 0, size = 0;
  GetImageEncodersSize(&n, &size);
  if (!size) return false;
  std::vector<char> buf(size);
  ImageCodecInfo* info = (ImageCodecInfo*)buf.data();
  GetImageEncoders(n, size, info);
  for (UINT i = 0; i < n; i++) if (wcscmp(info[i].MimeType, L"image/png") == 0) { *out = info[i].Clsid; return true; }
  return false;
}
bool saveBitmapPng(Bitmap& b, const wchar_t* path) {
  CLSID c; if (!pngClsid(&c)) return false;
  return b.Save(path, &c, nullptr) == Ok;
}
// Re-renders all strokes onto a fully transparent bitmap (the interactive canvas has a faint
// alpha=1 background that must not leak into the exported image).
bool exportDrawingsPng(const wchar_t* path) {
  Bitmap bm(A.vw, A.vh, PixelFormat32bppARGB);
  Graphics g(&bm);
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  g.Clear(Color(0, 0, 0, 0));
  for (auto& s : A.doc.strokes) drawStroke(g, s, false, 1.f, 0);
  return saveBitmapPng(bm, path);
}
