// Utilita' di testo e di confronto nomi dispositivo (portabili).
#pragma once
#include <vector>

#include "core/Model.h"

namespace aas {

String ToLower(String s);
String ShortName(const String& name);        // "Headset Earphone (Xbox Wireless Headset)" -> "Xbox Wireless Headset"
String BatteryName(const String& key);       // "battery/a50/percentage" -> "A50"

// Nome configurato (anche parziale) contro nome reale: prima uguaglianza, poi sottostringa, senza distinzione di maiuscole.
bool NameMatches(const String& fullName, const String& configured);
bool FindDevice(const std::vector<AudioDevice>& list, const String& configured, AudioDevice* found = nullptr);
String ResolveName(const std::vector<AudioDevice>& list, const String& configured);   // nome reale, o quello configurato se non trovato
String NameById(const std::vector<AudioDevice>& list, const String& id);

}  // namespace aas
