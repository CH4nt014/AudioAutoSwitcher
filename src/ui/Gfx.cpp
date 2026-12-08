#include "ui/Gfx.h"

using namespace Gdiplus;

namespace aas::ui::gfx {

void RoundedPath(GraphicsPath& p, float x, float y, float w, float h, float r) {
  const float d = r * 2;
  p.AddArc(x, y, d, d, 180, 90);
  p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
  p.AddArc(x, y + h - d, d, d, 90, 90);
  p.CloseFigure();
}

void FillRounded(Graphics& g, Color fill, const RectF& r, float radius, const Color* border, float borderWidth) {
  GraphicsPath p;
  RoundedPath(p, r.X, r.Y, r.Width, r.Height, radius);
  SolidBrush b(fill);
  g.FillPath(&b, &p);
  if (border) { Pen pen(*border, borderWidth); g.DrawPath(&pen, &p); }
}

void DrawLabel(Graphics& g, const String& text, const RectF& r, const TextOpts& o) {
  FontFamily family(L"Segoe UI");
  Font font(&family, o.size, o.bold ? FontStyleBold : FontStyleRegular, UnitPixel);
  StringFormat sf;
  sf.SetAlignment(o.align == Align::Left ? StringAlignmentNear : o.align == Align::Center ? StringAlignmentCenter : StringAlignmentFar);
  sf.SetLineAlignment(o.wrap ? StringAlignmentNear : StringAlignmentCenter);
  if (!o.wrap) sf.SetFormatFlags(StringFormatFlagsNoWrap);
  sf.SetTrimming(o.ellipsis ? StringTrimmingEllipsisCharacter : StringTrimmingNone);
  SolidBrush brush(o.color);
  g.DrawString(text.c_str(), -1, &font, r, &sf, &brush);
}

void IconSpeaker(Graphics& g, float cx, float cy, Color c) {
  Pen p(c, 2.2f);
  GraphicsPath box;
  RoundedPath(box, cx - 10, cy - 14, 20, 28, 4);
  g.DrawPath(&p, &box);
  g.DrawEllipse(&p, cx - 2.5f, cy - 9.f, 5.f, 5.f);
  g.DrawEllipse(&p, cx - 5.5f, cy + 1.f, 11.f, 11.f);
  SolidBrush b(c);
  g.FillEllipse(&b, cx - 1.5f, cy + 5.f, 3.f, 3.f);
}

void IconHeadset(Graphics& g, float cx, float cy, Color c) {
  Pen p(c, 2.4f);
  p.SetStartCap(LineCapRound);
  p.SetEndCap(LineCapRound);
  g.DrawArc(&p, cx - 12.f, cy - 15.f, 24.f, 24.f, 180.f, 180.f);
  SolidBrush b(c);
  GraphicsPath left, right;
  RoundedPath(left, cx - 15, cy - 3, 7, 13, 3);
  RoundedPath(right, cx + 8, cy - 3, 7, 13, 3);
  g.FillPath(&b, &left);
  g.FillPath(&b, &right);
}

}  // namespace aas::ui::gfx
