#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
// Bounded production two-tile scheduler, shared with native ownership checks.
namespace vl { namespace vcr {
struct WorkTimes {uint32_t main_us=0,worker_us=0,join_us=0,dispatches=0;};
struct TileTimes {
 uint32_t raster_us=0,main_us=0,worker_us=0,join_us=0,submit_us=0,wait_us=0,ownership_us=0;
 uint32_t dispatches=0,submissions=0,generated_pixels=0,transmitted_pixels=0;
 bool completed=false;
};
struct TileOps {
 void *context=nullptr;
 uint64_t (*now)(void *)=nullptr;
 // Immutable source, exclusively owned destination. All workers must join.
 WorkTimes (*render)(void *,uint16_t *,int y,int rows)=nullptr;
 bool (*begin)(void *)=nullptr;
 // Success borrows pixels, optionally swapping them. Rejection borrows none.
 bool (*submit)(void *,uint16_t *,int y,int rows)=nullptr;
 // wait releases the borrow even when reporting an I/O error.
 bool (*wait)(void *)=nullptr;
 void (*end)(void *)=nullptr;
};
inline bool storageOverlaps(const void *a,const void *b,size_t bytes) {
 const uintptr_t aa=reinterpret_cast<uintptr_t>(a),bb=reinterpret_cast<uintptr_t>(b);
 return aa<=bb?bb-aa<bytes:aa-bb<bytes;
}
inline TileTimes renderTiles(uint16_t *first,uint16_t *second,size_t capacity_pixels,
                            int width,int height,int rows,bool display,const TileOps &ops) {
 TileTimes out;
 if(!first||!second||!ops.now||!ops.render||width<=0||width>320||height<=0||height>240||
    rows<=0||rows>16||rows>height||(reinterpret_cast<uintptr_t>(first)&3U)||
    (reinterpret_cast<uintptr_t>(second)&3U)||(capacity_pixels&1U)||
    capacity_pixels>std::numeric_limits<size_t>::max()/sizeof(uint16_t)||
    static_cast<size_t>(width)>capacity_pixels/static_cast<size_t>(rows)||
    storageOverlaps(first,second,capacity_pixels*sizeof(uint16_t))||
    (display&&(!ops.begin||!ops.submit||!ops.wait||!ops.end)))return out;
 if(display&&!ops.begin(ops.context))return out;
 uint16_t *tiles[2]={first,second};unsigned next=0;bool pending=false,okay=true;uint64_t submitted=0;
 auto drain=[&]() {
  if(!pending)return true;
  const uint64_t before=ops.now(ops.context);const bool success=ops.wait(ops.context);
  const uint64_t after=ops.now(ops.context);
  out.wait_us+=static_cast<uint32_t>(after-before);
  // Observed buffer borrow overlaps raster; not an SPI interrupt timestamp.
  out.ownership_us+=static_cast<uint32_t>(after-submitted);pending=false;return success;
 };
 for(int y=0;y<height&&okay;y+=rows) {
  const int count=height-y<rows?height-y:rows;uint16_t *tile=tiles[next];
  const uint64_t before=ops.now(ops.context);const WorkTimes work=ops.render(ops.context,tile,y,count);
  out.raster_us+=static_cast<uint32_t>(ops.now(ops.context)-before);
  out.main_us+=work.main_us;out.worker_us+=work.worker_us;out.join_us+=work.join_us;
  out.dispatches+=work.dispatches;out.generated_pixels+=static_cast<uint32_t>(width*count);
  if(display) {
   // Previous DMA owns only the peer tile; all row jobs have already joined.
   okay=drain();if(!okay)break;
   submitted=ops.now(ops.context);okay=ops.submit(ops.context,tile,y,count);
   out.submit_us+=static_cast<uint32_t>(ops.now(ops.context)-submitted);if(!okay)break;
   pending=true;++out.submissions;out.transmitted_pixels+=static_cast<uint32_t>(width*count);
  }
  next^=1U;
 }
 const bool drained=drain();if(display)ops.end(ops.context);out.completed=okay&&drained;return out;
}
}}
