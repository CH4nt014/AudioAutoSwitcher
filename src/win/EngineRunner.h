// Esegue un SwitchEngine su un thread di lavoro: valuta a intervalli regolari e subito quando
// i file di G HUB cambiano. Possiede il motore per tutta la durata del thread.
#pragma once
#include <windows.h>

#include <memory>

#include "core/SwitchEngine.h"

namespace aas::win {

class EngineRunner {
 public:
  EngineRunner() = default;
  ~EngineRunner() { Stop(); }
  EngineRunner(const EngineRunner&) = delete;
  EngineRunner& operator=(const EngineRunner&) = delete;

  void Start(std::unique_ptr<SwitchEngine> engine);
  void Stop();
  bool Running() const;

 private:
  static DWORD WINAPI ThreadProc(LPVOID self);
  void Loop();

  std::unique_ptr<SwitchEngine> engine_;
  HANDLE thread_ = nullptr;
  HANDLE stop_ = nullptr;
};

}  // namespace aas::win
