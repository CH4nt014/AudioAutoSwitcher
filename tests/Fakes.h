// Implementazioni finte delle interfacce del nucleo, per testare il motore senza Windows.
#pragma once
#include <map>

#include "core/Interfaces.h"

namespace fake {
using namespace aas;

class Audio : public IAudioService {
 public:
  std::vector<AudioDevice> render, capture;
  String defaultRender, defaultCapture;
  int setCalls = 0;

  std::vector<AudioDevice> Devices(Flow f) override { return f == Flow::Render ? render : capture; }
  String DefaultId(Flow f) override { return f == Flow::Render ? defaultRender : defaultCapture; }
  bool SetDefault(const String& id) override {
    for (auto& d : render) if (d.id == id) { defaultRender = id; setCalls++; return true; }
    for (auto& d : capture) if (d.id == id) { defaultCapture = id; setCalls++; return true; }
    return false;
  }
  void Remove(const String& id) { for (auto it = render.begin(); it != render.end();) it = it->id == id ? render.erase(it) : it + 1; }
};

class Dock : public IDockSource {
 public:
  unsigned long long sig = 1;
  std::map<String, DockSample> samples;
  unsigned long long Signature() override { return sig; }
  DockSample Latest(const String& key) override { auto it = samples.find(key); return it == samples.end() ? DockSample{} : it->second; }
  std::vector<String> BatteryKeys() override { std::vector<String> k; for (auto& s : samples) k.push_back(s.first); return k; }
  void Set(const String& key, double t, bool charging) { samples[key] = {true, t, charging}; sig++; }
};

class Clock : public IClock {
 public:
  double now = 1000000;
  double NowEpoch() const override { return now; }
};

class Observer : public IEngineObserver {
 public:
  std::vector<String> logs;
  std::vector<EngineStatus> statuses;
  std::vector<SwitchEvent> switches;
  void OnLog(const String& l) override { logs.push_back(l); }
  void OnStatus(const EngineStatus& s) override { statuses.push_back(s); }
  void OnSwitch(const SwitchEvent& e) override { switches.push_back(e); }
};
}  // namespace fake
