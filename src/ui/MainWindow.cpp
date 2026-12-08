#include "ui/MainWindow.h"

#include <windowsx.h>
#include <dwmapi.h>

#include "core/Text.h"
#include "ui/CommandIds.h"
#include "ui/Gfx.h"

using namespace Gdiplus;
using aas::ui::gfx::Align;
using aas::ui::gfx::DrawLabel;
using aas::ui::gfx::FillRounded;

namespace aas::ui {

namespace {
constexpr float kW = 880, kH = 648;                 // dimensione logica (unita' indipendenti dal DPI)
constexpr UINT kInvoke = WM_APP + 1;
const wchar_t* kClass = MainWindow::kClassName;

void Text(Graphics& g, const String& t, float x, float y, float w, float h, float px, bool bold, Color c, Align a = Align::Left, bool ell = false, bool wrap = false) {
  DrawLabel(g, t, RectF(x, y, w, h), {px, bold, c, a, ell, wrap});
}

// Riquadro di stato: altoparlanti o cuffie, evidenziato quando e' quello attivo.
void Tile(const DrawContext& c, float x, float y, float w, float h, bool active, const wchar_t* title, const String& sub, bool headset) {
  auto& g = c.g; const auto& P = c.pal;
  const Color border = active ? P.accent : P.border;
  FillRounded(g, active ? WithAlpha(P.accent, c.dark ? 30 : 24) : P.pill, RectF(x, y, w, h), 12, &border, active ? 1.6f : 1.f);
  if (active)
    for (int i = 2; i >= 1; i--) { SolidBrush glow(WithAlpha(P.accent, 18)); const float r = 22.f + i * 3; g.FillEllipse(&glow, x + 34 - r, y + h / 2 - r, r * 2, r * 2); }
  SolidBrush badge(active ? P.accent : P.hover);
  g.FillEllipse(&badge, x + 12, y + h / 2 - 22, 44.f, 44.f);
  const Color icon = active ? P.onAccent : P.sub;
  if (headset) gfx::IconHeadset(g, x + 34, y + h / 2 + 1, icon); else gfx::IconSpeaker(g, x + 34, y + h / 2, icon);
  Text(g, title, x + 68, y + 9, w - 78, 20, 14, true, active ? P.text : P.sub);
  Text(g, sub, x + 68, y + 31, w - 78, 18, 12, false, P.sub, Align::Left, true);
  if (active) Text(g, L"ATTIVO", x + w - 66, y + 9, 54, 14, 10, true, P.accent, Align::Right);
}

String DefaultName(const Settings& s) {
  const int i = s.DefaultIndex();
  return i >= 0 ? ShortName(s.profiles[i].out) : String(L"—");
}

int PopCount(unsigned m) { int n = 0; for (; m; m >>= 1) n += m & 1; return n; }
}  // namespace

MainWindow::MainWindow(HINSTANCE instance, const AppState& state, const Theme& theme) : instance_(instance), state_(state), theme_(theme) {}
MainWindow::~MainWindow() { Destroy(); }

bool MainWindow::Create(HICON bigIcon, HICON smallIcon) {
  SetProcessDPIAware();
  HDC screen = GetDC(nullptr);
  scale_ = GetDeviceCaps(screen, LOGPIXELSX) / 96.0;
  ReleaseDC(nullptr, screen);
  RECT wa;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
  if (kH * scale_ > wa.bottom - wa.top - 16) scale_ = (wa.bottom - wa.top - 16) / kH;   // schermi piccoli: riduce

  taskbarCreated_ = RegisterWindowMessageW(L"TaskbarCreated");
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof wc;
  wc.lpfnWndProc = &MainWindow::Proc;
  wc.hInstance = instance_;
  wc.lpszClassName = kClass;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hIcon = bigIcon;
  wc.hIconSm = smallIcon;
  RegisterClassExW(&wc);

  BuildWidgets();
  const int w = static_cast<int>(kW * scale_), h = static_cast<int>(kH * scale_);
  hwnd_ = CreateWindowExW(WS_EX_APPWINDOW, kClass, L"Astro AutoSwitcher", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                          wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, nullptr, nullptr, instance_, this);
  if (!hwnd_) return false;
  MARGINS margins{0, 0, 0, 1};
  DwmExtendFrameIntoClientArea(hwnd_, &margins);   // ombra
  int corner = 2;
  DwmSetWindowAttribute(hwnd_, 33, &corner, sizeof corner);   // angoli arrotondati (Win11)
  SendMessageW(hwnd_, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(bigIcon));
  SendMessageW(hwnd_, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon));
  ApplyTheme();
  return true;
}

