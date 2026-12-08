#include "win/IniSettingsRepository.h"

#include <windows.h>

#include <algorithm>

#include "ghub/GHubParser.h"
#include "win/WinUtil.h"

namespace aas::win {

String IniSettingsRepository::Get(const String& key, const wchar_t* def) const {
  wchar_t buf[1024];
  GetPrivateProfileStringW(L"app", key.c_str(), def, buf, 1024, ini_.c_str());
  return buf;
}

void IniSettingsRepository::Set(const String& key, const String& value) const {
  WritePrivateProfileStringW(L"app", key.c_str(), value.c_str(), ini_.c_str());
}

Settings IniSettingsRepository::Load() {
  Settings s;
  s.speaker = Get(L"Speaker");
  s.externalMic = Get(L"ExtMic");
  s.switchMic = Get(L"Mic", L"0") == L"1";
  s.defaultProfile = std::clamp(_wtoi(Get(L"Default", L"0").c_str()), 0, kMaxProfiles - 1);
  s.pollSeconds = std::clamp(_wtoi(Get(L"Poll", L"1").c_str()), 1, 10);
  s.maxAgeMinutes = std::clamp(_wtoi(Get(L"Age", L"10").c_str()), 0, 60);
  for (int i = 0; i < kMaxProfiles; i++) {
    const String k = L"P" + std::to_wstring(i);
    s.profiles[i] = {Get(k + L"Out"), Get(k + L"Mic"), Get(k + L"Dock")};
  }
  s.prefs.closeToTray = Get(L"closeMode", L"0") != L"1";
  s.prefs.startMinimized = Get(L"trayStart", L"1") == L"1";
  s.prefs.notifications = Get(L"notify", L"1") == L"1";
  s.prefs.engineEnabled = Get(L"engine", L"1") == L"1";

  if (s.profiles[0].Empty() && !Get(L"Headset").empty()) {   // migrazione dalla versione a una sola cuffia
    s.profiles[0] = {Get(L"Headset"), Get(L"HsMic"), Get(L"Battery")};
    Save(s);
  }
  if (!s.IsValid() && ImportLegacyJson(s)) Save(s);
  return s;
}

void IniSettingsRepository::Save(const Settings& s) {
  Set(L"Speaker", s.speaker); Set(L"ExtMic", s.externalMic); Set(L"Mic", s.switchMic ? L"1" : L"0");
  Set(L"Poll", std::to_wstring(s.pollSeconds)); Set(L"Age", std::to_wstring(s.maxAgeMinutes)); Set(L"Default", std::to_wstring(s.defaultProfile));
  for (int i = 0; i < kMaxProfiles; i++) {
    const String k = L"P" + std::to_wstring(i);
    Set(k + L"Out", s.profiles[i].out); Set(k + L"Mic", s.profiles[i].mic); Set(k + L"Dock", s.profiles[i].dock);
  }
  Set(L"closeMode", s.prefs.closeToTray ? L"0" : L"1"); Set(L"trayStart", s.prefs.startMinimized ? L"1" : L"0");
  Set(L"notify", s.prefs.notifications ? L"1" : L"0"); Set(L"engine", s.prefs.engineEnabled ? L"1" : L"0");
}

// Importa GHUB-AutoSwitch.config.json (accanto all'exe o nella cartella usata da una versione precedente) come "cuffie 1".
bool IniSettingsRepository::ImportLegacyJson(Settings& s) const {
  for (const String& dir : {exeDir_, Get(L"dir")}) {
    if (dir.empty()) continue;
    for (const wchar_t* name : {L"\\GHUB-AutoSwitch.config.json", L"\\A50-AutoSwitch.config.json"}) {
      const String path = dir + name;
      if (!FileExists(path)) continue;
      std::string text = ReadFileShared(path);
      if (text.size() > 2 && static_cast<unsigned char>(text[0]) == 0xEF) text.erase(0, 3);   // BOM UTF-8
      auto get = [&](const char* key) { std::string v; return ghub::JsonGet(text, key, v) ? Widen(v) : String(); };
      Settings t = s;
      t.speaker = get("SpeakerName"); t.externalMic = get("ExternalMicName"); t.switchMic = get("SwitchMicrophone") == L"true";
      t.profiles[0] = {get("HeadsetName"), get("HeadsetMicName"), get("BatteryKey")};
      t.pollSeconds = std::clamp(_wtoi(get("PollSeconds").c_str()), 1, 10);
      const String age = get("MaxSampleAgeMinutes");
      t.maxAgeMinutes = age.empty() ? 10 : std::clamp(_wtoi(age.c_str()), 0, 60);
      if (t.IsValid()) { s = t; return true; }
    }
  }
  return false;
}

}  // namespace aas::win
