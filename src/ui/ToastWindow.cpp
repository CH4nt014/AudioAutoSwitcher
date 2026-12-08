#include "ui/ToastWindow.h"

#include <algorithm>

#include "core/Text.h"
#include "ui/Gfx.h"

using namespace Gdiplus;
using aas::ui::gfx::Align;
using aas::ui::gfx::DrawLabel;
using aas::ui::gfx::FillRounded;

namespace aas::ui {

namespace {
constexpr float kWidth = 420, kMargin = 14;                       // larghezza carta e margine per l'ombra
constexpr DWORD kFadeIn = 220, kHold = 4800, kFadeOut = 350;      // ms
const wchar_t* kClass = L"AstroToastWnd";
}  // namespace

ToastWindow::~ToastWindow() {
  if (hwnd_) DestroyWindow(hwnd_);
  if (bitmap_) DeleteObject(bitmap_);
}

LRESULT CALLBACK ToastWindow::Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  auto* self = reinterpret_cast<ToastWindow*>(GetWindowLongPtrW(h, GWLP_USERDATA));
  if (m == WM_NCCREATE) { SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams)); return TRUE; }
  if (self && m == WM_TIMER) { self->OnTimer(); return 0; }
  if (self && m == WM_LBUTTONDOWN) {   // un click la chiude
    const DWORD now = GetTickCount();
    if (now - self->start_ < kFadeIn + kHold) self->start_ = now - (kFadeIn + kHold);
    return 0;
  }
  if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
  return DefWindowProcW(h, m, w, l);
}

void ToastWindow::EnsureWindow() {
  if (hwnd_) return;
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof wc;
  wc.lpfnWndProc = &ToastWindow::Proc;
  wc.hInstance = instance_;
  wc.lpszClassName = kClass;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  RegisterClassExW(&wc);   // se esiste gia' fallisce senza conseguenze
  hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance_, this);
}

void ToastWindow::Show(const SwitchEvent& event, double scale) {
  event_ = event;
  scale_ = scale;
  EnsureWindow();
  Render(scale);

  RECT wa;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
  x_ = wa.right - width_ - static_cast<int>((16 - kMargin) * scale);
  y_ = wa.bottom - height_ - static_cast<int>((16 - kMargin) * scale);

  const bool visible = IsWindowVisible(hwnd_);   // se e' gia' visibile aggiorna il contenuto senza ripartire dall'invisibile
  start_ = GetTickCount() - (visible ? kFadeIn : 0);
  Blit(visible ? 1.f : 0.f, visible ? 0.f : 18.f);
  ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
  SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  SetTimer(hwnd_, 1, 16, nullptr);
}

void ToastWindow::OnTimer() {
  const DWORD t = GetTickCount() - start_;
  float alpha = 1, offset = 0;
  if (t < kFadeIn) { float k = t / static_cast<float>(kFadeIn); k = 1 - (1 - k) * (1 - k) * (1 - k); alpha = k; offset = (1 - k) * 18; }   // entra dal basso
  else if (t >= kFadeIn + kHold) {
    if (t >= kFadeIn + kHold + kFadeOut) { KillTimer(hwnd_, 1); ShowWindow(hwnd_, SW_HIDE); return; }
    alpha = 1 - (t - kFadeIn - kHold) / static_cast<float>(kFadeOut);
  }
  Blit(alpha, offset);
}

void ToastWindow::Blit(float alpha, float offsetY) {
  HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
  HGDIOBJ old = SelectObject(mem, bitmap_);
  POINT pos{x_, y_ + static_cast<int>(offsetY * scale_)}, src{0, 0};
  SIZE size{width_, height_};
  BLENDFUNCTION bf{AC_SRC_OVER, 0, static_cast<BYTE>(std::clamp(alpha, 0.f, 1.f) * 255), AC_SRC_ALPHA};
  UpdateLayeredWindow(hwnd_, screen, &pos, &size, mem, &src, 0, &bf, ULW_ALPHA);
  SelectObject(mem, old);
  DeleteDC(mem);
  ReleaseDC(nullptr, screen);
}

