#include "engine.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace sp {

static float segDist(float px, float py, const Pt& a, const Pt& b) {
  float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
  float t = l2 > 0 ? ((px - a.x) * dx + (py - a.y) * dy) / l2 : 0;
  t = std::min(1.f, std::max(0.f, t));
  return std::hypot(px - (a.x + t * dx), py - (a.y + t * dy));
}
static float dist(const Pt& a, const Pt& b) { return std::hypot(a.x - b.x, a.y - b.y); }

static Box nbox(const Stroke& s) {
  return {std::min(s.x0, s.x1), std::min(s.y0, s.y1), std::max(s.x0, s.x1), std::max(s.y0, s.y1)};
}

Box bboxOf(const Stroke& s) {
  if (isPointTool(s.t)) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (auto& p : s.pts) { x0 = std::min(x0, p.x); y0 = std::min(y0, p.y); x1 = std::max(x1, p.x); y1 = std::max(y1, p.y); }
    float pad = s.size / 2;
    return {x0 - pad, y0 - pad, x1 + pad, y1 + pad};
  }
  if (isShapeTool(s.t)) { Box b = nbox(s); float pad = s.size / 2 + (s.t == Tool::Arrow ? s.size * 3 : 0); return {b.x0 - pad, b.y0 - pad, b.x1 + pad, b.y1 + pad}; }
  if (s.t == Tool::Text) return {s.x, s.y, s.x + s.tw, s.y + s.th};
  return {s.x - s.size, s.y - s.size, s.x + s.size, s.y + s.size};
}

std::vector<std::vector<Pt>> polylines(const Stroke& s) {
  if (isPointTool(s.t)) return {s.pts};
  Box b = nbox(s); float w = b.x1 - b.x0, h = b.y1 - b.y0;
  auto P = [](float x, float y) { Pt p; p.x = x; p.y = y; return p; };
  switch (s.t) {
    case Tool::Line: case Tool::Arrow: return {{P(s.x0, s.y0), P(s.x1, s.y1)}};
    case Tool::Rect: return {{P(b.x0, b.y0), P(b.x1, b.y0), P(b.x1, b.y1), P(b.x0, b.y1), P(b.x0, b.y0)}};
    case Tool::Circle: {
      std::vector<Pt> a;
      for (int i = 0; i <= 40; i++) { float t = i / 40.f * 6.2831853f; a.push_back(P(b.x0 + w / 2 + std::cos(t) * w / 2, b.y0 + h / 2 + std::sin(t) * h / 2)); }
      return {a};
    }
    case Tool::Cross: return {{P(b.x0, b.y0), P(b.x1, b.y1)}, {P(b.x1, b.y0), P(b.x0, b.y1)}};
    case Tool::Check: return {{P(b.x0 + w * .08f, b.y0 + h * .55f), P(b.x0 + w * .38f, b.y0 + h * .88f), P(b.x0 + w * .94f, b.y0 + h * .12f)}};
    default: return {};
  }
}

bool hitStroke(const Stroke& s, float x, float y, float tol) {
  if (s.t == Tool::Eraser) return false;
  if (s.t == Tool::Text) { Box b = bboxOf(s); return x >= b.x0 - tol && x <= b.x1 + tol && y >= b.y0 - tol && y <= b.y1 + tol; }
  if (s.t == Tool::Marker) return std::hypot(x - s.x, y - s.y) <= s.size + tol;
  float lim = s.size / 2 + tol;
  for (auto& pl : polylines(s)) {
    if (pl.size() == 1) { if (std::hypot(x - pl[0].x, y - pl[0].y) <= lim) return true; continue; }
    for (size_t i = 1; i < pl.size(); i++) if (segDist(x, y, pl[i - 1], pl[i]) <= lim) return true;
  }
  return false;
}

void translateStroke(Stroke& s, float dx, float dy) {
  for (auto& p : s.pts) { p.x += dx; p.y += dy; }
  s.x0 += dx; s.x1 += dx; s.y0 += dy; s.y1 += dy; s.x += dx; s.y += dy;
}
void scaleStroke(Stroke& s, float ax, float ay, float sx, float sy) {
  for (auto& p : s.pts) { p.x = ax + (p.x - ax) * sx; p.y = ay + (p.y - ay) * sy; }
  s.x0 = ax + (s.x0 - ax) * sx; s.x1 = ax + (s.x1 - ax) * sx; s.y0 = ay + (s.y0 - ay) * sy; s.y1 = ay + (s.y1 - ay) * sy;
  s.x = ax + (s.x - ax) * sx; s.y = ay + (s.y - ay) * sy;
}

