#pragma once
#include <cstddef>
#include <cstdint>
namespace vl {
constexpr int kOilFlowWidth=320,kOilFlowHeight=240;
constexpr unsigned kOilFlowPresetCount=3;
enum class OilFlowVariant : unsigned { Reference=0, Exact=1, Fast=2, Rich=3 };
constexpr unsigned kOilFlowVariantCount=4;
// Owner-directed portable reconstruction of CyberSand swirl/eddy/contour
// appearance. Original integer noise realization, no material simulation.
// Presets: marbled-film, broad-slick, fine-eddies; nominal 30Hz tick.
// Reference/Exact/Rich: two 16-bit fields at4px; Fast at8px intentionally
// approximates the fields. No RGB framebuffer, PSRAM or S3 dependency.
// Legacy calls auto-prepare serial Reference. Calls must not overlap.
void prepareOilFlow(uint32_t frame,unsigned preset);
void renderOilFlow(uint16_t* dst,int x0,int y0,int width,int rows,uint32_t frame,unsigned preset);
const char* oilFlowPresetName(unsigned preset);
const char* oilFlowVariantName(OilFlowVariant variant);
size_t oilFlowStateBytes();
size_t oilFlowActiveGridBytes();
size_t oilFlowReservedGridBytes();
const char* oilFlowLastError();
// Single owner: begin, disjoint row jobs, join, finish, immutable raster.
// begin returns true if work is needed, false on cache hit or rejection.
// Model-size transitions allocate transactionally; failure preserves the old
// model. There is no per-frame allocation. Require matches() for the requested
// identity, not prepared() alone. Never begin/finish while a worker is active.
// Row workers own disjoint half-open ranges. finish rejects missing rows.
bool beginOilFlow(uint32_t frame,unsigned preset,OilFlowVariant variant);
unsigned oilFlowGridRows();
void prepareOilFlowRows(unsigned begin,unsigned end);
bool finishOilFlow();
bool oilFlowPrepared();
bool oilFlowMatches(uint32_t frame,unsigned preset,OilFlowVariant variant);
// Native-endian RGB565; invalid rectangle or unfinished frame is a no-op.
// Pure read: simultaneous raster calls are allowed with disjoint output.
void renderOilFlowPrepared(uint16_t* dst,int x0,int y0,int width,int rows);
void prepareOilFlowVariant(uint32_t frame,unsigned preset,OilFlowVariant variant);
#if defined(VL_OIL_TEST_ALLOCATOR)
void oilFlowTestFailNextAllocation();
#endif
}