void MainWindow::ApplyTheme() {
  if (!hwnd_) return;
  BOOL dark = theme_.IsDark();
  DwmSetWindowAttribute(hwnd_, 20, &dark, sizeof dark);
  int border = theme_.IsDark() ? 0x00302d2a : 0x00e6e2dc;
  DwmSetWindowAttribute(hwnd_, 34, &border, sizeof border);
  Redraw();
}

void MainWindow::Show() { ShowWindow(hwnd_, SW_SHOW); ShowWindow(hwnd_, SW_RESTORE); SetForegroundWindow(hwnd_); }
void MainWindow::Hide() { ShowWindow(hwnd_, SW_HIDE); }
void MainWindow::Minimize() { ShowWindow(hwnd_, SW_MINIMIZE); }
void MainWindow::Destroy() { if (hwnd_) { HWND h = hwnd_; hwnd_ = nullptr; DestroyWindow(h); } }
void MainWindow::Redraw() { if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE); }
void MainWindow::SetTimerMs(UINT id, UINT ms) { if (hwnd_) SetTimer(hwnd_, id, ms, nullptr); }
void MainWindow::KillTimerId(UINT id) { if (hwnd_) KillTimer(hwnd_, id); }

void MainWindow::Post(std::function<void()> fn) {
  { std::lock_guard<std::mutex> lock(queueMutex_); queue_.push(std::move(fn)); }
  if (hwnd_) PostMessageW(hwnd_, kInvoke, 0, 0);
}

void MainWindow::Drain() {
  for (;;) {
    std::function<void()> fn;
    { std::lock_guard<std::mutex> lock(queueMutex_); if (queue_.empty()) return; fn = std::move(queue_.front()); queue_.pop(); }
    fn();
  }
}

int MainWindow::TrackMenuBelow(int widgetId, const std::vector<MenuItem>& items) {
  const Widget* anchor = nullptr;
  for (const auto& w : widgets_) if (w->Id() == widgetId) anchor = w.get();
  if (!anchor || items.empty()) return 0;
  HMENU menu = CreatePopupMenu();
  for (const auto& it : items) AppendMenuW(menu, MF_STRING | (it.checked ? MF_CHECKED : 0) | (it.disabled ? MF_GRAYED : 0), it.id, it.text.c_str());
  POINT p{static_cast<LONG>(anchor->Bounds().X * scale_), static_cast<LONG>((anchor->Bounds().Y + anchor->Bounds().Height + 4) * scale_)};
  ClientToScreen(hwnd_, &p);
  SetForegroundWindow(hwnd_);
  const int id = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN, p.x, p.y, 0, hwnd_, nullptr);
  DestroyMenu(menu);
  PostMessageW(hwnd_, WM_NULL, 0, 0);
  return id;
}

