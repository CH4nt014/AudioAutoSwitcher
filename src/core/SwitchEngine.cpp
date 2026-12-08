#include "core/SwitchEngine.h"

#include <ctime>

#include "core/Text.h"

namespace aas {

namespace {
String Two(int v) { return (v < 10 ? L"0" : L"") + std::to_wstring(v); }
String Stamp() {
  std::time_t t = std::time(nullptr);
  const std::tm* lt = std::localtime(&t);
  return L"[" + Two(lt->tm_hour) + L":" + Two(lt->tm_min) + L":" + Two(lt->tm_sec) + L"] ";
}
}  // namespace

SwitchEngine::SwitchEngine(Settings settings, Deps deps, std::unique_ptr<ISelectionPolicy> policy)
    : settings_(std::move(settings)), deps_(deps), policy_(policy ? std::move(policy) : std::make_unique<PreferredHeadsetPolicy>()) {
  for (int i = 0; i < kMaxProfiles; i++)
    if (!settings_.profiles[i].Empty())
      strategies_[i] = MakeStrategy(settings_.profiles[i], deps_.dock, deps_.clock, deps_.observer, settings_.maxAgeMinutes);
}

// Una cuffia e' collegata se il suo dispositivo audio e' attivo e la strategia lo conferma.
SwitchEngine::Scan SwitchEngine::ScanProfiles(const std::vector<AudioDevice>& outputs) {
  Scan scan;
  for (int i = 0; i < kMaxProfiles; i++) {
    const Profile& p = settings_.profiles[i];
    if (p.Empty()) continue;
    const Reading r = strategies_[i]->Evaluate(p, FindDevice(outputs, p.out));
    if (r.link == Link::Connected) scan.mask |= 1u << i;
    if (r.link == Link::Unknown) scan.waiting = true;
    scan.report += (scan.report.empty() ? L"" : L"  -  ") + ShortName(p.out) + L": " + r.detail;
  }
  return scan;
}

Target SwitchEngine::Tick() {
  const auto outputs = deps_.audio.Devices(Flow::Render);
  const Scan scan = ScanProfiles(outputs);
  const Target next = policy_->Choose({scan.mask, scan.waiting, settings_.DefaultIndex(), applied_});

  const EngineStatus status{next, scan.mask};
  if (!statusSent_ || !(status == status_)) { status_ = status; statusSent_ = true; deps_.observer.OnStatus(status); }

  if (next.kind != Target::Kind::Waiting && next != applied_) Apply(next, outputs);
  return next;
}

String SwitchEngine::Diagnose() {
  const Scan scan = ScanProfiles(deps_.audio.Devices(Flow::Render));
  if (scan.report.empty()) return L"[!] Nessuna cuffia configurata.";
  return Stamp() + L"Test: " + scan.report + (scan.mask ? L"" : L"  -  nessuna cuffia attiva: altoparlanti");
}

// Imposta i dispositivi solo se Windows non l'ha gia' fatto.
void SwitchEngine::SetDefaults(const String& output, const String& mic, const String& label) {
  AudioDevice dev;
  if (!FindDevice(deps_.audio.Devices(Flow::Render), output, &dev))
    deps_.observer.OnLog(Stamp() + L"[!] Uscita '" + ShortName(output) + L"' non disponibile.");
  else if (deps_.audio.DefaultId(Flow::Render) != dev.id)
    deps_.observer.OnLog(Stamp() + (deps_.audio.SetDefault(dev.id) ? L">>> " + label + L": audio -> " + ShortName(output)
                                                                    : L"[!] Impossibile impostare '" + ShortName(output) + L"'."));

  if (!settings_.switchMic || mic.empty()) return;
  if (!FindDevice(deps_.audio.Devices(Flow::Capture), mic, &dev))
    deps_.observer.OnLog(Stamp() + L"[!] Microfono '" + ShortName(mic) + L"' non disponibile.");
  else if (deps_.audio.DefaultId(Flow::Capture) != dev.id)
    deps_.observer.OnLog(Stamp() + (deps_.audio.SetDefault(dev.id) ? L">>> " + label + L": microfono -> " + ShortName(mic)
                                                                    : L"[!] Impossibile impostare '" + ShortName(mic) + L"'."));
}

// La notifica dipende dal cambio di stato, non da chi ha spostato il dispositivo (Windows puo' averlo gia' fatto).
void SwitchEngine::Apply(Target next, const std::vector<AudioDevice>& outputs) {
  const bool first = applied_.kind == Target::Kind::Unset;
  const bool toHeadset = next.kind == Target::Kind::Headset;
  const auto inputs = deps_.audio.Devices(Flow::Capture);
  const String defaultOut = deps_.audio.DefaultId(Flow::Render), defaultMic = deps_.audio.DefaultId(Flow::Capture);

  const String& newOut = toHeadset ? settings_.profiles[next.index].out : settings_.speaker;
  const String& newMic = toHeadset ? settings_.profiles[next.index].mic : settings_.externalMic;
  SetDefaults(newOut, newMic, toHeadset ? ShortName(newOut) : L"ALTOPARLANTI");

  SwitchEvent ev;
  ev.newIsHeadset = toHeadset;
  ev.newOutput = ResolveName(outputs, newOut);
  bool show = true;
  if (first) {   // al primo avvio "prima" = il predefinito di Windows; si avvisa solo se e' davvero diverso
    AudioDevice target;
    FindDevice(outputs, newOut, &target);
    ev.oldOutput = NameById(outputs, defaultOut);
    show = defaultOut != target.id;
    for (const auto& p : settings_.profiles) if (NameMatches(ev.oldOutput, p.out)) ev.oldIsHeadset = true;
  } else {
    const bool wasHeadset = applied_.kind == Target::Kind::Headset;
    ev.oldIsHeadset = wasHeadset;
    ev.oldOutput = ResolveName(outputs, wasHeadset ? settings_.profiles[applied_.index].out : settings_.speaker);
  }

  if (settings_.switchMic && !newMic.empty()) {
    ev.newMic = ResolveName(inputs, newMic);
    String prevMic;
    if (!first) prevMic = applied_.kind == Target::Kind::Headset ? settings_.profiles[applied_.index].mic : settings_.externalMic;
    ev.oldMic = !prevMic.empty() ? ResolveName(inputs, prevMic) : NameById(inputs, defaultMic);
    if (ev.oldMic == ev.newMic) { ev.oldMic.clear(); ev.newMic.clear(); }
  }

  applied_ = next;
  if (show && ev.oldOutput != ev.newOutput) deps_.observer.OnSwitch(ev);
}

}  // namespace aas
