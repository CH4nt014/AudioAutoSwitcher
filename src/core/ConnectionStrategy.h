// Strategy: come capire se una cuffia wireless e' collegata.
//  - PresenceStrategy: basta che il suo dispositivo audio sia attivo (Bluetooth, Xbox...).
//  - DockStrategy:     il dispositivo audio c'e' sempre (base/dongle USB), quindi si usa lo stato
//                      "sulla base / in uso" letto da G HUB.
#pragma once
#include <memory>

#include "core/Interfaces.h"

namespace aas {

enum class Link { Disconnected, Connected, Unknown };

struct Reading {
  Link link = Link::Disconnected;
  String detail;   // testo per la diagnostica
};

class IConnectionStrategy {
 public:
  virtual ~IConnectionStrategy() = default;
  virtual Reading Evaluate(const Profile& profile, bool devicePresent) = 0;
};

class PresenceStrategy final : public IConnectionStrategy {
 public:
  Reading Evaluate(const Profile& profile, bool devicePresent) override;
};

class DockStrategy final : public IConnectionStrategy {
 public:
  DockStrategy(IDockSource& source, const IClock& clock, ILogSink& log, int maxAgeMinutes)
      : source_(source), clock_(clock), log_(log), maxAge_(maxAgeMinutes) {}
  Reading Evaluate(const Profile& profile, bool devicePresent) override;

 private:
  IDockSource& source_;
  const IClock& clock_;
  ILogSink& log_;
  int maxAge_;
  unsigned long long signature_ = ~0ULL;
  DockSample sample_;
  int lastKnown_ = -1;   // 1 sulla base, 0 in uso, -1 mai noto
  bool stale_ = false;
};

// Factory: sceglie la strategia giusta per il profilo.
std::unique_ptr<IConnectionStrategy> MakeStrategy(const Profile& profile, IDockSource& source, const IClock& clock, ILogSink& log, int maxAgeMinutes);

}  // namespace aas
