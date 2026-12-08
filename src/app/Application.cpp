#include "app/Application.h"

#include <shlobj.h>

#include <algorithm>

#include "app/resource.h"
#include "core/SwitchEngine.h"
#include "core/Text.h"
#include "ui/CommandIds.h"
#include "win/WinUtil.h"

extern "C" IStream* WINAPI SHCreateMemStream(const BYTE*, UINT);   // shlwapi: non dichiarata da tutti gli header MinGW

namespace aas::app {

using namespace ui;

namespace {
constexpr UINT kTimerUi = 1, kTimerPulse = 3, kTimerSave = 4;
constexpr unsigned long long kMessageLifetimeMs = 9000;

String SettingsPath() {
  wchar_t appData[MAX_PATH];
  SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appData);
  const String dir = String(appData) + L"\\AstroAutoSwitcher";
  CreateDirectoryW(dir.c_str(), nullptr);
  return dir + L"\\settings.ini";
}

HICON LoadAppIcon(HINSTANCE h, int id, int size) { return static_cast<HICON>(LoadImageW(h, MAKEINTRESOURCEW(id), IMAGE_ICON, size, size, LR_DEFAULTCOLOR)); }

std::unique_ptr<Gdiplus::Image> LoadLogo(HINSTANCE h) {
  HRSRC res = FindResourceW(h, MAKEINTRESOURCEW(IDR_LOGO), RT_RCDATA);
  if (!res) return nullptr;
  const void* data = LockResource(LoadResource(h, res));
  IStream* stream = SHCreateMemStream(static_cast<const BYTE*>(data), SizeofResource(h, res));   // resta vivo con l'immagine
  return stream ? std::unique_ptr<Gdiplus::Image>(Gdiplus::Image::FromStream(stream)) : nullptr;
}

void EnableDarkMenus() {   // i menu contestuali seguono il tema di sistema (API non documentata di uxtheme)
  using SetPreferredAppMode = int(WINAPI*)(int);
  if (HMODULE ux = LoadLibraryW(L"uxtheme.dll"))
    if (auto fn = reinterpret_cast<SetPreferredAppMode>(reinterpret_cast<void*>(GetProcAddress(ux, MAKEINTRESOURCEA(135))))) fn(1);
}
}  // namespace

Application::Application(HINSTANCE instance, bool startMinimized)
    : instance_(instance), startMinimized_(startMinimized),
      repo_(SettingsPath(), win::ParentDir(win::ExePath())), startup_(win::ExePath()), window_(instance, state_, theme_) {}

Application::~Application() {
  runner_.Stop();
  if (iconOff_) DestroyIcon(iconOff_);
  if (iconOn_) DestroyIcon(iconOn_);
  if (iconBig_) DestroyIcon(iconBig_);
}

int Application::Run() {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  EnableDarkMenus();

  state_.settings = repo_.Load();
  state_.startupEnabled = startup_.IsEnabled();
  if (state_.startupEnabled) startup_.Apply(true, state_.settings.prefs.startMinimized);   // riallinea il percorso se l'exe e' stato spostato

  RegisterCommands();
  SetupWindow();
  if (state_.settings.IsValid() && state_.settings.prefs.engineEnabled) StartEngine();   // riprende da come era
  if (!startMinimized_) window_.Show();

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
  runner_.Stop();
  CoUninitialize();
  return 0;
}

