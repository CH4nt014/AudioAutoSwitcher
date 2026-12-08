#include "Fakes.h"
#include "core/SwitchEngine.h"
#include "mini_test.h"

using namespace aas;

namespace {
struct Rig {
  fake::Audio audio; fake::Dock dock; fake::Clock clock; fake::Observer obs;
  Settings s;
  Rig() {
    audio.render = {{L"spk", L"Speakers (Realtek)"}};
    audio.capture = {{L"mic0", L"Microphone (Realtek)"}};
    audio.defaultRender = L"spk"; audio.defaultCapture = L"mic0";
    s.speaker = L"Speakers (Realtek)"; s.externalMic = L"Microphone (Realtek)";
    s.profiles[0] = {L"Xbox Wireless Headset", L"Xbox Wireless Headset", L""};
  }
  void ConnectXbox() { audio.render.push_back({L"xb", L"Headset Earphone (Xbox Wireless Headset)"}); audio.capture.push_back({L"xbm", L"Headset Microphone (Xbox Wireless Headset)"}); }
  void AddA50(bool micToo = false) {
    audio.render.push_back({L"a50", L"Speakers (Astro A50 Game)"});
    if (micToo) audio.capture.push_back({L"a50m", L"Microphone (Astro A50 Voice)"});
    s.profiles[1] = {L"Astro A50 Game", micToo ? L"Astro A50 Voice" : L"", L"battery/a50/percentage"};
  }
  SwitchEngine Make() { return SwitchEngine(s, {audio, dock, clock, obs}); }
};
}  // namespace

TEST(no_headset_connected_uses_speakers) {
  Rig r; auto e = r.Make();
  CHECK(e.Tick() == Target::Speakers());
  CHECK(r.obs.switches.empty());           // gia' sugli altoparlanti: nessun avviso al primo avvio
  CHECK_EQ(r.audio.setCalls, 0);
}

TEST(presence_headset_switches_audio_and_notifies) {
  Rig r; auto e = r.Make(); e.Tick();
  r.ConnectXbox();
  CHECK(e.Tick() == Target::Headset(0));
  CHECK_EQ(r.audio.defaultRender, String(L"xb"));
  CHECK_EQ(r.obs.switches.size(), 1u);
  CHECK(r.obs.switches[0].newIsHeadset);
  CHECK(r.obs.switches[0].oldOutput == L"Speakers (Realtek)");
  CHECK(r.obs.switches[0].newOutput == L"Headset Earphone (Xbox Wireless Headset)");
}

TEST(notifies_even_when_windows_already_switched) {   // regressione: la notifica usciva solo per le Astro
  Rig r; auto e = r.Make(); e.Tick();
  r.ConnectXbox(); r.audio.defaultRender = L"xb";      // Windows sposta l'audio da solo
  e.Tick();
  CHECK_EQ(r.audio.setCalls, 0);
  CHECK_EQ(r.obs.switches.size(), 1u);
  CHECK(r.obs.switches[0].oldOutput == L"Speakers (Realtek)");
}

TEST(disconnect_returns_to_speakers) {
  Rig r; r.ConnectXbox(); auto e = r.Make(); e.Tick();
  r.audio.Remove(L"xb");
  CHECK(e.Tick() == Target::Speakers());
  CHECK_EQ(r.audio.defaultRender, String(L"spk"));
  CHECK(r.obs.switches.back().oldIsHeadset);
}

TEST(dock_headset_follows_charging_flag) {
  Rig r; r.s.profiles[0] = Profile{}; r.AddA50(); r.dock.Set(L"battery/a50/percentage", r.clock.now - 10, true);
  auto e = r.Make();
  CHECK(e.Tick() == Target::Speakers());                 // sulla base
  r.dock.Set(L"battery/a50/percentage", r.clock.now - 5, false);
  CHECK(e.Tick() == Target::Headset(1));                 // in uso
  CHECK_EQ(r.audio.defaultRender, String(L"a50"));
}

TEST(dock_unknown_waits_without_touching_audio) {
  Rig r; r.s.profiles[0] = Profile{}; r.AddA50();
  auto e = r.Make();
  CHECK(e.Tick() == Target::Waiting());
  CHECK_EQ(r.audio.setCalls, 0);
}

TEST(dock_stale_data_keeps_last_known_state) {
  Rig r; r.s.profiles[0] = Profile{}; r.AddA50(); r.dock.Set(L"battery/a50/percentage", r.clock.now - 5, false);
  auto e = r.Make();
  CHECK(e.Tick() == Target::Headset(1));
  r.clock.now += 3600;                                   // il dato diventa vecchio di un'ora (limite 10 min)
  CHECK(e.Tick() == Target::Headset(1));                 // mantiene l'ultimo stato noto
  bool warned = false; for (auto& l : r.obs.logs) if (l.find(L"vecchi") != String::npos) warned = true;
  CHECK(warned);
}

TEST(multiple_headsets_use_preferred) {
  Rig r; r.ConnectXbox(); r.AddA50(); r.dock.Set(L"battery/a50/percentage", r.clock.now - 5, false);
  r.s.defaultProfile = 1;
  auto e = r.Make();
  CHECK(e.Tick() == Target::Headset(1));
  Rig q; q.ConnectXbox(); q.AddA50(); q.dock.Set(L"battery/a50/percentage", q.clock.now - 5, false);
  q.s.defaultProfile = 0; auto e2 = q.Make();
  CHECK(e2.Tick() == Target::Headset(0));
}

TEST(microphone_follows_active_headset_and_reports_it) {
  Rig r; r.s.switchMic = true; auto e = r.Make(); e.Tick();
  r.ConnectXbox(); e.Tick();
  CHECK_EQ(r.audio.defaultCapture, String(L"xbm"));
  CHECK(!r.obs.switches.empty());
  CHECK(r.obs.switches.back().newMic == L"Headset Microphone (Xbox Wireless Headset)");
  CHECK(r.obs.switches.back().oldMic == L"Microphone (Realtek)");
}

TEST(status_is_published_only_on_change) {
  Rig r; auto e = r.Make(); e.Tick(); e.Tick(); e.Tick();
  CHECK_EQ(r.obs.statuses.size(), 1u);
  r.ConnectXbox(); e.Tick();
  CHECK_EQ(r.obs.statuses.size(), 2u);
  CHECK_EQ(r.obs.statuses.back().connectedMask, 1u);
}

TEST(diagnose_reports_every_profile) {
  Rig r; r.AddA50(); r.dock.Set(L"battery/a50/percentage", r.clock.now - 5, true);
  auto e = r.Make();
  const String d = e.Diagnose();
  CHECK(d.find(L"Xbox Wireless Headset: non rilevate") != String::npos);
  CHECK(d.find(L"sulla base") != String::npos);
}

TEST(settings_helpers) {
  Settings s; CHECK(!s.IsValid());
  s.speaker = L"x"; CHECK(!s.IsValid());
  s.profiles[2].out = L"y"; CHECK(s.IsValid()); CHECK_EQ(s.DefaultIndex(), 2); CHECK_EQ(s.ConfiguredCount(), 1);
}
