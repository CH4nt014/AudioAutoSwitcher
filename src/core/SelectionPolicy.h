// Strategy: come scegliere dove mandare l'audio in base alle cuffie collegate.
#pragma once
#include "core/Model.h"

namespace aas {

struct SelectionInput {
  unsigned connected = 0;   // maschera di bit delle cuffie collegate
  bool waiting = false;     // almeno una cuffia ha stato sconosciuto
  int preferred = -1;       // cuffia predefinita (indice) o -1
  Target previous;          // scelta precedente
};

class ISelectionPolicy {
 public:
  virtual ~ISelectionPolicy() = default;
  virtual Target Choose(const SelectionInput& in) const = 0;
};

// Nessuna cuffia: altoparlanti (o attesa dati). Una sola: quella. Piu' cuffie: la predefinita,
// altrimenti resta su quella gia' in uso, altrimenti la prima.
class PreferredHeadsetPolicy final : public ISelectionPolicy {
 public:
  Target Choose(const SelectionInput& in) const override;
};

}  // namespace aas
