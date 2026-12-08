// Il motore: una valutazione completa ("Tick") decide dove deve andare l'audio e, se cambia,
// imposta i dispositivi e avvisa gli osservatori. Sincrono e senza thread: testabile.
#pragma once
#include <memory>

#include "core/ConnectionStrategy.h"
#include "core/Interfaces.h"
#include "core/SelectionPolicy.h"

namespace aas {

class SwitchEngine {
 public:
  struct Deps {
    IAudioService& audio;
    IDockSource& dock;
    const IClock& clock;
    IEngineObserver& observer;
  };

  SwitchEngine(Settings settings, Deps deps, std::unique_ptr<ISelectionPolicy> policy = nullptr);

  Target Tick();          // valuta, pubblica lo stato e applica il cambio se serve
  String Diagnose();      // riga di test: stato di ogni cuffia configurata
  const Settings& GetSettings() const { return settings_; }

 private:
  struct Scan {
    unsigned mask = 0;
    bool waiting = false;
    String report;
  };

  Scan ScanProfiles(const std::vector<AudioDevice>& outputs);
  void Apply(Target next, const std::vector<AudioDevice>& outputs);
  void SetDefaults(const String& output, const String& mic, const String& label);

  Settings settings_;
  Deps deps_;
  std::unique_ptr<ISelectionPolicy> policy_;
  std::unique_ptr<IConnectionStrategy> strategies_[kMaxProfiles];
  Target applied_;        // ultimo obiettivo applicato (Unset prima del primo)
  EngineStatus status_;
  bool statusSent_ = false;
};

}  // namespace aas
