#include "win/EngineRunner.h"

#include <algorithm>

#include "win/GHubDatabase.h"

namespace aas::win {

void EngineRunner::Start(std::unique_ptr<SwitchEngine> engine) {
  Stop();
  engine_ = std::move(engine);
  stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  thread_ = CreateThread(nullptr, 0, &EngineRunner::ThreadProc, this, 0, nullptr);
}

void EngineRunner::Stop() {
  if (thread_) {
    SetEvent(stop_);
    WaitForSingleObject(thread_, 5000);
    CloseHandle(thread_);
    thread_ = nullptr;
  }
  if (stop_) { CloseHandle(stop_); stop_ = nullptr; }
  engine_.reset();
}

bool EngineRunner::Running() const { return thread_ && WaitForSingleObject(thread_, 0) == WAIT_TIMEOUT; }

DWORD WINAPI EngineRunner::ThreadProc(LPVOID self) {
  CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  static_cast<EngineRunner*>(self)->Loop();
  CoUninitialize();
  return 0;
}

void EngineRunner::Loop() {
  // G HUB scrive i dati a raffiche: la notifica sveglia subito il motore, il timeout fa da rete di sicurezza.
  HANDLE watch = FindFirstChangeNotificationW(GHubDatabase::DirectoryPath().c_str(), FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE);
  if (watch == INVALID_HANDLE_VALUE) watch = nullptr;
  const DWORD pollMs = static_cast<DWORD>(std::max(1, engine_->GetSettings().pollSeconds)) * 1000;

  engine_->Tick();
  for (;;) {
    HANDLE handles[2] = {stop_, watch};
    const DWORD r = WaitForMultipleObjects(watch ? 2 : 1, handles, FALSE, pollMs);
    if (r == WAIT_OBJECT_0) break;
    if (r == WAIT_OBJECT_0 + 1) { FindNextChangeNotification(watch); Sleep(30); }   // raggruppa le scritture ravvicinate
    engine_->Tick();
  }
  if (watch) FindCloseChangeNotification(watch);
}

}  // namespace aas::win
