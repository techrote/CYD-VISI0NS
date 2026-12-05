#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <new>
#include <thread>
namespace async_display_kernel::double_index::platform {
using ThreadId=std::thread::id;
inline ThreadId currentThread(){return std::this_thread::get_id();}
inline bool beginOnDisplayCore(){return true;}
inline bool displayOwner(ThreadId){return true;} // host tests deliberately transfer presentation ownership.
inline bool admitStorage(const void*,size_t){return true;} // mapped allocation ownership is a caller contract.
inline void pause(){std::this_thread::yield();}
class Mutex {
 public:Mutex()=default;Mutex(const Mutex&)=delete;Mutex& operator=(const Mutex&)=delete;
  void lock(){mutex_.lock();}void unlock(){mutex_.unlock();}bool valid()const{return true;}
 private:std::mutex mutex_;
};
class Condition {
 public:Condition()=default;Condition(const Condition&)=delete;Condition& operator=(const Condition&)=delete;
  template<class Lock,class Predicate>bool wait(Lock& lock,Predicate predicate){const bool fail=failWait_;failWait_=false;if(fail&&!predicate())return false;condition_.wait(lock,predicate);return true;}
  void notify_all(){condition_.notify_all();}bool valid()const{return true;}
  static void failNextWait(){failWait_=true;}
 private:std::condition_variable_any condition_;inline static thread_local bool failWait_=false;
};
class Worker {
 public:using Entry=void(*)(void*);
  bool start(Entry entry,void* context){if(failStart_.exchange(false))return false;
    try{thread_=std::thread([=]{entry(context);});return true;}catch(...){return false;}}
  bool joinable()const{return thread_.joinable();}void join(){thread_.join();}
  void observeStack(){}size_t stackHighWater()const{return 0;}
  static void failNextStart(){failStart_=true;}
 private:std::thread thread_;inline static std::atomic<bool> failStart_{false};
};
inline void afterJob(){std::this_thread::yield();}
template<class F>bool guarded(F function){try{return function();}catch(...){return false;}}
template<class T>T* create(){try{return new(std::nothrow)T;}catch(...){return nullptr;}}
template<class T>void destroy(T* pointer){delete pointer;}
} // namespace
