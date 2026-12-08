// Gerarchia dei widget (Template Method): ogni controllo sa disegnarsi e dice che valore
// passare al comando quando viene premuto. Non conosce ne' la finestra ne' la logica.
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "ui/AppState.h"
#include "ui/GdiPlus.h"
#include "ui/Theme.h"

namespace aas::ui {

struct DrawContext {
  Gdiplus::Graphics& g;
  const Palette& pal;
  bool dark;
  const AppState& state;
};

using TextFn = std::function<String(const AppState&)>;
using BoolFn = std::function<bool(const AppState&)>;
using IntFn = std::function<int(const AppState&)>;

class Widget {
 public:
  Widget(int id, Gdiplus::RectF bounds) : id_(id), bounds_(bounds) {}
  virtual ~Widget() = default;

  virtual void Draw(const DrawContext& c) = 0;
  virtual bool IsEnabled(const AppState&) const { return true; }
  virtual bool Draggable() const { return false; }               // gli slider trascinano
  virtual float ArgAt(float x) const { return x; }               // valore passato al comando (es. indice, valore)

  int Id() const { return id_; }
  const Gdiplus::RectF& Bounds() const { return bounds_; }
  bool Contains(float x, float y) const { return x >= bounds_.X && x < bounds_.X + bounds_.Width && y >= bounds_.Y && y < bounds_.Y + bounds_.Height; }

  bool hot = false;
  bool pressed = false;

 protected:
  int id_;
  Gdiplus::RectF bounds_;
};

class PowerButton final : public Widget {
 public:
  using Widget::Widget;
  void Draw(const DrawContext& c) override;
  bool IsEnabled(const AppState& s) const override { return s.settings.IsValid(); }
};

class WindowButton final : public Widget {   // minimizza / chiudi
 public:
  WindowButton(int id, Gdiplus::RectF b, bool close) : Widget(id, b), close_(close) {}
  void Draw(const DrawContext& c) override;

 private:
  bool close_;
};

class Pill final : public Widget {   // menu a tendina a pillola
 public:
  Pill(int id, Gdiplus::RectF b, TextFn text, String placeholder, BoolFn enabled = nullptr)
      : Widget(id, b), text_(std::move(text)), placeholder_(std::move(placeholder)), enabled_(std::move(enabled)) {}
  void Draw(const DrawContext& c) override;
  bool IsEnabled(const AppState& s) const override { return !enabled_ || enabled_(s); }

 private:
  TextFn text_;
  String placeholder_;
  BoolFn enabled_;
};

class Toggle final : public Widget {
 public:
  Toggle(int id, Gdiplus::RectF b, BoolFn value, BoolFn enabled = nullptr) : Widget(id, b), value_(std::move(value)), enabled_(std::move(enabled)) {}
  void Draw(const DrawContext& c) override;
  bool IsEnabled(const AppState& s) const override { return !enabled_ || enabled_(s); }

 private:
  BoolFn value_, enabled_;
};

class Segmented final : public Widget {
 public:
  Segmented(int id, Gdiplus::RectF b, IntFn selected, std::vector<String> labels) : Widget(id, b), selected_(std::move(selected)), labels_(std::move(labels)) {}
  void Draw(const DrawContext& c) override;
  float ArgAt(float x) const override;   // indice del segmento

 private:
  IntFn selected_;
  std::vector<String> labels_;
};

class Slider final : public Widget {
 public:
  Slider(int id, Gdiplus::RectF b, int min, int max, IntFn value) : Widget(id, b), min_(min), max_(max), value_(std::move(value)) {}
  void Draw(const DrawContext& c) override;
  bool Draggable() const override { return true; }
  float ArgAt(float x) const override;   // valore intero nell'intervallo

 private:
  int min_, max_;
  IntFn value_;
};

class TabButton final : public Widget {   // scheda di una cuffia wireless
 public:
  TabButton(int id, Gdiplus::RectF b, int index) : Widget(id, b), index_(index) {}
  void Draw(const DrawContext& c) override;
  float ArgAt(float) const override { return static_cast<float>(index_); }

 private:
  int index_;
};

class PushButton final : public Widget {
 public:
  PushButton(int id, Gdiplus::RectF b, String label) : Widget(id, b), label_(std::move(label)) {}
  void Draw(const DrawContext& c) override;

 private:
  String label_;
};

}  // namespace aas::ui
