// Facade su Core Audio (WASAPI) + IPolicyConfig per leggere e cambiare i dispositivi audio.
// Senza stato: ogni chiamata crea e rilascia i suoi oggetti COM, quindi e' usabile da piu' thread
// (COM va inizializzato sul thread chiamante).
#pragma once
#include "core/Interfaces.h"

namespace aas::win {

class WasapiAudioService final : public IAudioService {
 public:
  std::vector<AudioDevice> Devices(Flow flow) override;
  String DefaultId(Flow flow) override;
  bool SetDefault(const String& deviceId) override;
};

}  // namespace aas::win
