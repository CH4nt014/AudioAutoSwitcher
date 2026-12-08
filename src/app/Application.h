// Controller (composition root): crea i collaboratori, collega modello, motore e vista.
//  - riceve i comandi dei widget (Command) e aggiorna lo stato;
//  - ascolta il motore (Observer) e porta gli eventi sul thread UI;
//  - decide cosa fare alla chiusura, all'avvio con Windows, al salvataggio.
#pragma once
#include <functional>
#include <memory>
#include <unordered_map>

#include "core/Interfaces.h"
#include "core/SystemClock.h"
#include "ui/AppState.h"
#include "ui/GdiPlus.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "ui/ToastWindow.h"
#include "ui/TrayIcon.h"
#include "win/EngineRunner.h"
#include "win/GHubDatabase.h"
#include "win/IniSettingsRepository.h"
#include "win/RegistryStartup.h"
#include "win/WasapiAudioService.h"

namespace aas::app {

class Application final : public IEngineObserver {
 public:
  Application(HINSTANCE instance, bool startMinimized);
  ~Application() override;
  int Run();

  // IEngineObserver: chiamati dal thread del motore, inoltrano sul thread UI.
  void OnLog(const String& line) override;
  void OnStatus(const EngineStatus& status) override;
  void OnSwitch(const SwitchEvent& event) override;

 private:
  // comandi
  void RegisterCommands();
  void PickDevice(int command);
  void ToggleEngine();
  void ToggleStartup();
  void RequestClose();
  void Quit();
  void RunDiagnostics();

  // motore e persistenza
  void StartEngine();
  void StopEngine();
  void ScheduleApply();        // modifica che richiede di riavviare il motore (con debounce)
  void ApplyChanges();
  void SavePrefs();            // modifica di sola interfaccia: salva senza riavviare
  void AutoLinkDock(int profile);

  // vista
  void SetupWindow();
  void ShowMessage(const String& text);
  void UpdateTray();
  void OnTimer(UINT id);
  void ShowToast(const SwitchEvent& ev);

  HINSTANCE instance_;
  bool startMinimized_;
  bool quitting_ = false;

  ui::GdiPlusSession gdiplus_;               // deve essere dichiarato prima degli oggetti GDI+
  ui::AppState state_;
  ui::Theme theme_;
  SystemClock clock_;
  win::WasapiAudioService audio_;
  win::GHubDatabase ghub_;
  win::IniSettingsRepository repo_;
  win::RegistryStartup startup_;
  win::EngineRunner runner_;

  std::unique_ptr<Gdiplus::Image> logo_;
  HICON iconOff_ = nullptr, iconOn_ = nullptr, iconBig_ = nullptr;
  ui::MainWindow window_;
  std::unique_ptr<ui::TrayIcon> tray_;
  std::unique_ptr<ui::ToastWindow> toast_;
  std::unordered_map<int, std::function<void(float)>> commands_;
};

}  // namespace aas::app
