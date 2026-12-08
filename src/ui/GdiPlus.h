// Inclusione di GDI+ con i prerequisiti di MinGW.
#pragma once
#include <windows.h>

#include <algorithm>
using std::max;   // gdiplus.h di MinGW li richiede nello scope globale
using std::min;
#include <gdiplus.h>

namespace aas::ui {

// RAII: avvia e chiude GDI+ (deve vivere piu' a lungo di ogni oggetto GDI+).
class GdiPlusSession {
 public:
  GdiPlusSession() { Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&token_, &in, nullptr); }
  ~GdiPlusSession() { Gdiplus::GdiplusShutdown(token_); }
  GdiPlusSession(const GdiPlusSession&) = delete;
  GdiPlusSession& operator=(const GdiPlusSession&) = delete;

 private:
  ULONG_PTR token_ = 0;
};

}  // namespace aas::ui
