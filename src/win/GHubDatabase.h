// Adapter: legge i dati di batteria dal database di Logitech G HUB.
#pragma once
#include "core/Interfaces.h"

namespace aas::win {

class GHubDatabase final : public IDockSource {
 public:
  static String DirectoryPath();   // %LOCALAPPDATA%\LGHUB

  unsigned long long Signature() override;
  DockSample Latest(const String& batteryKey) override;
  std::vector<String> BatteryKeys() override;
};

}  // namespace aas::win
