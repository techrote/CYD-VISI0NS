#pragma once

namespace async_display_kernel {
// Optional synchronous work sharing for engines with independent output rows.
// The callback reads an immutable source state and writes only [begin,end).
// Every row is visited exactly once; the call returns after all writes finish.
// No job/context pointer survives the call. Callbacks must not throw, allocate,
// recurse into this executor, submit display work or mutate shared input.
// An unavailable worker executes the same complete range on the caller.
class ComputeExecutor {
 public:
  using Function=void (*)(void* context,unsigned begin,unsigned end);
  virtual ~ComputeExecutor()=default;
  virtual void forRows(unsigned rows,Function function,void* context)=0;
};
} // namespace async_display_kernel
