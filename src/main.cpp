// Punto di ingresso: istanza singola, poi passa il controllo all'Application.
#include <windows.h>

#include "app/Application.h"
#include "ui/MainWindow.h"
#include "win/SingleInstance.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
  const bool startInTray = wcsstr(GetCommandLineW(), L"--tray") != nullptr;
  aas::win::SingleInstance guard(L"AstroAutoSwitcherApp.Single");
  if (!guard.IsFirst()) {   // gia' in esecuzione: porta in primo piano la finestra esistente (a meno di avvio automatico nel tray)
    if (HWND existing = FindWindowW(aas::ui::MainWindow::kClassName, nullptr); existing && !startInTray) {
      ShowWindow(existing, SW_SHOW);
      ShowWindow(existing, SW_RESTORE);
      SetForegroundWindow(existing);
    }
    return 0;
  }
  aas::app::Application app(instance, startInTray);
  return app.Run();
}
