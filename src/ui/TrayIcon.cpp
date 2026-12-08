#include "ui/TrayIcon.h"

#include <shellapi.h>

#include "ui/CommandIds.h"

namespace aas::ui {

TrayIcon::TrayIcon(HWND owner, UINT callbackMessage) : owner_(owner) {
  data_.cbSize = sizeof data_;
  data_.hWnd = owner;
  data_.uID = 1;
  data_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  data_.uCallbackMessage = callbackMessage;
}

void TrayIcon::Add(HICON icon, const wchar_t* tip) {
  data_.hIcon = icon;
  lstrcpynW(data_.szTip, tip, ARRAYSIZE(data_.szTip));
  added_ = Shell_NotifyIconW(NIM_ADD, &data_) != FALSE;
}

void TrayIcon::Update(HICON icon, const wchar_t* tip) {
  data_.hIcon = icon;
  lstrcpynW(data_.szTip, tip, ARRAYSIZE(data_.szTip));
  if (added_) Shell_NotifyIconW(NIM_MODIFY, &data_);
}

void TrayIcon::Readd() { added_ = Shell_NotifyIconW(NIM_ADD, &data_) != FALSE; }

void TrayIcon::Remove() {
  if (added_) { Shell_NotifyIconW(NIM_DELETE, &data_); added_ = false; }
}

void TrayIcon::ShowMenu(bool running, bool canToggle) {
  HMENU menu = CreatePopupMenu();
  AppendMenuW(menu, MF_STRING, kTrayOpen, L"Apri");
  AppendMenuW(menu, MF_STRING | (canToggle ? 0 : MF_GRAYED), kTrayToggle, running ? L"Ferma" : L"Avvia");
  AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(menu, MF_STRING, kTrayExit, L"Esci");
  POINT p;
  GetCursorPos(&p);
  SetForegroundWindow(owner_);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON, p.x, p.y, 0, owner_, nullptr);
  DestroyMenu(menu);
}

}  // namespace aas::ui
