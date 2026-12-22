/* ooRexx on WASM/CMS: what its WebAssembly layer lets a host say
   (common/platform/hosted/SysWasmHost.hpp), linked into rexx.wasm */
#include <stddef.h>
/* 16 MB for everything: a new thread's stack, not 8 MB */
size_t orxWasmThreadStackSize(size_t requested)
{ return requested > 262144 ? 262144 : requested; }
/* the first word of PARSE SOURCE */
const char *orxWasmPlatformName(void) { return "CMS"; }
