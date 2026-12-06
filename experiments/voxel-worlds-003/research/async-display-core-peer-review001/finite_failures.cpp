// Independent finite-failure checks using the author's real bridged-Sink test
// fixture; production source remains unchanged. No target/serial operation.
#define main frozen_primary_suite_not_reexecuted
#include "../../prototype-async-display-001/tests/test_display.cpp"
#undef main

static bool fillOne(void*,unsigned i,Packet& packet){
  packet.count=1;packet.palette=palette(1);packet.revision=i+1;
  packet.frames[0].frame=i;packet.frames[0].params={.5f,.5f};return true;
}
struct FailedProducer {
  std::mutex mutex;std::condition_variable changed;bool entered=false,released=false;
  static bool hook(void* pointer){auto& self=*static_cast<FailedProducer*>(pointer);
    std::unique_lock<std::mutex> lock(self.mutex);self.entered=true;self.changed.notify_all();
    self.changed.wait(lock,[&]{return self.released;});return false;}
  void await(){std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return entered;});}
  void release(){{std::lock_guard<std::mutex> lock(mutex);released=true;}changed.notify_all();}
};
int main(){
  unsigned checked=0;
  {Storage memory;Session session;Palette p=palette(1);CHECK(session.begin(memory.start(p,0,0)));Sink sink;
    auto fail=[](void*,unsigned,Packet&){return false;};auto result=runFinite(session,sink,2,fail,nullptr);
    CHECK(!result.completed&&result.stopped&&result.displayed_frames==0&&result.actor.accepted_jobs==0);
    CHECK(result.finite_failure==FiniteFailure::Fill&&result.failure==Failure::None);memory.guards();++checked;}
  {Storage memory;Session session;Palette p=palette(1);CHECK(session.begin(memory.start(p,0,0)));Sink sink;
    auto failSecond=[](void* p,unsigned i,Packet& packet){return i==0&&fillOne(p,i,packet);};
    auto result=runFinite(session,sink,2,failSecond,nullptr);
    CHECK(!result.completed&&result.stopped&&result.displayed_frames==1&&result.actor.completed_contexts==1);
    CHECK(result.last_displayed_sequence==0&&result.last_displayed_scene_frame==0&&result.final_prepared_sequence==1&&result.final_prepared_scene_frame==1);
    CHECK(result.finite_failure==FiniteFailure::Fill&&result.failure==Failure::None);memory.guards();++checked;}
  {Storage memory;Session session;Palette p=palette(1);CHECK(session.begin(memory.start(p,0,0)));Sink sink;
    auto empty=[](void*,unsigned,Packet& packet){packet.count=0;packet.palette=palette(1);return true;};
    auto result=runFinite(session,sink,1,empty,nullptr);CHECK(!result.completed&&result.stopped&&result.displayed_frames==0&&result.actor.accepted_jobs==0);
    CHECK(result.finite_failure==FiniteFailure::Submit&&result.failure==Failure::None);memory.guards();++checked;}
  {Storage memory;Session session;Palette p=palette(1);CHECK(session.begin(memory.start(p,0,0)));Sink sink;sink.fail_wait=15;
    auto result=runFinite(session,sink,1,fillOne,nullptr);CHECK(!result.completed&&result.stopped&&result.displayed_frames==0&&result.actor.completed_contexts==1);
    CHECK(result.finite_failure==FiniteFailure::PresentOrAdvance&&result.failure==Failure::Present);
    CHECK(!sink.borrowed&&!sink.prepared&&!sink.frame&&!session.active());memory.guards();++checked;}
  {Storage memory;Session session;Palette p=palette(1);FailedProducer producer;
    CHECK(session.begin(memory.start(p,0,0),{FailedProducer::hook,&producer}));Sink sink;
    sink.waiting=[&](unsigned n){if(n==15){producer.await();producer.release();}};
    auto result=runFinite(session,sink,1,fillOne,nullptr);
    CHECK(!result.completed&&result.stopped&&result.displayed_frames==1&&result.last_displayed_sequence==0);
    CHECK(result.actor.accepted_jobs==1&&result.actor.completed_contexts==0&&result.actor.failed);
    CHECK(result.finite_failure==FiniteFailure::PresentOrAdvance&&result.failure==Failure::Wait);
    CHECK(!sink.borrowed&&!sink.prepared&&!sink.frame&&!session.active());memory.guards();++checked;}
  std::printf("PASS independent finite failure cases=%u: fill-before/after-display, invalid submit, final-wait failure, producer failure after valid front; counters/stages survive joined stop. Hardware NOT RUN\n",checked);
}
