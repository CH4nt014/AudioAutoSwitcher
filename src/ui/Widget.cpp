#include "ui/Widget.h"

#include <cmath>

#include "core/Text.h"
#include "ui/Gfx.h"

using namespace Gdiplus;
using aas::ui::gfx::Align;
using aas::ui::gfx::DrawLabel;
using aas::ui::gfx::FillRounded;

namespace aas::ui {

void PowerButton::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const bool on = c.state.engineRunning, en = IsEnabled(c.state);
  const float cx = bounds_.X + bounds_.Width / 2, cy = bounds_.Y + bounds_.Height / 2, r = pressed ? 62.f : 64.f;
  const Color accent = on ? P.accent : P.sub;
  if (on) {   // alone che pulsa
    const float phase = static_cast<float>((std::sin(GetTickCount() / 450.0) + 1) / 2);
    for (int i = 0; i < 10; i++) {
      SolidBrush b(WithAlpha(P.accent, static_cast<int>(((c.dark ? 20 : 26) - i * 1.8) * (0.55 + 0.45 * phase))));
      const float rr = r + 3 + i * 3 + phase * 4;
      g.FillEllipse(&b, cx - rr, cy - rr, rr * 2, rr * 2);
    }
  }
  SolidBrush face(hot && en ? P.hover : P.pill);
  g.FillEllipse(&face, cx - r, cy - r, r * 2, r * 2);
  Pen ring(en ? (hot && !on ? P.text : accent) : WithAlpha(P.sub, 90), 4);
  g.DrawEllipse(&ring, cx - r + 2, cy - r + 2, (r - 2) * 2, (r - 2) * 2);
  Pen icon(en ? (on ? P.accent : (hot ? P.text : P.sub)) : WithAlpha(P.sub, 90), 5);
  icon.SetStartCap(LineCapRound);
  icon.SetEndCap(LineCapRound);
  g.DrawArc(&icon, cx - 22, cy - 22, 44.f, 44.f, -55.f, 290.f);
  g.DrawLine(&icon, cx, cy - 28, cx, cy - 4);
}

void WindowButton::Draw(const DrawContext& c) {
  auto& g = c.g;
  if (hot) { SolidBrush h(close_ ? Rgb(196, 43, 28) : c.pal.hover); g.FillRectangle(&h, bounds_); }
  Pen p(hot && close_ ? Rgb(255, 255, 255) : c.pal.sub, 1.4f);
  const float cx = bounds_.X + bounds_.Width / 2, cy = bounds_.Y + bounds_.Height / 2;
  if (!close_) g.DrawLine(&p, cx - 5, cy, cx + 5, cy);
  else { g.DrawLine(&p, cx - 5, cy - 5, cx + 5, cy + 5); g.DrawLine(&p, cx + 5, cy - 5, cx - 5, cy + 5); }
}

void Pill::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const bool en = IsEnabled(c.state);
  const Color border = hot && en ? P.accent : P.border;
  FillRounded(g, hot && en ? P.hover : P.pill, bounds_, 10, &border);
  const String shown = text_(c.state);
  const bool empty = shown.empty();
  DrawLabel(g, empty ? placeholder_ : shown, RectF(bounds_.X + 14, bounds_.Y, bounds_.Width - 44, bounds_.Height),
            {13.5f, false, empty ? WithAlpha(P.sub, en ? 255 : 110) : (en ? P.text : WithAlpha(P.sub, 110)), Align::Left, true});
  Pen p(en ? P.sub : WithAlpha(P.sub, 90), 1.6f);
  const float cx = bounds_.X + bounds_.Width - 20, cy = bounds_.Y + bounds_.Height / 2;
  g.DrawLine(&p, cx - 4, cy - 2, cx, cy + 2);
  g.DrawLine(&p, cx, cy + 2, cx + 4, cy - 2);
}

