// Identificatori dei comandi: ogni widget interattivo ne ha uno, l'Application li registra (pattern Command).
#pragma once

namespace aas::ui {

enum Cmd : int {
  kPower = 101, kStartup, kStartMinimized, kNotify, kCloseMode, kMicSwitch,
  kSpeaker, kExtMic, kTab0, kTab1, kTab2, kProfOut, kProfMic, kProfDock, kDefault, kPoll, kAge,
  kDiagnose, kMinimize, kClose,
  kTrayOpen = 901, kTrayToggle, kTrayExit
};

}  // namespace aas::ui
