#pragma once
#include <windows.h>

namespace aas::win {

// Garantisce una sola istanza dell'app (mutex con nome).
class SingleInstance {
 public:
  explicit SingleInstance(const wchar_t* name) : mutex_(CreateMutexW(nullptr, TRUE, name)), first_(GetLastError() != ERROR_ALREADY_EXISTS) {}
  ~SingleInstance() { if (mutex_) CloseHandle(mutex_); }
  SingleInstance(const SingleInstance&) = delete;
  SingleInstance& operator=(const SingleInstance&) = delete;
  bool IsFirst() const { return first_; }

 private:
  HANDLE mutex_;
  bool first_;
};

}  // namespace aas::win
