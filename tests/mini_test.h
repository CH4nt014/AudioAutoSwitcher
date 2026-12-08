// Mini framework di test (nessuna dipendenza esterna).
#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace mt {
struct Case { const char* name; std::function<void()> fn; };
inline std::vector<Case>& Registry() { static std::vector<Case> r; return r; }
inline int& Failures() { static int f = 0; return f; }
struct Reg { Reg(const char* n, std::function<void()> f) { Registry().push_back({n, std::move(f)}); } };
inline int RunAll() {
  int failed = 0;
  for (auto& c : Registry()) {
    Failures() = 0; c.fn();
    std::printf("%s %s\n", Failures() ? "FAIL" : "ok  ", c.name);
    failed += Failures() ? 1 : 0;
  }
  std::printf("\n%zu test, %d falliti\n", Registry().size(), failed);
  return failed ? 1 : 0;
}
}  // namespace mt

#define TEST(name) static void name(); static mt::Reg reg_##name(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) { std::printf("  CHECK fallito %s:%d: %s\n", __FILE__, __LINE__, #cond); mt::Failures()++; } } while (0)
#define CHECK_EQ(a, b) do { if (!((a) == (b))) { std::printf("  CHECK_EQ fallito %s:%d: %s != %s\n", __FILE__, __LINE__, #a, #b); mt::Failures()++; } } while (0)
