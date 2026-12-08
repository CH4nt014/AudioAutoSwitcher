// Repository: impostazioni in %APPDATA%\AstroAutoSwitcher\settings.ini.
// Migra le versioni precedenti e importa la vecchia GHUB-AutoSwitch.config.json dello script.
#pragma once
#include "core/Interfaces.h"

namespace aas::win {

class IniSettingsRepository final : public ISettingsRepository {
 public:
  IniSettingsRepository(String iniPath, String exeDir) : ini_(std::move(iniPath)), exeDir_(std::move(exeDir)) {}
  Settings Load() override;
  void Save(const Settings& settings) override;

 private:
  String Get(const String& key, const wchar_t* def = L"") const;
  void Set(const String& key, const String& value) const;
  bool ImportLegacyJson(Settings& s) const;

  String ini_, exeDir_;
};

}  // namespace aas::win
