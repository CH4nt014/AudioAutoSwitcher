// Icona nell'area di notifica con menu contestuale.
#pragma once
#include "ui/GdiPlus.h"

namespace aas::ui {

class TrayIcon {
 public:
  TrayIcon(HWND owner, UINT callbackMessage);
  ~TrayIcon() { Remove(); }
  TrayIcon(const TrayIcon&) = delete;
  TrayIcon& operator=(const TrayIcon&) = delete;

  void Add(HICON icon, const wchar_t* tooltip);
  void Update(HICON icon, const wchar_t* tooltip);
  void Readd();                      // dopo il riavvio di Explorer (TaskbarCreated)
  void Remove();
  void ShowMenu(bool running, bool canToggle);   // i comandi arrivano come WM_COMMAND (kTray*)

 private:
  HWND owner_;
  NOTIFYICONDATAW data_{};
  bool added_ = false;
};

}  // namespace aas::ui
