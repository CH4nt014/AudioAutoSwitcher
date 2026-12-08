// Stato condiviso letto dalla UI (modello della vista). Lo aggiorna solo l'Application, sul thread UI.
#pragma once
#include <vector>

#include "core/Model.h"

namespace aas::ui {

struct AppState {
  Settings settings;
  EngineStatus status;               // ultimo stato pubblicato dal motore
  bool engineRunning = false;
  int selectedProfile = 0;           // scheda "Cuffie wireless" in modifica
  bool startupEnabled = false;       // avvio con Windows
  std::vector<String> messages;      // ultime righe di log
  unsigned long long messageTick = 0;

  // indice della cuffia attiva, oppure -2 se l'audio non e' su una cuffia
  int ActiveHeadset() const { return status.target.kind == Target::Kind::Headset ? status.target.index : -2; }
  bool OnSpeakers() const { return engineRunning && status.target.kind == Target::Kind::Speakers; }
  bool Waiting() const { return engineRunning && status.target.kind == Target::Kind::Waiting; }
};

}  // namespace aas::ui