void Application::SetupWindow() {
  iconOff_ = LoadAppIcon(instance_, IDI_APP, GetSystemMetrics(SM_CXSMICON));
  iconOn_ = LoadAppIcon(instance_, IDI_APP_ON, GetSystemMetrics(SM_CXSMICON));
  iconBig_ = LoadAppIcon(instance_, IDI_APP, GetSystemMetrics(SM_CXICON));
  logo_ = LoadLogo(instance_);
  window_.SetLogo(logo_.get());
  window_.Create(iconBig_, iconOff_);

  auto& h = window_.hooks();
  h.onCommand = [this](int id, float arg) { auto it = commands_.find(id); if (it != commands_.end()) it->second(arg); };
  h.onTimer = [this](UINT id) { OnTimer(id); };
  h.onClose = [this] { RequestClose(); };
  h.onThemeChanged = [this] { theme_.Refresh(); window_.ApplyTheme(); };
  h.onTaskbarCreated = [this] { if (tray_) tray_->Readd(); };   // Explorer riavviato o non ancora pronto al logon
  h.onTray = [this](LPARAM l) {
    if (l == WM_LBUTTONUP || l == WM_LBUTTONDBLCLK) window_.Show();
    else if (l == WM_RBUTTONUP && tray_) tray_->ShowMenu(state_.engineRunning, state_.settings.IsValid());
  };

  tray_ = std::make_unique<TrayIcon>(window_.Handle(), MainWindow::kTrayMessage);
  tray_->Add(iconOff_, L"Astro AutoSwitcher");
  toast_ = std::make_unique<ToastWindow>(instance_, theme_, logo_.get());
  window_.SetTimerMs(kTimerUi, 400);
}

// ---------- comandi (Command): un handler per ogni widget ----------
void Application::RegisterCommands() {
  Settings& s = state_.settings;
  auto changed = [this] { window_.Redraw(); ScheduleApply(); };
  auto prefsChanged = [this] { window_.Redraw(); SavePrefs(); };

  commands_[kPower] = [this](float) { ToggleEngine(); };
  commands_[kTrayToggle] = commands_[kPower];
  commands_[kTrayOpen] = [this](float) { window_.Show(); };
  commands_[kTrayExit] = [this](float) { Quit(); };
  commands_[kMinimize] = [this](float) { window_.Minimize(); };
  commands_[kClose] = [this](float) { RequestClose(); };
  commands_[kDiagnose] = [this](float) { RunDiagnostics(); };
  commands_[kStartup] = [this](float) { ToggleStartup(); };

  commands_[kStartMinimized] = [this, &s](float) {
    s.prefs.startMinimized = !s.prefs.startMinimized;
    if (state_.startupEnabled) startup_.Apply(true, s.prefs.startMinimized);
    ShowMessage(s.prefs.startMinimized ? L"> All'accesso l'app resta nel tray." : L"> All'accesso l'app apre la finestra.");
    window_.Redraw();
    SavePrefs();
  };
  commands_[kNotify] = [this, &s, prefsChanged](float) {
    s.prefs.notifications = !s.prefs.notifications;
    if (s.prefs.notifications && s.IsValid()) {   // anteprima della notifica
      SwitchEvent preview;
      preview.oldOutput = s.speaker;
      preview.newOutput = s.profiles[s.DefaultIndex()].out;
      preview.newIsHeadset = true;
      ShowToast(preview);
    }
    prefsChanged();
  };
  commands_[kCloseMode] = [&s, prefsChanged](float arg) { s.prefs.closeToTray = arg < 0.5f; prefsChanged(); };

  commands_[kMicSwitch] = [&s, changed](float) { s.switchMic = !s.switchMic; changed(); };
  commands_[kPoll] = [&s, changed](float arg) { const int v = static_cast<int>(arg); if (v != s.pollSeconds) { s.pollSeconds = v; changed(); } };
  commands_[kAge] = [&s, changed](float arg) { const int v = static_cast<int>(arg); if (v != s.maxAgeMinutes) { s.maxAgeMinutes = v; changed(); } };
  for (int tab : {kTab0, kTab1, kTab2}) commands_[tab] = [this, tab](float) { state_.selectedProfile = tab - kTab0; window_.Redraw(); };
  for (int pick : {kSpeaker, kExtMic, kProfOut, kProfMic, kProfDock, kDefault}) commands_[pick] = [this, pick](float) { PickDevice(pick); };
}