// ---------- widget ----------
void MainWindow::BuildWidgets() {
  auto R = [](float x, float y, float w, float h) { return RectF(x, y, w, h); };
  auto add = [&](auto widget) { widgets_.push_back(std::move(widget)); };
  using std::make_unique;
  const auto sel = [](const AppState& s) -> const Profile& { return s.settings.profiles[s.selectedProfile]; };

  add(make_unique<WindowButton>(kMinimize, R(kW - 92, 0, 46, 48), false));
  add(make_unique<WindowButton>(kClose, R(kW - 46, 0, 46, 48), true));

  // colonna sinistra
  add(make_unique<PowerButton>(kPower, R(90, 112, 128, 128)));
  add(make_unique<Toggle>(kStartup, R(212, 372, 46, 24), [](const AppState& s) { return s.startupEnabled; }));
  add(make_unique<Toggle>(kStartMinimized, R(212, 410, 46, 24), [](const AppState& s) { return s.settings.prefs.startMinimized; }, [](const AppState& s) { return s.startupEnabled; }));
  add(make_unique<Toggle>(kNotify, R(212, 464, 46, 24), [](const AppState& s) { return s.settings.prefs.notifications; }));
  add(make_unique<Segmented>(kCloseMode, R(44, 522, 220, 36), [](const AppState& s) { return s.settings.prefs.closeToTray ? 0 : 1; }, std::vector<String>{L"Tray", L"Esci"}));
  add(make_unique<PushButton>(kDiagnose, R(44, 568, 220, 38), L"Test rilevamento"));

  // pannello dispositivi
  add(make_unique<Pill>(kSpeaker, R(324, 140, 242, 38), [](const AppState& s) { return s.settings.speaker; }, L"Seleziona…"));
  add(make_unique<Pill>(kExtMic, R(590, 140, 242, 38), [](const AppState& s) { return s.settings.externalMic; }, L"Nessuno", [](const AppState& s) { return s.settings.switchMic; }));
  add(make_unique<Toggle>(kMicSwitch, R(324, 194, 46, 24), [](const AppState& s) { return s.settings.switchMic; }));
  const int tabs[] = {kTab0, kTab1, kTab2};
  for (int i = 0; i < kMaxProfiles; i++) add(make_unique<TabButton>(tabs[i], R(324.f + i * 173.f, 254, 162, 34), i));
  add(make_unique<Pill>(kProfOut, R(324, 320, 242, 38), [sel](const AppState& s) { return sel(s).out; }, L"Seleziona…"));
  add(make_unique<Pill>(kProfMic, R(590, 320, 242, 38), [sel](const AppState& s) { return sel(s).mic; }, L"Nessuno", [sel](const AppState& s) { return s.settings.switchMic && !sel(s).Empty(); }));
  add(make_unique<Pill>(kProfDock, R(324, 390, 242, 38), [sel](const AppState& s) { return sel(s).dock.empty() ? String() : BatteryName(sel(s).dock); }, L"Nessuno", [sel](const AppState& s) { return !sel(s).Empty(); }));
  add(make_unique<Pill>(kDefault, R(590, 390, 242, 38), [](const AppState& s) { return DefaultName(s.settings); }, L"Nessuno", [](const AppState& s) { return s.settings.ConfiguredCount() >= 2; }));
  add(make_unique<Slider>(kPoll, R(324, 462, 242, 24), 1, 10, [](const AppState& s) { return s.settings.pollSeconds; }));
  add(make_unique<Slider>(kAge, R(590, 462, 242, 24), 0, 60, [](const AppState& s) { return s.settings.maxAgeMinutes; }));
}

Widget* MainWindow::WidgetAt(float x, float y) {
  for (auto it = widgets_.rbegin(); it != widgets_.rend(); ++it) if ((*it)->Contains(x, y)) return it->get();
  return nullptr;
}

// ---------- disegno ----------
void MainWindow::Paint(HDC dc) {
  RECT rc;
  GetClientRect(hwnd_, &rc);
  HDC mem = CreateCompatibleDC(dc);
  HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
  HGDIOBJ old = SelectObject(mem, bmp);
  {
    Graphics g(mem);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.ScaleTransform(static_cast<REAL>(scale_), static_cast<REAL>(scale_));
    DrawContext ctx{g, theme_.Colors(), theme_.IsDark(), state_};
    SolidBrush bg(ctx.pal.bg);
    g.FillRectangle(&bg, -1.f, -1.f, kW + 2, kH + 2);
    PaintPanels(ctx);
    for (auto& w : widgets_) { w->hot = w.get() == hot_; w->pressed = w.get() == pressed_; w->Draw(ctx); }
  }
  BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
  SelectObject(mem, old);
  DeleteObject(bmp);
  DeleteDC(mem);
}

