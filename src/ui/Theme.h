// Tema: segue chiaro/scuro di Windows. Stessa palette teal dell'icona dell'app.
#pragma once
#include "ui/GdiPlus.h"

namespace aas::ui {

struct Palette {
  Gdiplus::Color bg, panel, pill, hover, border, text, sub, accent, onAccent;
};

Gdiplus::Color Rgb(int r, int g, int b, int a = 255);
Gdiplus::Color WithAlpha(Gdiplus::Color c, int alpha);

class Theme {
 public:
  Theme() { Refresh(); }
  void Refresh();   // rilegge l'impostazione di sistema
  const Palette& Colors() const { return palette_; }
  bool IsDark() const { return dark_; }

 private:
  Palette palette_;
  bool dark_ = true;
};

}  // namespace aas::ui