void Application::PickDevice(int cmd) {
  Settings& s = state_.settings;
  Profile& prof = s.profiles[state_.selectedProfile];
  String* field = nullptr;
  Flow flow = Flow::Render;
  bool optional = true;
  switch (cmd) {
    case kSpeaker: field = &s.speaker; optional = false; break;
    case kExtMic: field = &s.externalMic; flow = Flow::Capture; break;
    case kProfOut: field = &prof.out; break;
    case kProfMic: field = &prof.mic; flow = Flow::Capture; break;
    case kProfDock: field = &prof.dock; break;
    case kDefault: optional = false; break;
  }

  // valori memorizzati e testi mostrati nel menu
  std::vector<String> values, labels;
  String current;
  if (cmd == kDefault) {
    for (int i = 0; i < kMaxProfiles; i++) if (!s.profiles[i].Empty()) { values.push_back(std::to_wstring(i)); labels.push_back(ShortName(s.profiles[i].out)); }
    current = std::to_wstring(s.DefaultIndex());
  } else {
    if (cmd == kProfDock) { values = ghub_.BatteryKeys(); for (auto& k : values) labels.push_back(BatteryName(k)); }
    else { for (auto& d : audio_.Devices(flow)) { values.push_back(d.name); labels.push_back(d.name); } }
    current = *field;
    if (!current.empty() && std::find(values.begin(), values.end(), current) == values.end()) {   // salvato ma non rilevato (es. cuffie spente)
      values.insert(values.begin(), current);
      labels.insert(labels.begin(), (cmd == kProfDock ? BatteryName(current) : current) + L"  (non rilevato)");
    }
  }

  std::vector<MainWindow::MenuItem> items;
  if (optional) items.push_back({998, cmd == kProfOut ? L"Nessuna (rimuovi queste cuffie)" : L"Nessuno", current.empty()});
  for (size_t i = 0; i < values.size(); i++) items.push_back({1000 + static_cast<int>(i), labels[i], values[i] == current});
  if (values.empty()) items.push_back({999, cmd == kProfDock ? L"Nessun dispositivo G HUB trovato (avvia G HUB)" : L"Nessun dispositivo rilevato", false, true});

  const int chosen = window_.TrackMenuBelow(cmd, items);
  if (chosen == 998) {
    if (cmd == kProfOut) prof = Profile{}; else if (field) field->clear();
  } else if (chosen >= 1000 && static_cast<size_t>(chosen - 1000) < values.size()) {
    const String& v = values[chosen - 1000];
    if (cmd == kDefault) s.defaultProfile = _wtoi(v.c_str());
    else { *field = v; if (cmd == kProfOut && prof.dock.empty()) AutoLinkDock(state_.selectedProfile); }
  } else {
    return;
  }
  window_.Redraw();
  ScheduleApply();
}

// Associa da solo il dispositivo G HUB se il suo nome compare nell'uscita (es. "a50" in "Astro A50 Game").
void Application::AutoLinkDock(int profile) {
  auto squash = [](String x) { x = ToLower(x); x.erase(std::remove(x.begin(), x.end(), L' '), x.end()); return x; };
  const String out = squash(state_.settings.profiles[profile].out);
  for (const auto& key : ghub_.BatteryKeys()) {
    const String name = squash(BatteryName(key));
    if (name.size() >= 3 && out.find(name) != String::npos) {
      state_.settings.profiles[profile].dock = key;
      ShowMessage(L"> Dock G HUB associato automaticamente: " + BatteryName(key));
      return;
    }
  }
}

void Application::ToggleStartup() {
  Prefs& p = state_.settings.prefs;
  const bool enable = !state_.startupEnabled;
  startup_.Apply(enable, p.startMinimized);
  if (enable) startup_.RemoveLegacyTasks();
  state_.startupEnabled = startup_.IsEnabled();
  ShowMessage(state_.startupEnabled ? (p.startMinimized ? L"> Avvio con Windows attivo (ridotto nel tray)." : L"> Avvio con Windows attivo (apre la finestra).") : L"> Avvio con Windows disattivato.");
  window_.Redraw();
}

