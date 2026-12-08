#include "win/RegistryStartup.h"

#include <windows.h>

namespace aas::win {

namespace {
const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kApprovedKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
const wchar_t* kValue = L"AstroAutoSwitcher";
}  // namespace

bool RegistryStartup::IsEnabled() {
  return RegGetValueW(HKEY_CURRENT_USER, kRunKey, kValue, RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
}

void RegistryStartup::Apply(bool enabled, bool minimized) {
  HKEY k;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
  if (enabled) {
    const String cmd = L"\"" + exe_ + L"\"" + (minimized ? L" --tray" : L"");
    RegSetValueExW(k, kValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()), static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
  } else {
    RegDeleteValueW(k, kValue);
  }
  RegCloseKey(k);

  HKEY a;   // se l'utente l'aveva disattivata da Gestione attivita', la riabilita
  if (enabled && RegOpenKeyExW(HKEY_CURRENT_USER, kApprovedKey, 0, KEY_SET_VALUE, &a) == ERROR_SUCCESS) {
    RegDeleteValueW(a, kValue);
    RegCloseKey(a);
  }
}

void RegistryStartup::RemoveLegacyTasks() {
  for (const wchar_t* name : {L"Logitech GHUB AutoSwitch", L"Astro A50 AutoSwitch"}) {
    String cmd = L"schtasks.exe /Delete /TN \"" + String(name) + L"\" /F";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
    }
  }
}

}  // namespace aas::win
