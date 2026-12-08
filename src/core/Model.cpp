#include "core/Model.h"

namespace aas {

int Settings::ConfiguredCount() const {
  int n = 0;
  for (const auto& p : profiles) if (!p.Empty()) n++;
  return n;
}

int Settings::DefaultIndex() const {
  if (defaultProfile >= 0 && defaultProfile < kMaxProfiles && !profiles[defaultProfile].Empty()) return defaultProfile;
  for (int i = 0; i < kMaxProfiles; i++) if (!profiles[i].Empty()) return i;
  return -1;
}

bool Settings::IsValid() const { return !speaker.empty() && ConfiguredCount() > 0; }

}  // namespace aas
