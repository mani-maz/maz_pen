// Platform-independent drawing engine: stroke model, geometry, smoothing,
// shape recognition, undo/redo history and (de)serialization.
// No Windows headers here so it can be unit-tested anywhere.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace sp {

struct Pt { float x = 0, y = 0, p = -1.f; };   // p < 0 : no pressure info

enum class Tool : uint8_t { Pen, Hl, Eraser, Line, Arrow, Circle, Rect, Cross, Check, Text, Marker };
inline bool isPointTool(Tool t) { return t == Tool::Pen || t == Tool::Hl || t == Tool::Eraser; }
inline bool isShapeTool(Tool t) { return t >= Tool::Line && t <= Tool::Check; }

struct Stroke {
  Tool t = Tool::Pen;
  uint32_t color = 0xFFFF3B30u;     // ARGB
  float size = 4;                   // line width / font size / marker radius
  float alpha = 1;                  // extra alpha multiplier (e.g. snapped highlighter)
  std::vector<Pt> pts;              // point tools
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // shapes: box corners / line endpoints
  float x = 0, y = 0;               // text / marker anchor
  std::wstring txt;                 // text
  int n = 0;                        // marker number
  float tw = 0, th = 0;             // text extent (filled in by the renderer)
};

struct Box { float x0, y0, x1, y1; };

Box bboxOf(const Stroke&);
std::vector<std::vector<Pt>> polylines(const Stroke&);
bool hitStroke(const Stroke&, float x, float y, float tol);
void translateStroke(Stroke&, float dx, float dy);
void scaleStroke(Stroke&, float ax, float ay, float sx, float sy);

struct Recognized { bool ok = false; Tool t = Tool::Line; float x0 = 0, y0 = 0, x1 = 0, y1 = 0; };
Recognized recognize(const std::vector<Pt>& pts);

// Exponential smoothing that reduces hand tremor. level 0 = off, 10 = strongest.
struct Smoother {
  Pt f; bool has = false;
  void reset(const Pt& p) { f = p; has = true; }
  Pt feed(const Pt& raw, int level);
};

struct Action {
  enum Type { Add, Del, Edit, Replace } type = Add;
  int index = 0; Stroke stroke;                       // Add
  std::vector<std::pair<int, Stroke>> items;          // Del (in removal order)
  Stroke before, after;                               // Edit
  std::vector<Stroke> listBefore, listAfter;          // Replace
};

class Doc {
 public:
  std::vector<Stroke> strokes;
  void add(const Stroke& s);
  // Removes strokes under (x,y), appending them to acc. Caller finishes with commitDel().
  bool eraseAt(float x, float y, float tol, std::vector<std::pair<int, Stroke>>& acc);
  void commitDel(const std::vector<std::pair<int, Stroke>>& items);
  void commitEdit(int idx, const Stroke& before);
  void replaceAll(std::vector<Stroke> s);   // undoable
  void clearAll() { replaceAll({}); }
  bool undo();
  bool redo();
  bool canUndo() const { return !undo_.empty(); }
  bool canRedo() const { return !redo_.empty(); }
  int nextMarker() const;
 private:
  void apply(const Action&, bool undoing);
  std::vector<Action> undo_, redo_;
};

std::string serialize(const std::vector<Stroke>& s, int w, int h);
bool deserialize(const std::string& data, std::vector<Stroke>& out, int& w, int& h);

}  // namespace sp
