#include "core/ConnectionStrategy.h"

#include "core/Text.h"

namespace aas {

Reading PresenceStrategy::Evaluate(const Profile&, bool devicePresent) {
  return devicePresent ? Reading{Link::Connected, L"collegate"} : Reading{Link::Disconnected, L"non rilevate"};
}

// Dato sconosciuto (assente o troppo vecchio) = si mantiene l'ultimo stato noto; se non c'e' si resta in attesa.
Reading DockStrategy::Evaluate(const Profile& profile, bool devicePresent) {
  if (!devicePresent) return {Link::Disconnected, L"non rilevate"};

  const auto sig = source_.Signature();
  if (sig != signature_) { signature_ = sig; sample_ = source_.Latest(profile.dock); }

  int state = -1;
  if (sample_.valid) {
    const double ageMin = (clock_.NowEpoch() - sample_.epochSeconds) / 60.0;
    if (maxAge_ > 0 && ageMin > maxAge_) {
      if (!stale_) {
        log_.OnLog(L"[!] Dati G HUB di " + ShortName(profile.out) + L" vecchi di " + std::to_wstring(static_cast<int>(ageMin)) +
                   L" min (limite " + std::to_wstring(maxAge_) + L"): stato sconosciuto, non cambio nulla.");
        stale_ = true;
      }
    } else {
      if (stale_) { log_.OnLog(L"[+] Dati G HUB di " + ShortName(profile.out) + L" di nuovo freschi."); stale_ = false; }
      state = sample_.charging ? 1 : 0;
    }
  }
  if (state >= 0) lastKnown_ = state;

  if (state == 0) return {Link::Connected, L"in uso"};
  if (state == 1) return {Link::Disconnected, L"sulla base"};
  if (lastKnown_ == 0) return {Link::Connected, L"in uso (dati G HUB non aggiornati)"};
  if (lastKnown_ == 1) return {Link::Disconnected, L"sulla base (dati G HUB non aggiornati)"};
  return {Link::Unknown, L"in attesa dei dati di G HUB"};
}

std::unique_ptr<IConnectionStrategy> MakeStrategy(const Profile& profile, IDockSource& source, const IClock& clock, ILogSink& log, int maxAgeMinutes) {
  if (profile.dock.empty()) return std::make_unique<PresenceStrategy>();
  return std::make_unique<DockStrategy>(source, clock, log, maxAgeMinutes);
}

}  // namespace aas
