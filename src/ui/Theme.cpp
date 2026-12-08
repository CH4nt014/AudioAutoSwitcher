#include "ui/Theme.h"

namespace aas::ui {

Gdiplus::Color Rgb(int r, int g, int b, int a) { return Gdiplus::Color(static_cast<BYTE>(a), static_cast<BYTE>(r), static_cast<BYTE>(g), static_cast<BYTE>(b)); }
Gdiplus::Color WithAlpha(Gdiplus::Color c, int alpha) { return Gdiplus::Color(static_cast<BYTE>(alpha), c.GetR(), c.GetG(), c.GetB()); }

void Theme::Refresh() {
  DWORD light = 1, size = sizeof light;
  RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
  dark_ = !light;
  if (dark_)
    palette_ = {Rgb(17, 19, 21), Rgb(27, 30, 34), Rgb(39, 43, 48), Rgb(50, 55, 61), Rgb(45, 50, 56), Rgb(242, 244, 245), Rgb(139, 148, 155), Rgb(30, 214, 186), Rgb(10, 22, 22)};
  else
    palette_ = {Rgb(238, 241, 243), Rgb(255, 255, 255), Rgb(238, 241, 243), Rgb(226, 231, 234), Rgb(220, 226, 230), Rgb(20, 24, 27), Rgb(95, 107, 115), Rgb(0, 166, 142), Rgb(255, 255, 255)};
}

}  // namespace aas::ui
