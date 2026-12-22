/* WASM/CMS: reading the binary format */
#include <setjmp.h>
extern jmp_buf rjb;
extern u8 *rp, *re;
void rbad(char *s);
u32 r8(void);
u32 ru(void);
u32 rs(void);
W rs64(void);
u32 rf32(void);
u8 rvt(void);
u8 wgtype(Mod *m, u32 i, u8 *mut);
u32 wgtag(Mod *m, u32 i);
u8 wttype(Mod *m, u32 i);
