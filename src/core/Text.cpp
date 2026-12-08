#include "core/Text.h"

#include <cwctype>

namespace aas {

String ToLower(String s) {
  for (auto& c : s) c = static_cast<wchar_t>(std::towlower(c));
  return s;
}

String ShortName(const String& n) {
  if (n.empty() || n.back() != L')') return n;
  int depth = 0;
  for (size_t i = n.size(); i-- > 0;) {   // cerca la parentesi che chiude l'ultima, gestendo le annidate
    if (n[i] == L')') depth++;
    else if (n[i] == L'(' && --depth == 0) return i + 1 < n.size() - 1 ? n.substr(i + 1, n.size() - i - 2) : n;
  }
  return n;
}

String BatteryName(const String& key) {
  const String prefix = L"battery/", suffix = L"/percentage";
  String n = key;
  if (n.compare(0, prefix.size(), prefix) == 0) n = n.substr(prefix.size());
  if (n.size() >= suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0) n.resize(n.size() - suffix.size());
  bool startOfWord = true;
  for (auto& c : n) {
    if (c == L'_' || c == L'-' || c == L'/') { c = L' '; startOfWord = true; }
    else { if (startOfWord) c = static_cast<wchar_t>(std::towupper(c)); startOfWord = false; }
  }
  return n;
}

bool NameMatches(const String& fullName, const String& configured) {
  if (configured.empty()) return false;
  const String f = ToLower(fullName), n = ToLower(configured);
  return f == n || f.find(n) != String::npos;
}

bool FindDevice(const std::vector<AudioDevice>& list, const String& configured, AudioDevice* found) {
  if (configured.empty()) return false;
  const String n = ToLower(configured);
  for (const auto& d : list) if (ToLower(d.name) == n) { if (found) *found = d; return true; }
  for (const auto& d : list) if (ToLower(d.name).find(n) != String::npos) { if (found) *found = d; return true; }
  return false;
}

String ResolveName(const std::vector<AudioDevice>& list, const String& configured) {
  AudioDevice d;
  return FindDevice(list, configured, &d) ? d.name : configured;
}

String NameById(const std::vector<AudioDevice>& list, const String& id) {
  for (const auto& d : list) if (d.id == id) return d.name;
  return {};
}

}  // namespace aas
