// Finestra principale: possiede i widget, gestisce input e disegno. Non contiene logica applicativa:
// notifica l'esterno tramite gli "hook" (Command) e legge lo stato da AppState (sola lettura).
#pragma once
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <vector>

#include "ui/AppState.h"
#include "ui/Theme.h"
#include "ui/Widget.h"

namespace aas::ui {

class MainWindow {
 public:
  struct Hooks {
    std::function<void(int id, float arg)> onCommand;   // widget o menu
    std::function<void(UINT id)> onTimer;
    std::function<void()> onClose, onThemeChanged, onDevicesChanged, onTaskbarCreated;
    std::function<void(LPARAM)> onTray;
  };
  struct MenuItem {
    int id;
    String text;
    bool checked = false;
    bool disabled = false;
  };

  static constexpr UINT kTrayMessage = WM_APP + 2;
  static constexpr const wchar_t* kClassName = L"AstroAutoSwitcherWnd";

  MainWindow(HINSTANCE instance, const AppState& state, const Theme& theme);
  ~MainWindow();
  MainWindow(const MainWindow&) = delete;
  MainWindow& operator=(const MainWindow&) = delete;

  bool Create(HICON bigIcon, HICON smallIcon);
  void SetLogo(Gdiplus::Image* logo) { logo_ = logo; }
  void Show();                 // mostra e porta in primo piano
  void Hide();
  void Minimize();
  void Destroy();
  void ApplyTheme();           // attributi DWM + ridisegno

  HWND Handle() const { return hwnd_; }
  double Scale() const { return scale_; }
  Hooks& hooks() { return hooks_; }

  void Redraw();
  void SetTimerMs(UINT id, UINT ms);
  void KillTimerId(UINT id);
  void Post(std::function<void()> fn);                                  // da qualunque thread verso il thread UI
  int TrackMenuBelow(int widgetId, const std::vector<MenuItem>& items); // id scelto o 0

 private:
  static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l);
  LRESULT HandleMessage(UINT m, WPARAM w, LPARAM l);
  void BuildWidgets();
  void Paint(HDC dc);
  void PaintPanels(const DrawContext& ctx);
  void OnMouseMove(float x, float y);
  void OnMouseDown(float x, float y);
  void OnMouseUp(float x, float y);
  Widget* WidgetAt(float x, float y);
  void Drain();

  HINSTANCE instance_;
  const AppState& state_;
  const Theme& theme_;
  HWND hwnd_ = nullptr;
  Gdiplus::Image* logo_ = nullptr;
  double scale_ = 1.0;
  std::vector<std::unique_ptr<Widget>> widgets_;
  Widget* hot_ = nullptr;
  Widget* pressed_ = nullptr;
  bool tracking_ = false;
  UINT taskbarCreated_ = 0;
  Hooks hooks_;
  std::mutex queueMutex_;
  std::queue<std::function<void()>> queue_;
};

}  // namespace aas::ui