void MainWindow::PaintPanels(const DrawContext& c) {
  auto& g = c.g; const auto& P = c.pal; const Settings& s = state_.settings;
  const bool run = state_.engineRunning;
  const int active = state_.ActiveHeadset(), nConn = run ? PopCount(state_.status.connectedMask) : 0;

  if (logo_) { g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.DrawImage(logo_, RectF(18, 10, 28, 28)); }
  Text(g, L"Astro AutoSwitcher", 54, 12, 300, 24, 15, true, P.text);

  const Color border = P.border;
  FillRounded(g, P.panel, RectF(24, 64, 260, 560), 16, &border);
  FillRounded(g, P.panel, RectF(300, 64, 556, 440), 16, &border);
  FillRounded(g, P.panel, RectF(300, 516, 556, 108), 16, &border);

  // colonna sinistra: stato e impostazioni dell'app
  Text(g, run ? L"Attivo" : L"Fermo", 24, 276, 260, 32, 26, true, run ? P.accent : P.text, Align::Center);
  const String sub = !s.IsValid() ? String(L"Imposta altoparlanti e cuffie per iniziare") : !run ? String(L"Premi il pulsante per avviare")
                   : state_.OnSpeakers() ? String(L"Nessuna cuffia collegata — audio sugli altoparlanti")
                   : (active >= 0 && active < kMaxProfiles) ? ShortName(s.profiles[active].out) + L" — audio sulle cuffie" : String(L"In attesa dei dati di G HUB…");
  Text(g, sub, 44, 312, 220, 40, 13, false, P.sub, Align::Center, false, true);
  Pen divider(P.border, 1);
  g.DrawLine(&divider, 44.f, 360.f, 264.f, 360.f);
  const Color dim = state_.startupEnabled ? P.text : WithAlpha(P.sub, 110), dimSub = state_.startupEnabled ? P.sub : WithAlpha(P.sub, 90);
  Text(g, L"Avvia con Windows", 44, 372, 160, 24, 14, false, P.text);
  Text(g, L"Avvia ridotto nel tray", 44, 410, 166, 24, 14, false, dim);
  Text(g, s.prefs.startMinimized ? L"All'accesso resta nel tray" : L"All'accesso apre la finestra", 44, 436, 220, 18, 11.5f, false, dimSub);
  Text(g, L"Notifica al cambio audio", 44, 464, 166, 24, 14, false, P.text);
  Text(g, L"Alla chiusura della finestra", 44, 498, 220, 20, 12, false, P.sub);

  // pannello dispositivi
  const bool pe = !s.profiles[state_.selectedProfile].Empty();
  const Color micTone = s.switchMic ? P.sub : WithAlpha(P.sub, 90);
  Text(g, L"Dispositivi audio", 324, 80, 300, 26, 17, true, P.text);
  Text(g, L"USCITA SENZA CUFFIE", 324, 118, 242, 18, 11, true, P.sub);
  Text(g, L"MICROFONO SENZA CUFFIE", 590, 118, 242, 18, 11, true, micTone);
  Text(g, L"Imposta anche il microfono delle cuffie attive", 382, 192, 450, 28, 14, false, P.text);
  g.DrawLine(&divider, 324.f, 230.f, 832.f, 230.f);
  Text(g, L"CUFFIE WIRELESS", 324, 234, 300, 16, 11, true, P.sub);
  Text(g, L"USCITA", 324, 300, 242, 18, 11, true, P.sub);
  Text(g, L"MICROFONO", 590, 300, 242, 18, 11, true, (s.switchMic && pe) ? P.sub : WithAlpha(P.sub, 90));
  Text(g, L"RILEVAMENTO G HUB (OPZIONALE)", 324, 370, 242, 18, 11, true, pe ? P.sub : WithAlpha(P.sub, 90));
  Text(g, L"CUFFIE PREDEFINITE", 590, 370, 242, 18, 11, true, s.ConfiguredCount() >= 2 ? P.sub : WithAlpha(P.sub, 90));
  Text(g, L"INTERVALLO DI CONTROLLO", 324, 440, 200, 18, 11, true, P.sub);
  Text(g, std::to_wstring(s.pollSeconds) + L" s", 466, 440, 100, 18, 12, true, P.accent, Align::Right);
  Text(g, L"ETÀ MASSIMA DATI G HUB", 590, 440, 200, 18, 11, true, P.sub);
  Text(g, s.maxAgeMinutes ? std::to_wstring(s.maxAgeMinutes) + L" min" : String(L"illimitata"), 732, 440, 100, 18, 12, true, P.accent, Align::Right);

  // pannello stato
  Text(g, L"STATO DELLE CUFFIE", 324, 526, 200, 20, 11, true, P.sub);
  const bool fresh = state_.messageTick && !state_.messages.empty();
  const String header = fresh ? state_.messages.back() : !run ? String(L"Switcher fermo") : state_.Waiting() ? String(L"In attesa dei dati di G HUB…")
                      : nConn > 1 ? std::to_wstring(nConn) + L" cuffie collegate - predefinita: " + DefaultName(s) : String();
  Text(g, header, 480, 526, 352, 20, 11.5f, false, fresh ? P.text : P.sub, Align::Right, true);
  const bool onHeadset = run && active >= 0 && active < kMaxProfiles;
  Tile(c, 324, 550, 246, 58, state_.OnSpeakers(), L"Altoparlanti", s.speaker.empty() ? String(L"—") : ShortName(s.speaker), false);
  Tile(c, 586, 550, 246, 58, onHeadset, L"Cuffie", onHeadset ? ShortName(s.profiles[active].out) : s.ConfiguredCount() ? String(L"Nessuna collegata") : String(L"Non configurate"), true);
}