void ToastWindow::Render(double scale) {
  const Palette& P = theme_.Colors();
  const bool micRow = !event_.newMic.empty();
  const float W = kWidth, H = micRow ? 138.f : 110.f, M = kMargin;
  width_ = static_cast<int>((W + 2 * M) * scale);
  height_ = static_cast<int>((H + 2 * M) * scale);

  if (bitmap_) DeleteObject(bitmap_);
  BITMAPINFO bi{};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = width_;
  bi.bmiHeader.biHeight = -height_;   // top-down
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  HDC screen = GetDC(nullptr);
  bitmap_ = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits_, nullptr, 0);
  ReleaseDC(nullptr, screen);
  memset(bits_, 0, static_cast<size_t>(width_) * height_ * 4);

  Bitmap surface(width_, height_, width_ * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits_));
  Graphics g(&surface);
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  g.ScaleTransform(static_cast<REAL>(scale), static_cast<REAL>(scale));

  for (int i = 10; i >= 1; i--) {   // ombra morbida
    GraphicsPath shadow;
    gfx::RoundedPath(shadow, M - i * 1.2f, M - i * 1.2f + 4, W + i * 2.4f, H + i * 2.4f, 14.f + i);
    SolidBrush b(Color(6, 0, 0, 0));
    g.FillPath(&b, &shadow);
  }
  const Color border = WithAlpha(P.accent, 150);
  FillRounded(g, P.panel, RectF(M, M, W, H), 14, &border);

  if (logo_) { g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.DrawImage(logo_, RectF(M + 16, M + 12, 22, 22)); }
  DrawLabel(g, L"Cambio audio", RectF(M + 46, M + 11, 220, 24), {13.5f, true, P.text});

  const float y0 = M + 46, xl = M + 16, xr = M + W / 2 + 22, cy = y0 + 22, ax = M + W / 2 - 4;

  SolidBrush oldBadge(P.hover);   // prima
  g.FillEllipse(&oldBadge, xl, y0, 44.f, 44.f);
  (event_.oldIsHeadset ? gfx::IconHeadset : gfx::IconSpeaker)(g, xl + 22, y0 + 22 + (event_.oldIsHeadset ? 1.f : 0.f), P.sub);
  DrawLabel(g, L"PRIMA", RectF(xl + 54, y0 + 1, 110, 14), {10, true, P.sub});
  DrawLabel(g, event_.oldOutput.empty() ? String(L"—") : ShortName(event_.oldOutput), RectF(xl + 54, y0 + 16, 112, 34), {12.5f, false, P.sub, Align::Left, true, true});

  Pen arrow(P.accent, 2.6f);
  arrow.SetStartCap(LineCapRound);
  arrow.SetEndCap(LineCapRound);
  g.DrawLine(&arrow, ax - 10, cy, ax + 10, cy);
  g.DrawLine(&arrow, ax + 10, cy, ax + 4, cy - 6);
  g.DrawLine(&arrow, ax + 10, cy, ax + 4, cy + 6);

  for (int i = 2; i >= 1; i--) {   // ora
    SolidBrush glow(WithAlpha(P.accent, 18));
    const float r = 22.f + i * 3;
    g.FillEllipse(&glow, xr + 22 - r, y0 + 22 - r, r * 2, r * 2);
  }
  SolidBrush newBadge(P.accent);
  g.FillEllipse(&newBadge, xr, y0, 44.f, 44.f);
  (event_.newIsHeadset ? gfx::IconHeadset : gfx::IconSpeaker)(g, xr + 22, y0 + 22 + (event_.newIsHeadset ? 1.f : 0.f), P.onAccent);
  DrawLabel(g, L"ORA", RectF(xr + 54, y0 + 1, 110, 14), {10, true, P.accent});
  DrawLabel(g, ShortName(event_.newOutput), RectF(xr + 54, y0 + 16, 118, 34), {12.5f, true, P.text, Align::Left, true, true});

  if (micRow) {
    Pen divider(P.border, 1);
    g.DrawLine(&divider, M + 16, M + H - 36, M + W - 16, M + H - 36);
    DrawLabel(g, L"Microfono:  " + (event_.oldMic.empty() ? String(L"—") : ShortName(event_.oldMic)) + L"  →  " + ShortName(event_.newMic),
              RectF(M + 16, M + H - 32, W - 32, 24), {11.5f, false, P.sub, Align::Left, true});
  }
}

}  // namespace aas::ui
