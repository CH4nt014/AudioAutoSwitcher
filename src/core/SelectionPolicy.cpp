#include "core/SelectionPolicy.h"

namespace aas {

namespace {
int Count(unsigned m) { int n = 0; for (; m; m >>= 1) n += m & 1; return n; }
int First(unsigned m) { for (int i = 0; i < 32; i++) if ((m >> i) & 1) return i; return -1; }
bool Has(unsigned m, int i) { return i >= 0 && i < 32 && ((m >> i) & 1); }
}  // namespace

Target PreferredHeadsetPolicy::Choose(const SelectionInput& in) const {
  if (in.connected == 0) return in.waiting ? Target::Waiting() : Target::Speakers();
  if (Count(in.connected) == 1) return Target::Headset(First(in.connected));
  if (Has(in.connected, in.preferred)) return Target::Headset(in.preferred);
  if (in.previous.kind == Target::Kind::Headset && Has(in.connected, in.previous.index)) return in.previous;
  return Target::Headset(First(in.connected));
}

}  // namespace aas