Pt Smoother::feed(const Pt& raw, int level) {
  if (!has) { reset(raw); return raw; }
  if (level <= 0) { f = raw; return raw; }
  float a = 1.f / (1.f + level * 0.4f);
  f.x += (raw.x - f.x) * a; f.y += (raw.y - f.y) * a;
  if (raw.p >= 0) f.p = f.p < 0 ? raw.p : f.p + (raw.p - f.p) * a; else f.p = -1;
  return f;
}

Recognized recognize(const std::vector<Pt>& pts) {
  Recognized r;
  if (pts.size() < 8) return r;
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, L = 0;
  for (size_t i = 0; i < pts.size(); i++) {
    x0 = std::min(x0, pts[i].x); y0 = std::min(y0, pts[i].y); x1 = std::max(x1, pts[i].x); y1 = std::max(y1, pts[i].y);
    if (i) L += dist(pts[i - 1], pts[i]);
  }
  float w = x1 - x0, h = y1 - y0;
  if (std::max(w, h) < 30) return r;
  const Pt& a = pts.front(); const Pt& b = pts.back();
  float chord = dist(a, b);
  if (chord > 40 && chord / L > 0.88f) {
    float maxDev = 0;
    for (auto& p : pts) maxDev = std::max(maxDev, segDist(p.x, p.y, a, b));
    if (maxDev < 0.07f * chord) {
      float ex = b.x, ey = b.y, deg = std::atan2(b.y - a.y, b.x - a.x) * 180.f / 3.14159265f;
      for (float snap : {0.f, 45.f, 90.f, 135.f, 180.f, -45.f, -90.f, -135.f, -180.f}) {
        if (std::fabs(deg - snap) < 5) { float rad = snap * 3.14159265f / 180.f; ex = a.x + std::cos(rad) * chord; ey = a.y + std::sin(rad) * chord; break; }
      }
      r.ok = true; r.t = Tool::Line; r.x0 = a.x; r.y0 = a.y; r.x1 = ex; r.y1 = ey; return r;
    }
    return r;
  }
  if (chord < 0.28f * L && L > 80 && w > 24 && h > 24) {
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, rx = w / 2, ry = h / 2, m = std::min(w, h);
    float es = 0, rs = 0;
    for (auto& p : pts) {
      es += std::fabs(std::hypot((p.x - cx) / rx, (p.y - cy) / ry) - 1);
      rs += std::min(std::min(p.x - x0, x1 - p.x), std::min(p.y - y0, y1 - p.y)) / m;
    }
    es /= pts.size(); rs /= pts.size();
    bool corners = true;
    for (auto c : {std::make_pair(x0, y0), std::make_pair(x1, y0), std::make_pair(x0, y1), std::make_pair(x1, y1)}) {
      bool any = false;
      for (auto& p : pts) if (std::hypot(p.x - c.first, p.y - c.second) < 0.34f * m) { any = true; break; }
      if (!any) { corners = false; break; }
    }
    if (corners && rs < 0.09f && rs < es) { r.ok = true; r.t = Tool::Rect; r.x0 = x0; r.y0 = y0; r.x1 = x1; r.y1 = y1; return r; }
    if (es < 0.15f) {
      r.ok = true; r.t = Tool::Circle;
      if (w / h > 0.86f && w / h < 1.16f) { float rad = (w + h) / 4; r.x0 = cx - rad; r.y0 = cy - rad; r.x1 = cx + rad; r.y1 = cy + rad; }
      else { r.x0 = x0; r.y0 = y0; r.x1 = x1; r.y1 = y1; }
      return r;
    }
  }
  return r;
}

