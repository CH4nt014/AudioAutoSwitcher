#pragma once
#include <ctime>

#include "core/Interfaces.h"

namespace aas {
class SystemClock final : public IClock {
 public:
  double NowEpoch() const override { return static_cast<double>(std::time(nullptr)); }
};
}  // namespace aas
