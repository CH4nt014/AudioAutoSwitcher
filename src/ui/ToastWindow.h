// Notifica overlay "Cambio audio": finestra layered non attivabile, sempre in primo piano,
// con dissolvenza e ombra. Stesso stile grafico dell'app.
#pragma once
#include "core/Model.h"
#include "ui/GdiPlus.h"
#include "ui/Theme.h"

namespace aas::ui {

class ToastWindow {
 public:
  ToastWindow(HINSTANCE instance, const Theme& theme, Gdiplus::Image* logo) : instance_(instance), theme_(theme), logo_(logo) {}
  ~ToastWindow();
  ToastWindow(const ToastWindow&) = delete;
  ToastWindow& operator=(const ToastWindow&) = delete;

  void Show(const SwitchEvent& event, double scale);

 private:
  static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l);
  void EnsureWindow();
  void Render(double scale);
  void Blit(float alpha, float offsetY);
  void OnTimer();

  HINSTANCE instance_;
  const Theme& theme_;
  Gdiplus::Image* logo_;
  HWND hwnd_ = nullptr;
  HBITMAP bitmap_ = nullptr;
  void* bits_ = nullptr;
  SwitchEvent event_;
  DWORD start_ = 0;
  int width_ = 0, height_ = 0, x_ = 0, y_ = 0;
  double scale_ = 1;
};

}  // namespace aas::ui