/* ---------------- history ---------------- */
void Doc::apply(const Action& a, bool undoing) {
  switch (a.type) {
    case Action::Add:
      if (undoing) strokes.erase(strokes.begin() + a.index); else strokes.insert(strokes.begin() + a.index, a.stroke);
      break;
    case Action::Del:
      if (undoing) { for (int i = (int)a.items.size() - 1; i >= 0; i--) strokes.insert(strokes.begin() + a.items[i].first, a.items[i].second); }
      else for (auto& it : a.items) strokes.erase(strokes.begin() + it.first);
      break;
    case Action::Edit: strokes[a.index] = undoing ? a.before : a.after; break;
    case Action::Replace: strokes = undoing ? a.listBefore : a.listAfter; break;
  }
}
void Doc::add(const Stroke& s) {
  Action a; a.type = Action::Add; a.index = (int)strokes.size(); a.stroke = s;
  strokes.push_back(s); undo_.push_back(a); redo_.clear();
}
bool Doc::eraseAt(float x, float y, float tol, std::vector<std::pair<int, Stroke>>& acc) {
  bool any = false, hit = true;
  while (hit) {
    hit = false;
    for (int i = (int)strokes.size() - 1; i >= 0; i--) {
      if (hitStroke(strokes[i], x, y, tol)) { acc.push_back({i, strokes[i]}); strokes.erase(strokes.begin() + i); hit = any = true; break; }
    }
  }
  return any;
}
void Doc::commitDel(const std::vector<std::pair<int, Stroke>>& items) {
  if (items.empty()) return;
  Action a; a.type = Action::Del; a.items = items; undo_.push_back(a); redo_.clear();
}
void Doc::commitEdit(int idx, const Stroke& before) {
  if (idx < 0 || idx >= (int)strokes.size()) return;
  Action a; a.type = Action::Edit; a.index = idx; a.before = before; a.after = strokes[idx];
  undo_.push_back(a); redo_.clear();
}
void Doc::replaceAll(std::vector<Stroke> s) {
  if (strokes.empty() && s.empty()) return;
  Action a; a.type = Action::Replace; a.listBefore = strokes; a.listAfter = s;
  strokes = std::move(s); undo_.push_back(a); redo_.clear();
}
bool Doc::undo() { if (undo_.empty()) return false; Action a = undo_.back(); undo_.pop_back(); apply(a, true); redo_.push_back(a); return true; }
bool Doc::redo() { if (redo_.empty()) return false; Action a = redo_.back(); redo_.pop_back(); apply(a, false); undo_.push_back(a); return true; }
int Doc::nextMarker() const { int m = 0; for (auto& s : strokes) if (s.t == Tool::Marker) m = std::max(m, s.n); return m + 1; }

/* ---------------- serialization ---------------- */
static std::string hexOf(const std::wstring& w) {
  std::string o; char b[8];
  for (wchar_t c : w) { snprintf(b, sizeof b, "%04x", (unsigned)(c & 0xFFFF)); o += b; }
  return o;
}
static std::wstring unhex(const std::string& h) {
  std::wstring w;
  for (size_t i = 0; i + 4 <= h.size(); i += 4) w.push_back((wchar_t)strtoul(h.substr(i, 4).c_str(), nullptr, 16));
  return w;
}
std::string serialize(const std::vector<Stroke>& v, int w, int h) {
  std::ostringstream o; o << "SPEN 1 " << w << " " << h << " " << v.size() << "\n";
  char b[160];
  for (auto& s : v) {
    snprintf(b, sizeof b, "%d %u %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d %.3f %.3f %zu", (int)s.t, s.color, s.size, s.alpha, s.x0, s.y0, s.x1, s.y1, s.x, s.y, s.n, s.tw, s.th, s.pts.size());
    o << b;
    for (auto& p : s.pts) { snprintf(b, sizeof b, " %.2f %.2f %.3f", p.x, p.y, p.p); o << b; }
    o << " " << (s.txt.empty() ? std::string("-") : hexOf(s.txt)) << "\n";
  }
  return o.str();
}
bool deserialize(const std::string& data, std::vector<Stroke>& out, int& w, int& h) {
  std::istringstream in(data); std::string magic; int ver = 0; size_t n = 0;
  if (!(in >> magic >> ver >> w >> h >> n) || magic != "SPEN" || ver != 1 || n > 10000000) return false;
  out.clear();
  for (size_t i = 0; i < n; i++) {
    Stroke s; int t = 0; size_t np = 0;
    if (!(in >> t >> s.color >> s.size >> s.alpha >> s.x0 >> s.y0 >> s.x1 >> s.y1 >> s.x >> s.y >> s.n >> s.tw >> s.th >> np)) return false;
    if (t < 0 || t > (int)Tool::Marker || np > 10000000) return false;
    s.t = (Tool)t; s.pts.resize(np);
    for (size_t k = 0; k < np; k++) if (!(in >> s.pts[k].x >> s.pts[k].y >> s.pts[k].p)) return false;
    std::string hx; if (!(in >> hx)) return false;
    if (hx != "-") s.txt = unhex(hx);
    out.push_back(std::move(s));
  }
  return true;
}

}  // namespace sp
