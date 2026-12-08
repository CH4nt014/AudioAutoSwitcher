// Piccole utilita' Windows condivise dai moduli di src/win.
#pragma once
#include <string>

#include "core/Model.h"

namespace aas::win {

String Widen(const std::string& utf8);
std::string Narrow(const String& text);
bool FileExists(const String& path);
std::string ReadFileShared(const String& path);   // legge anche file aperti in scrittura da altri (G HUB)
String ExePath();
String ParentDir(const String& path);
String EnvVar(const wchar_t* name);

}  // namespace aas::win
