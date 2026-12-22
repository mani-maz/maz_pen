#include "../src/engine.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace sp;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static int fails = 0;
static float rnd() { return (float)rand() / RAND_MAX - 0.5f; }
static Stroke rectS(float a, float b, float c, float d) { Stroke s; s.t = Tool::Rect; s.x0 = a; s.y0 = b; s.x1 = c; s.y1 = d; return s; }
int main() {
  srand(7);
  { // history
    Doc d; d.add(rectS(0, 0, 10, 10)); d.add(rectS(20, 20, 30, 30)); d.add(rectS(40, 40, 50, 50));
    CHECK(d.strokes.size() == 3 && d.canUndo() && !d.canRedo());
    d.undo(); CHECK(d.strokes.size() == 2); d.redo(); CHECK(d.strokes.size() == 3);
    std::vector<std::pair<int, Stroke>> acc;
    CHECK(d.eraseAt(20, 20, 3, acc)); CHECK(acc.size() == 1 && d.strokes.size() == 2);
    d.commitDel(acc); d.undo(); CHECK(d.strokes.size() == 3 && d.strokes[1].x0 == 20);   // restored in place
    d.redo(); CHECK(d.strokes.size() == 2);
    d.clearAll(); CHECK(d.strokes.empty()); d.undo(); CHECK(d.strokes.size() == 2);
    Stroke before = d.strokes[0]; d.strokes[0].x0 = 5; d.commitEdit(0, before); d.undo(); CHECK(d.strokes[0].x0 == 0); d.redo(); CHECK(d.strokes[0].x0 == 5);
    d.add(rectS(1, 1, 2, 2)); CHECK(!d.canRedo());
    // multi-delete undo ordering
    Doc e; for (int i = 0; i < 5; i++) e.add(rectS(i * 100, 0, i * 100 + 10, 10));
    std::vector<std::pair<int, Stroke>> a2; e.eraseAt(0, 0, 3, a2); e.eraseAt(400, 0, 3, a2); e.eraseAt(200, 0, 3, a2);
    CHECK(e.strokes.size() == 2); e.commitDel(a2); e.undo();
    CHECK(e.strokes.size() == 5); for (int i = 0; i < 5; i++) CHECK(e.strokes[i].x0 == i * 100);
  }
  { // hit-test
    Stroke r = rectS(100, 100, 200, 200);
    CHECK(hitStroke(r, 100, 150, 4)); CHECK(hitStroke(r, 150, 200, 4)); CHECK(!hitStroke(r, 150, 150, 4)); CHECK(!hitStroke(r, 300, 300, 4));
    Stroke c; c.t = Tool::Circle; c.x0 = 0; c.y0 = 0; c.x1 = 100; c.y1 = 100;
    CHECK(hitStroke(c, 100, 50, 4)); CHECK(!hitStroke(c, 50, 50, 4));
    Stroke m; m.t = Tool::Marker; m.x = 10; m.y = 10; m.size = 16; CHECK(hitStroke(m, 20, 10, 2)); CHECK(!hitStroke(m, 60, 10, 2));
    Stroke sc = rectS(0, 0, 10, 10); scaleStroke(sc, 0, 0, 2, 3); CHECK(sc.x1 == 20 && sc.y1 == 30);
    translateStroke(sc, 5, 5); CHECK(sc.x0 == 5 && sc.y1 == 35);
  }
  { // recognition
    std::vector<Pt> circ; for (int i = 0; i <= 40; i++) { Pt p; float t = i / 40.f * 6.5f; p.x = 500 + std::cos(t) * 60 + rnd() * 3; p.y = 650 + std::sin(t) * 60 + rnd() * 3; circ.push_back(p); }
    auto rc = recognize(circ); CHECK(rc.ok && rc.t == Tool::Circle);
    std::vector<Pt> ln; for (int i = 0; i <= 30; i++) { Pt p; p.x = 100 + i * 6; p.y = 100 + i * 3 + rnd() * 2; ln.push_back(p); }
    auto rl = recognize(ln); CHECK(rl.ok && rl.t == Tool::Line);
    std::vector<Pt> rt; auto add = [&](float x, float y) { Pt p; p.x = x; p.y = y; rt.push_back(p); };
    for (int i = 0; i <= 20; i++) add(100 + i * 10, 100); for (int i = 0; i <= 15; i++) add(300, 100 + i * 10);
    for (int i = 0; i <= 20; i++) add(300 - i * 10, 250); for (int i = 0; i <= 15; i++) add(100, 250 - i * 10);
    auto rr = recognize(rt); CHECK(rr.ok && rr.t == Tool::Rect);
    std::vector<Pt> wave; for (int i = 0; i < 60; i++) { Pt p; p.x = 100 + i * 5; p.y = 300 + std::sin(i / 4.f) * 40; wave.push_back(p); }
    CHECK(!recognize(wave).ok);
    std::vector<Pt> h; { Pt p; p.x = 1; p.y = 1; h.push_back(p); } CHECK(!recognize(h).ok);
    std::vector<Pt> h2; for (int i = 0; i <= 15; i++) { Pt p; p.x = 100 + i * 8; p.y = 100 + (i * 8 * 0.0f); h2.push_back(p); }
    auto r45 = recognize(h2); CHECK(r45.ok && std::fabs(r45.y1 - 100) < 0.01f);
  }
  { // smoothing reduces jitter, converges to the straight path
    auto rms = [&](int level) {
      Smoother sm; double acc = 0; int n = 0;
      for (int i = 0; i < 80; i++) { Pt r; r.x = 200 + i * 6; r.y = 300 + rnd() * 10; Pt o = sm.feed(r, level); if (i > 3) { acc += (o.y - 300) * (o.y - 300); n++; } }
      return std::sqrt(acc / n);
    };
    srand(3); double a = rms(0); srand(3); double b = rms(4); srand(3); double c = rms(10);
    printf("jitter rms: level0=%.2f level4=%.2f level10=%.2f\n", a, b, c);
    CHECK(b < a * 0.7); CHECK(c < b);
    Smoother s2; Pt p; p.x = 10; p.y = 10; p.p = 0.2f; s2.reset(p); Pt q; q.x = 50; q.y = 50; q.p = 0.8f; Pt o = s2.feed(q, 4);
    CHECK(o.x > 10 && o.x < 50 && o.p > 0.2f && o.p < 0.8f);
  }
  { // serialization round-trip
    std::vector<Stroke> v; Stroke p; p.t = Tool::Pen; p.color = 0xFF00C7BEu; p.size = 6.5f; for (int i = 0; i < 5; i++) { Pt q; q.x = i * 3.5f; q.y = i * 1.25f; q.p = i % 2 ? 0.5f : -1; p.pts.push_back(q); }
    Stroke t; t.t = Tool::Text; t.x = 12; t.y = 34; t.size = 28; t.txt = L"سلام Hello"; t.tw = 100; t.th = 40;
    Stroke m; m.t = Tool::Marker; m.n = 3; m.x = 5; m.y = 6; m.size = 16;
    v = {p, rectS(1, 2, 3, 4), t, m};
    std::string s = serialize(v, 1920, 1080); std::vector<Stroke> o; int w = 0, h = 0;
    CHECK(deserialize(s, o, w, h)); CHECK(w == 1920 && h == 1080 && o.size() == 4);
    CHECK(o[0].pts.size() == 5 && std::fabs(o[0].pts[3].x - 10.5f) < 0.01f && o[0].color == 0xFF00C7BEu && o[0].pts[1].p > 0.49f && o[0].pts[0].p < 0);
    CHECK(o[2].txt == L"سلام Hello" && o[3].n == 3 && o[1].x1 == 3);
    CHECK(!deserialize("garbage", o, w, h)); CHECK(!deserialize("SPEN 1 10 10 5\n1 2 3", o, w, h));
    Doc d; d.add(m); d.add(m); CHECK(d.nextMarker() == 4);
  }
  printf(fails ? "\n%d FAILED\n" : "\nALL ENGINE TESTS PASSED\n", fails);
  return fails ? 1 : 0;
}
