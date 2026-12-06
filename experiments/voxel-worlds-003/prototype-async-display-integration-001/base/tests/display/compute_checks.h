#pragma once
#include "visions/compute.h"
#include <array>
#include <atomic>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace visions::display::test {
inline void requireCompute(bool condition,const char* check,unsigned rows,unsigned index=0) {
  if(condition)return;
  std::fprintf(stderr,"FAIL compute %s: rows=%u index=%u\n",check,rows,index);std::abort();
}
inline void qualifyComputeCase(ComputeExecutor& executor,unsigned rows,bool worker,unsigned salt=911) {
  constexpr unsigned Capacity=257;
  constexpr uint32_t Guard=0xb47d91e3u;
  struct Fixture {
    std::array<uint32_t,Capacity+2> source{},output{};
    std::array<std::atomic<unsigned>,Capacity> visits{};
    std::atomic<unsigned> calls{0},worker_calls{0};
    std::thread::id caller=std::this_thread::get_id();
    unsigned rows=0,salt=0;
  } fixture;
  requireCompute(rows<=Capacity,"fixture capacity",rows);
  fixture.rows=rows;fixture.salt=salt;
  for(unsigned i=0;i<fixture.source.size();++i)fixture.source[i]=i*1597334677u+salt;
  fixture.output.fill(Guard);
  for(auto& visit:fixture.visits)visit.store(0,std::memory_order_relaxed);
  executor.forRows(rows,[](void* context,unsigned begin,unsigned end) {
    auto& f=*static_cast<Fixture*>(context);
    requireCompute(begin<end&&end<=f.rows,"nonempty bounded range",f.rows,begin);
    f.calls.fetch_add(1,std::memory_order_relaxed);
    if(std::this_thread::get_id()!=f.caller)f.worker_calls.fetch_add(1,std::memory_order_relaxed);
    for(unsigned row=begin;row<end;++row) {
      f.output[row+1]=f.source[row+1]*1664525u+f.source[row?row-1:f.rows]*1013904223u+f.salt;
      f.visits[row].fetch_add(1,std::memory_order_relaxed);
    }
  },&fixture);
  const bool dispatched=worker&&rows>1;
  requireCompute(fixture.calls.load()==(rows?(dispatched?2u:1u):0u),"call count",rows);
  requireCompute(fixture.worker_calls.load()==(dispatched?1u:0u),"worker ownership",rows);
  for(unsigned i=0;i<fixture.source.size();++i)
    requireCompute(fixture.source[i]==i*1597334677u+salt,"immutable input",rows,i);
  requireCompute(fixture.output[0]==Guard,"prefix guard",rows);
  for(unsigned row=0;row<rows;++row) {
    const uint32_t expected=fixture.source[row+1]*1664525u+fixture.source[row?row-1:rows]*1013904223u+salt;
    requireCompute(fixture.output[row+1]==expected,"completed output",rows,row);
    requireCompute(fixture.visits[row].load()==1,"exactly once",rows,row);
  }
  for(unsigned i=rows+1;i<fixture.output.size();++i)
    requireCompute(fixture.output[i]==Guard,"suffix guard",rows,i);
  for(unsigned row=rows;row<Capacity;++row)
    requireCompute(fixture.visits[row].load()==0,"untouched row",rows,row);
}
inline void qualifyComputeRanges(ComputeExecutor& executor,bool worker) {
  for(unsigned rows:{0u,1u,2u,3u,7u,8u,31u,64u,257u})qualifyComputeCase(executor,rows,worker);
  // A range-only callback checks split arithmetic at the unsigned limit without
  // allocating an impossible UINT_MAX-element output surface.
  struct Ranges {
    std::array<unsigned,2> begin{},end{};
    std::atomic<unsigned> calls{0};
  } ranges;
  executor.forRows(UINT_MAX,[](void* context,unsigned begin,unsigned end) {
    auto& r=*static_cast<Ranges*>(context);
    requireCompute(begin<end,"limit range",UINT_MAX);
    const unsigned slot=begin?1u:0u;r.begin[slot]=begin;r.end[slot]=end;
    r.calls.fetch_add(1,std::memory_order_relaxed);
  },&ranges);
  const unsigned split=UINT_MAX/2u+UINT_MAX%2u;
  requireCompute(ranges.calls.load()==(worker?2u:1u),"limit call count",UINT_MAX);
  requireCompute(ranges.begin[0]==0&&ranges.end[0]==(worker?split:UINT_MAX),"limit caller range",UINT_MAX);
  if(worker)requireCompute(ranges.begin[1]==split&&ranges.end[1]==UINT_MAX,"limit worker range",UINT_MAX);
  executor.forRows(0,nullptr,nullptr);
  executor.forRows(UINT_MAX,nullptr,nullptr);
}
} // namespace visions::display::test
