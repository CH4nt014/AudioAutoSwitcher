// Interfacce (porte) del nucleo: il motore dipende solo da queste, mai da Windows.
// Le implementazioni reali stanno in src/win, quelle finte nei test.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "core/Model.h"

namespace aas {

class IAudioService {
 public:
  virtual ~IAudioService() = default;
  virtual std::vector<AudioDevice> Devices(Flow flow) = 0;   // solo dispositivi attivi
  virtual String DefaultId(Flow flow) = 0;
  virtual bool SetDefault(const String& deviceId) = 0;       // tutti i ruoli (console, multimedia, comunicazioni)
};

// Ultimo campione di batteria noto per una cuffia.
struct DockSample {
  bool valid = false;
  double epochSeconds = 0;   // istante del dato (UTC)
  bool charging = false;     // true = cuffia sulla base
};

class IDockSource {
 public:
  virtual ~IDockSource() = default;
  virtual unsigned long long Signature() = 0;                // cambia quando i dati sottostanti cambiano
  virtual DockSample Latest(const String& batteryKey) = 0;
  virtual std::vector<String> BatteryKeys() = 0;             // chiavi "battery/<dispositivo>/percentage"
};

class IClock {
 public:
  virtual ~IClock() = default;
  virtual double NowEpoch() const = 0;
};

class ILogSink {
 public:
  virtual ~ILogSink() = default;
  virtual void OnLog(const String& line) = 0;
};

// Observer: il motore notifica, la UI (o un test) ascolta. Puo' essere chiamato da un thread di lavoro.
class IEngineObserver : public ILogSink {
 public:
  virtual void OnStatus(const EngineStatus& status) = 0;
  virtual void OnSwitch(const SwitchEvent& event) = 0;
};

// Repository delle impostazioni.
class ISettingsRepository {
 public:
  virtual ~ISettingsRepository() = default;
  virtual Settings Load() = 0;
  virtual void Save(const Settings& settings) = 0;
};

// Avvio automatico con il sistema operativo.
class IStartupRegistration {
 public:
  virtual ~IStartupRegistration() = default;
  virtual bool IsEnabled() = 0;
  virtual void Apply(bool enabled, bool minimized) = 0;
};

}  // namespace aas
