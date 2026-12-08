// Modello dati dell'applicazione: nessuna dipendenza da Windows.
#pragma once
#include <string>
#include <vector>

namespace aas {

using String = std::wstring;
constexpr int kMaxProfiles = 3;

enum class Flow { Render, Capture };

struct AudioDevice {
  String id;
  String name;
};

// Una cuffia wireless: uscita audio, microfono e (opzionale) chiave batteria di G HUB
// usata per capire se la cuffia e' sulla base.
struct Profile {
  String out, mic, dock;
  bool Empty() const { return out.empty(); }
};

// Preferenze dell'interfaccia (non influenzano la logica di switch).
struct Prefs {
  bool closeToTray = true;
  bool startMinimized = true;
  bool notifications = true;
  bool engineEnabled = true;
};

struct Settings {
  String speaker, externalMic;
  Profile profiles[kMaxProfiles];
  int defaultProfile = 0;
  bool switchMic = false;
  int pollSeconds = 1;
  int maxAgeMinutes = 10;
  Prefs prefs;

  int ConfiguredCount() const;
  int DefaultIndex() const;   // profilo predefinito effettivo, -1 se nessuno
  bool IsValid() const;       // altoparlanti + almeno una cuffia
};

// Dove deve andare l'audio.
struct Target {
  enum class Kind { Unset, Waiting, Speakers, Headset };
  Kind kind = Kind::Unset;
  int index = -1;

  static Target Waiting() { return {Kind::Waiting, -1}; }
  static Target Speakers() { return {Kind::Speakers, -1}; }
  static Target Headset(int i) { return {Kind::Headset, i}; }
  bool operator==(const Target& o) const { return kind == o.kind && index == o.index; }
  bool operator!=(const Target& o) const { return !(*this == o); }
};

struct EngineStatus {
  Target target;
  unsigned connectedMask = 0;   // bit i = cuffia i collegata
  bool operator==(const EngineStatus& o) const { return target == o.target && connectedMask == o.connectedMask; }
};

// Descrive un cambio di dispositivo (per la notifica overlay).
struct SwitchEvent {
  String oldOutput, newOutput, oldMic, newMic;
  bool oldIsHeadset = false, newIsHeadset = false;
};

}  // namespace aas