// ---------- input ----------
void MainWindow::OnMouseMove(float x, float y) {
  if (pressed_ && pressed_->Draggable()) { if (hooks_.onCommand) hooks_.onCommand(pressed_->Id(), pressed_->ArgAt(x)); return; }
  Widget* w = WidgetAt(x, y);
  if (w != hot_) { hot_ = w; Redraw(); }
}

void MainWindow::OnMouseDown(float x, float y) {
  Widget* w = WidgetAt(x, y);
  if (w && w->IsEnabled(state_)) {
    pressed_ = w;
    if (w->Draggable()) { SetCapture(hwnd_); if (hooks_.onCommand) hooks_.onCommand(w->Id(), w->ArgAt(x)); }
  }
  Redraw();
}

void MainWindow::OnMouseUp(float x, float y) {
  Widget* released = WidgetAt(x, y);
  Widget* was = pressed_;
  pressed_ = nullptr;
  if (was && was->Draggable()) ReleaseCapture();
  else if (was && was == released && hooks_.onCommand) hooks_.onCommand(was->Id(), was->ArgAt(x));
  Redraw();
}

LRESULT CALLBACK MainWindow::Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) {
    auto* self = static_cast<MainWindow*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
    self->hwnd_ = h;
    SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  }
  auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(h, GWLP_USERDATA));
  return self ? self->HandleMessage(m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT MainWindow::HandleMessage(UINT m, WPARAM w, LPARAM l) {
  const float x = GET_X_LPARAM(l) / static_cast<float>(scale_), y = GET_Y_LPARAM(l) / static_cast<float>(scale_);
  if (taskbarCreated_ && m == taskbarCreated_) { if (hooks_.onTaskbarCreated) hooks_.onTaskbarCreated(); return 0; }
  switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd_, &ps); Paint(dc); EndPaint(hwnd_, &ps); return 0; }
    case WM_NCHITTEST: {
      POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
      ScreenToClient(hwnd_, &p);
      return (p.y < 48 * scale_ && p.x < (kW - 92) * scale_) ? HTCAPTION : HTCLIENT;   // barra del titolo trascinabile
    }
    case WM_MOUSEMOVE:
      if (!tracking_) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, hwnd_, 0}; TrackMouseEvent(&t); tracking_ = true; }
      OnMouseMove(x, y);
      return 0;
    case WM_MOUSELEAVE: tracking_ = false; hot_ = nullptr; Redraw(); return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT && hot_ && hot_->IsEnabled(state_)) { SetCursor(LoadCursor(nullptr, IDC_HAND)); return TRUE; }
      break;
    case WM_LBUTTONDOWN: OnMouseDown(x, y); return 0;
    case WM_LBUTTONUP: OnMouseUp(x, y); return 0;
    case WM_COMMAND: if (hooks_.onCommand) hooks_.onCommand(LOWORD(w), 0); return 0;   // menu del tray
    case WM_TIMER: if (hooks_.onTimer) hooks_.onTimer(static_cast<UINT>(w)); return 0;
    case WM_DEVICECHANGE: if (hooks_.onDevicesChanged) hooks_.onDevicesChanged(); return TRUE;
    case WM_SETTINGCHANGE: if (l && !lstrcmpW(reinterpret_cast<LPCWSTR>(l), L"ImmersiveColorSet") && hooks_.onThemeChanged) hooks_.onThemeChanged(); return 0;
    case kTrayMessage: if (hooks_.onTray) hooks_.onTray(l); return 0;
    case kInvoke: Drain(); return 0;
    case WM_CLOSE: if (hooks_.onClose) hooks_.onClose(); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(hwnd_, m, w, l);
}

}  // namespace aas::ui