void Toggle::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const bool on = value_(c.state), en = IsEnabled(c.state);
  Color track = on ? P.accent : P.pill, border = on ? P.accent : P.sub;
  if (!en) { track = WithAlpha(track, 110); border = WithAlpha(border, 110); }
  FillRounded(g, track, bounds_, 12, &border);
  SolidBrush knob(on ? P.onAccent : P.sub);
  g.FillEllipse(&knob, on ? bounds_.X + bounds_.Width - 20 : bounds_.X + 4, bounds_.Y + 4, 16.f, 16.f);
}

void Segmented::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const Color border = P.border;
  FillRounded(g, P.pill, bounds_, 10, &border);
  const float seg = bounds_.Width / labels_.size();
  const int sel = selected_(c.state);
  FillRounded(g, P.accent, RectF(bounds_.X + 3 + sel * seg, bounds_.Y + 3, seg - 6, bounds_.Height - 6), 8);
  for (size_t i = 0; i < labels_.size(); i++)
    DrawLabel(g, labels_[i], RectF(bounds_.X + i * seg, bounds_.Y, seg, bounds_.Height), {13, true, static_cast<int>(i) == sel ? P.onAccent : P.sub, Align::Center});
}

float Segmented::ArgAt(float x) const {
  const int i = static_cast<int>((x - bounds_.X) / (bounds_.Width / labels_.size()));
  return static_cast<float>(std::clamp(i, 0, static_cast<int>(labels_.size()) - 1));
}

void Slider::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const float t = static_cast<float>(value_(c.state) - min_) / (max_ - min_);
  const float x0 = bounds_.X + 9, x1 = bounds_.X + bounds_.Width - 9, cy = bounds_.Y + bounds_.Height / 2, tx = x0 + t * (x1 - x0);
  FillRounded(g, P.pill, RectF(x0, cy - 2.5f, x1 - x0, 5), 2.5f);
  FillRounded(g, P.accent, RectF(x0, cy - 2.5f, tx - x0, 5), 2.5f);
  if (hot || pressed) { SolidBrush halo(WithAlpha(P.accent, 40)); g.FillEllipse(&halo, tx - 13, cy - 13, 26.f, 26.f); }
  SolidBrush knob(c.dark ? Rgb(255, 255, 255) : P.panel);
  Pen rim(P.accent, 2.5f);
  g.FillEllipse(&knob, tx - 8, cy - 8, 16.f, 16.f);
  g.DrawEllipse(&rim, tx - 8, cy - 8, 16.f, 16.f);
}

float Slider::ArgAt(float x) const {
  const float t = std::clamp((x - (bounds_.X + 9)) / (bounds_.Width - 18), 0.f, 1.f);
  return static_cast<float>(min_ + static_cast<int>(t * (max_ - min_) + .5f));
}

void TabButton::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const bool sel = c.state.selectedProfile == index_, connected = c.state.engineRunning && ((c.state.status.connectedMask >> index_) & 1);
  const String& out = c.state.settings.profiles[index_].out;
  const Color border = (sel || hot) ? P.accent : P.border;
  FillRounded(g, sel ? P.accent : (hot ? P.hover : P.pill), bounds_, 10, &border);
  if (connected) { SolidBrush dot(sel ? P.onAccent : P.accent); g.FillEllipse(&dot, bounds_.X + 12, bounds_.Y + bounds_.Height / 2 - 4, 8.f, 8.f); }   // puntino = collegata ora
  DrawLabel(g, out.empty() ? String(L"+ Aggiungi cuffie") : ShortName(out), RectF(bounds_.X + (connected ? 26 : 12), bounds_.Y, bounds_.Width - (connected ? 38 : 24), bounds_.Height),
            {13, sel, sel ? P.onAccent : (out.empty() ? P.sub : P.text), connected ? Align::Left : Align::Center, true});
}

void PushButton::Draw(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal;
  const Color border = hot ? P.accent : P.border;
  FillRounded(g, (pressed || hot) ? P.hover : P.pill, bounds_, 19, &border);
  DrawLabel(g, label_, RectF(bounds_.X + 12, bounds_.Y, bounds_.Width - 24, bounds_.Height), {13, true, hot ? P.accent : P.text, Align::Center, true});
}

}  // namespace aas::ui
