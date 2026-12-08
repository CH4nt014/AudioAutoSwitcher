// Avvio con Windows tramite la chiave Run di HKCU (nessun task, nessun permesso di amministratore).
#pragma once
#include "core/Interfaces.h"

namespace aas::win {

class RegistryStartup final : public IStartupRegistration {
 public:
  explicit RegistryStartup(String exePath) : exe_(std::move(exePath)) {}
  bool IsEnabled() override;
  void Apply(bool enabled, bool minimized) override;   // minimized => aggiunge --tray
  void RemoveLegacyTasks();                            // il vecchio task dello script PowerShell farebbe partire due switcher

 private:
  String exe_;
};

}  // namespace aas::win