void Application::RunDiagnostics() {
  if (state_.settings.ConfiguredCount() == 0) { ShowMessage(L"[!] Aggiungi almeno una cuffia."); return; }
  SwitchEngine probe(state_.settings, {audio_, ghub_, clock_, *this});   // motore temporaneo: non tocca quello in esecuzione
  ShowMessage(probe.Diagnose());
}

// ---------- motore ----------
void Application::StartEngine() {
  if (!state_.settings.IsValid()) return;
  state_.status = {};
  state_.engineRunning = true;
  runner_.Start(std::make_unique<SwitchEngine>(state_.settings, SwitchEngine::Deps{audio_, ghub_, clock_, *this}));
  window_.SetTimerMs(kTimerPulse, 40);
  UpdateTray();
  window_.Redraw();
}

void Application::StopEngine() {
  runner_.Stop();
  state_.engineRunning = false;
  state_.status = {};
  window_.KillTimerId(kTimerPulse);
  UpdateTray();
  window_.Redraw();
}

void Application::ToggleEngine() {
  if (!state_.settings.IsValid()) return;
  if (state_.engineRunning) { StopEngine(); state_.settings.prefs.engineEnabled = false; ShowMessage(L"[i] Switcher fermato."); }
  else { StartEngine(); state_.settings.prefs.engineEnabled = true; }
  SavePrefs();
}

void Application::ScheduleApply() { window_.SetTimerMs(kTimerSave, 700); }

void Application::ApplyChanges() {
  window_.KillTimerId(kTimerSave);
  repo_.Save(state_.settings);
  if (!state_.settings.IsValid()) { if (state_.engineRunning) StopEngine(); window_.Redraw(); return; }
  ShowMessage(L"> Configurazione salvata.");
  if (state_.engineRunning) { StopEngine(); StartEngine(); }
  else if (state_.settings.prefs.engineEnabled) StartEngine();
}

void Application::SavePrefs() { repo_.Save(state_.settings); }

void Application::RequestClose() {
  if (!quitting_ && state_.settings.prefs.closeToTray) window_.Hide();
  else Quit();
}

void Application::Quit() {
  quitting_ = true;
  StopEngine();
  tray_.reset();
  window_.Destroy();
}

// ---------- vista ----------
void Application::ShowMessage(const String& text) {
  state_.messages.push_back(text);
  if (state_.messages.size() > 300) state_.messages.erase(state_.messages.begin(), state_.messages.end() - 300);
  state_.messageTick = GetTickCount64() | 1;
  window_.Redraw();
}

void Application::UpdateTray() {
  if (tray_) tray_->Update(state_.engineRunning ? iconOn_ : iconOff_, state_.engineRunning ? L"Astro AutoSwitcher - attivo" : L"Astro AutoSwitcher - fermo");
}

void Application::ShowToast(const SwitchEvent& ev) { if (toast_ && state_.settings.prefs.notifications) toast_->Show(ev, window_.Scale()); }

void Application::OnTimer(UINT id) {
  if (id == kTimerSave) ApplyChanges();
  else if (id == kTimerPulse) window_.Redraw();
  else if (id == kTimerUi) {
    if (state_.messageTick && GetTickCount64() - state_.messageTick > kMessageLifetimeMs) { state_.messageTick = 0; window_.Redraw(); }
    if (state_.engineRunning && !runner_.Running()) StopEngine();   // il thread e' terminato da solo
  }
}

// ---------- Observer: dal thread del motore al thread UI ----------
void Application::OnLog(const String& line) { window_.Post([this, line] { ShowMessage(line); }); }
void Application::OnStatus(const EngineStatus& status) { window_.Post([this, status] { if (state_.engineRunning) { state_.status = status; window_.Redraw(); } }); }
void Application::OnSwitch(const SwitchEvent& event) { window_.Post([this, event] { ShowToast(event); }); }

}  // namespace aas::app
