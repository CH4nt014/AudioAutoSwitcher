#include "win/GHubDatabase.h"

#include <windows.h>

#include "ghub/GHubParser.h"
#include "win/WinUtil.h"

namespace aas::win {

namespace {
const wchar_t* kFiles[] = {L"\\settings.db", L"\\settings.db-wal"};
}

String GHubDatabase::DirectoryPath() { return EnvVar(L"LOCALAPPDATA") + L"\\LGHUB"; }

// Dimensione + data dei due file: evita di rileggere database grandi quando non e' cambiato nulla.
unsigned long long GHubDatabase::Signature() {
  unsigned long long sig = 0;
  for (const wchar_t* f : kFiles) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (GetFileAttributesExW((DirectoryPath() + f).c_str(), GetFileExInfoStandard, &d))
      sig = sig * 1000003ULL + ((static_cast<unsigned long long>(d.nFileSizeHigh) << 32) | d.nFileSizeLow) +
            ((static_cast<unsigned long long>(d.ftLastWriteTime.dwHighDateTime) << 32) | d.ftLastWriteTime.dwLowDateTime);
  }
  return sig;
}

DockSample GHubDatabase::Latest(const String& batteryKey) {
  std::vector<ghub::Sample> samples;
  int rank = 0;
  for (const wchar_t* f : kFiles) ghub::ExtractSamples(ReadFileShared(DirectoryPath() + f), Narrow(batteryKey), ++rank, samples);
  ghub::Sample best;
  if (!ghub::Latest(samples, best)) return {};
  return {true, best.time, best.charging};
}

std::vector<String> GHubDatabase::BatteryKeys() {
  std::set<std::string> keys;
  for (const wchar_t* f : kFiles) ghub::ExtractBatteryKeys(ReadFileShared(DirectoryPath() + f), keys);
  std::vector<String> result;
  for (const auto& k : keys) result.push_back(Widen(k));
  return result;
}

}  // namespace aas::win
