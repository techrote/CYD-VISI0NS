// Same FreeRTOS adapter, deliberately fake host kernel API. Not RTOS execution.
#include "platform.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#include <type_traits>
using namespace visions::double_index::platform;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"SYNC MODEL FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace visions::double_index::platform {
struct ConditionTestAccess {
  static unsigned active(Condition& c){unsigned n=0;for(const auto& w:c.waiters_)n+=w.waiting;return n;}
  static SemaphoreHandle_t semaphore(Condition& c,unsigned i){return c.waiters_[i].handle;}
};
}
template<class F>void eventually(F f){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(5);while(!f()){CHECK(std::chrono::steady_clock::now()<until);std::this_thread::yield();}}
struct Wake {Mutex* mutex;Condition* condition;bool* predicate;bool expectEmpty=false;};
void beforeTake(void* p){auto& w=*static_cast<Wake*>(p);LockGuard lock(*w.mutex);
  if(w.expectEmpty){auto sem=ConditionTestAccess::semaphore(*w.condition,0);std::lock_guard<std::mutex> guard(sem->mutex);CHECK(!sem->token);}
  *w.predicate=true;w.condition->notify_all();}
void beforeTakeAndStale(){
  Mutex mutex;Condition condition;bool ready=false;Wake wake{&mutex,&condition,&ready,true};
  for(unsigned i=0;i<100;++i){UniqueLock lock(mutex);ready=false;
    if(i%2)CHECK(xSemaphoreGive(ConditionTestAccess::semaphore(condition,0))==pdTRUE);
    mock_rtos::takeContext=&wake;mock_rtos::beforeBlockingTake=beforeTake;
    CHECK(condition.wait(lock,[&]{return ready;}));CHECK(ConditionTestAccess::active(condition)==0);
  }
  CHECK(mock_rtos::drainedTokens>=50);std::puts("SYNC MODEL PASS notify-before-take, stale-token drain and100 waiter reuses");
}
void spuriousWake(){
  Mutex mutex;Condition condition;bool ready=false,okay=false;const auto takes=mock_rtos::blockingTakes.load();
  std::thread waiter([&]{UniqueLock lock(mutex);okay=condition.wait(lock,[&]{return ready;});});
  eventually([&]{LockGuard lock(mutex);return ConditionTestAccess::active(condition)==1;});
  {LockGuard lock(mutex);condition.notify_all();}
  eventually([&]{return mock_rtos::blockingTakes.load()>=takes+2;});
  {LockGuard lock(mutex);ready=true;condition.notify_all();}waiter.join();CHECK(okay);
  std::puts("SYNC MODEL PASS spurious notification rechecks predicate under mutex");
}
void exhaustion(){
  Mutex mutex;Condition condition;bool ready=false;std::array<bool,4> results{};std::array<std::thread,4> threads;
  for(unsigned i=0;i<4;++i)threads[i]=std::thread([&,i]{UniqueLock lock(mutex);results[i]=condition.wait(lock,[&]{return ready;});});
  eventually([&]{LockGuard lock(mutex);return ConditionTestAccess::active(condition)==4;});
  {UniqueLock lock(mutex);CHECK(!condition.wait(lock,[&]{return ready;}));CHECK(ConditionTestAccess::active(condition)==4);
    ready=true;condition.notify_all();}
  for(auto& thread:threads)thread.join();for(bool okay:results)CHECK(okay);
  {LockGuard lock(mutex);CHECK(ConditionTestAccess::active(condition)==0);}
  std::puts("SYNC MODEL PASS fifth waiter rejects without unlocking/corrupting four live slots");
}
void workerFinalAccess(){
  std::atomic<unsigned> callbacks{0};auto entry=[](void* p){++*static_cast<std::atomic<unsigned>*>(p);};
  {Worker worker;mock_rtos::failStart=true;CHECK(!worker.start(entry,&callbacks)&&!worker.joinable()&&callbacks==0);}
  using Storage=typename std::aligned_storage<sizeof(Worker),alignof(Worker)>::type;Storage memory;
  Worker* worker=new(&memory)Worker;mock_rtos::completeBeforeReturn=true;
  CHECK(worker->start(entry,&callbacks)); // task finishes callback before handle publication.
  CHECK(mock_rtos::last&&mock_rtos::last->deleteEntered&&callbacks==1);
  CHECK(mock_rtos::requestedCore==0&&mock_rtos::requestedStack==8192&&mock_rtos::requestedPriority==1);
  worker->join();CHECK(!worker->joinable()&&worker->stackHighWater()==mock_rtos::hwmSentinel);
  worker->~Worker();std::memset(&memory,0xa5,sizeof(memory)); // owner object retires before mock idle cleanup.
  mock_rtos::cleanup(mock_rtos::last);mock_rtos::completeBeforeReturn=false;CHECK(callbacks==1);
  std::puts("SYNC MODEL PASS start failure/start-before-handle assignment, final owner access, separate deferred task cleanup; HWM is a test sentinel");
}
int main(){beforeTakeAndStale();spuriousWake();exhaustion();workerFinalAccess();CHECK(mock_rtos::liveSemaphores==0);
  std::puts("HOST KERNEL MODEL ONLY: no actual FreeRTOS scheduling, heap admission, stack HWM or physical result");}
