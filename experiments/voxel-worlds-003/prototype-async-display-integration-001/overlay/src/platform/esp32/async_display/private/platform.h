#pragma once
#if defined(DOUBLE_INDEX_FREERTOS)
#include "platform_freertos.h"
#else
#include "platform_host.h"
#endif
namespace async_display_kernel::double_index::platform {
class LockGuard {
 public:explicit LockGuard(Mutex& mutex):mutex_(mutex){mutex_.lock();}~LockGuard(){mutex_.unlock();}
  LockGuard(const LockGuard&)=delete;
 private:Mutex& mutex_;
};
class UniqueLock {
 public:explicit UniqueLock(Mutex& mutex):mutex_(mutex){mutex_.lock();}~UniqueLock(){if(owns_)mutex_.unlock();}
  void lock(){mutex_.lock();owns_=true;}void unlock(){owns_=false;mutex_.unlock();}
  UniqueLock(const UniqueLock&)=delete;
 private:Mutex& mutex_;bool owns_=true;
};
}
