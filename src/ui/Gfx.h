// Primitive di disegno condivise da finestra, widget e notifica.
#pragma once
#include "core/Model.h"
#include "ui/GdiPlus.h"

namespace aas::ui::gfx {

enum class Align { Left, Center, Right };

struct TextOpts {
  float size = 14;
  bool bold = false;
  Gdiplus::Color color;
  Align align = Align::Left;
  bool ellipsis = false;
  bool wrap = false;
};

void RoundedPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r);
void FillRounded(Gdiplus::Graphics& g, Gdiplus::Color fill, const Gdiplus::RectF& r, float radius, const Gdiplus::Color* border = nullptr, float borderWidth = 1);
void DrawLabel(Gdiplus::Graphics& g, const String& text, const Gdiplus::RectF& r, const TextOpts& o);
void IconSpeaker(Gdiplus::Graphics& g, float cx, float cy, Gdiplus::Color c);   // cassa da scrivania
void IconHeadset(Gdiplus::Graphics& g, float cx, float cy, Gdiplus::Color c);   // cuffie

}  // namespace aas::ui::gfx
