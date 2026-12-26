/* esa.c: a small S/390 in problem state (AMODE 24 and 31) with the calls to a later CMS
   that WASM/CMS makes: runs one TEXT. Usage: esa [-m MB] [-v] [-t file.bin=FN.FT ...]
   [-x file.txt=FN.FT] WASM.TEXT command line */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32;
typedef uint64_t u64; typedef int64_t s64;
static u8 *M; static u32 MS=64u<<20; static u8 *ok; /* pages that a program may touch */
static u32 R[16]; static u64 F[4]; static u32 pc,ipc; static int cc,am31,verb; static u64 ni,n31,nsw,hiacc;
static u32 AM=0xFFFFFF; static u32 pm;
static u8 e2a[256],a2e[256];
static char *svcn="";
static void die(const char*s,u32 a){ int i;
  fflush(stdout); fprintf(stderr,"\n*** %s %08X at %06X amode %d inst %02X%02X%02X%02X, %llu instructions\n",s,a,ipc,am31?31:24,M[ipc],M[ipc+1],M[ipc+2],M[ipc+3],(unsigned long long)ni);
  for(i=0;i<16;i++) fprintf(stderr,"R%-2d %08X%c",i,R[i],i%8==7?'\n':' '); exit(99);}
static inline u8*P(u32 a,u32 n){
  if(a>=MS||a+n>MS) die("address over the storage",a);
  if(!ok[a>>12]||!ok[(a+n-1)>>12]) die("storage not ours",a);
  if(a>>24) hiacc++;
  return M+a;}
#define g8(a) (*P(a,1))
static inline u32 g32(u32 a){u8*p=P(a,4);return (u32)p[0]<<24|p[1]<<16|p[2]<<8|p[3];}
static inline void p32(u32 a,u32 v){u8*p=P(a,4);p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
static inline s32 g16(u32 a){u8*p=P(a,2);return (int16_t)(p[0]<<8|p[1]);}
static inline void p16(u32 a,u32 v){u8*p=P(a,2);p[0]=v>>8;p[1]=v;}
static void amode(int x){ if(x!=am31) nsw++; am31=x; AM=x?0x7FFFFFFF:0xFFFFFF; }
/* ---- free storage: a map of doublewords, first fit from the top, as DMSFREE ---- */
typedef struct{u32 a,n;int gm;}Blk; static Blk B[20000]; static int nb;
static int hit(u32 a,u32 n){int i;for(i=0;i<nb;i++) if(a<B[i].a+B[i].n&&B[i].a<a+n) return i; return -1;}
static u32 lowlo=0x20000,lowhi=0xE00000,hilo=0x1300000,modlo,modhi;
static u32 getst(u32 n,int hi,int gm){
  u32 lo=hi?hilo:lowlo,to=hi?MS:lowhi,a; int i; n=(n+7)&~7u; if(!n||n>to-lo) return 0;
  if(gm) n=(n+4095)&~4095u;
  for(a=(to-n)&~7u;a>=lo;){ if(gm)a&=~4095u; if(!hi&&a<modhi&&modlo<a+n){if(n+lo>modlo)return 0;a=modlo-n;continue;}
    i=hit(a,n); if(i<0){B[nb].a=a;B[nb].n=n;B[nb++].gm=gm;
      for(i=a>>12;i<=(int)((a+n-1)>>12);i++) ok[i]=1; memset(M+a,0xA7,n); return a;}
    if(B[i].a<n+lo) return 0; a=(B[i].a-n)&~7u; }
  return 0;}
static int relst(u32 a,u32 n){ int i; u32 z,x,k; n=(n+7)&~7u; z=a+n;
  for(x=a;x<z;){ i=hit(x,8); if(i<0) return 4; x=B[i].a+B[i].n; }
  while((i=hit(a,n))>=0){ Blk b=B[i]; B[i]=B[--nb];
    if(a>b.a){B[nb]=b;B[nb++].n=a-b.a;} if(z<b.a+b.n){B[nb]=b;B[nb].a=z;B[nb++].n=b.a+b.n-z;} }
  if(a>>24){ memset(M+a,0xEE,n); for(k=a>>12;k<z>>12;k++) ok[k]=0; }
  return 0;}
/* ---- files: one disk, A ---- */
typedef struct{char id[17];int fm;u32 lr,n,cap;u8**r;u32*l;u32 rp,wp;}Fl; static Fl*fl[500];static int nf;
static Fl*ff(const u8*id){int i;for(i=0;i<nf;i++)if(fl[i]&&!memcmp(fl[i]->id,id,16))return fl[i];return 0;}
static Fl*fnew(const u8*id,int fm){Fl*f=calloc(1,sizeof*f);int i;memcpy(f->id,id,16);f->fm=fm;f->rp=f->wp=1;
  for(i=0;i<nf&&fl[i];i++); if(i==nf)nf++; fl[i]=f;return f;}
static void frec(Fl*f,u32 k,const u8*b,u32 n){ if(k>f->cap){f->cap=k*2+64;f->r=realloc(f->r,f->cap*sizeof(u8*));f->l=realloc(f->l,f->cap*4);}
  if(k>f->n)f->n=k; f->r[k-1]=malloc(n+1);memcpy(f->r[k-1],b,n);f->l[k-1]=n;if(n>f->lr)f->lr=n;}
static void toid(u8*id,const char*s){int i;const char*d=strchr(s,'.');memset(id,0x40,16);
  for(i=0;s+i<d&&i<8;i++)id[i]=a2e[(u8)(s[i]>='a'&&s[i]<='z'?s[i]-32:s[i])];
  for(i=0;d[1+i]&&i<8;i++)id[8+i]=a2e[(u8)(d[1+i]>='a'&&d[1+i]<='z'?d[1+i]-32:d[1+i])];}
static u8 u1(const char**p){ u8 c=*(*p)++; if((c==0xC2||c==0xC3)&&(**p&0xC0)==0x80) c=(c&3)<<6|(*(*p)++&63); return a2e[c]; }
static void addf(char*a,int txt){ char*q=strchr(a,'=');u8 id[16];FILE*f;u32 k=0;Fl*x; *q=0;toid(id,q+1);f=fopen(a,"rb");if(!f){perror(a);exit(2);}
  x=fnew(id,txt?0xE5:0xC6);
  if(txt){ char b[5000]; u8 o[5000]; while(fgets(b,sizeof b,f)){const char*p=b;int n=0;b[strcspn(b,"\r\n")]=0;while(*p)o[n++]=u1(&p);if(!n)o[n++]=0x40;frec(x,++k,o,n);} }
  else { u8 b[80];size_t n;while((n=fread(b,1,80,f))>0){memset(b+n,0,80-n);frec(x,++k,b,80);} }
  fclose(f);}
/* ---- the stack and the terminal ---- */
static u8*stk[5000];static int stl[5000],ns;
static void push(const u8*b,int n,int lifo){int i=lifo?0:ns;memmove(stk+i+1,stk+i,(ns-i)*sizeof*stk);memmove(stl+i+1,stl+i,(ns-i)*sizeof*stl);
  stk[i]=malloc(n+1);memcpy(stk[i],b,n);stl[i]=n;ns++;}
static void put(const u8*b,int n){int i;for(i=0;i<n;i++){u8 c=e2a[b[i]];if(c<128)putchar(c<32&&c!='\n'?'.':c);else{putchar(0xC0|c>>6);putchar(0x80|(c&63));}}}
static int tok(u32 a,const char*s){int i;for(i=0;i<8;i++)if(g8(a+i)!=a2e[(u8)(i<(int)strlen(s)?s[i]:' ')])return 0;return 1;}
static void nm(u32 a,char*o,int n){int i;for(i=0;i<n;i++)o[i]=e2a[M[a+i]];o[n]=0;}
#define FSTA 0x3000
static int state(u32 p){ Fl*f=0;int i;u8*q=P(p+8,18); u8 m=q[16];
  if(m!=0x5C&&m!=0x40&&m!=a2e['A']&&m!=a2e['*']) return 36;
  if(q[0]==a2e['*']&&q[8]==a2e['*']){for(i=0;i<nf;i++)if(fl[i]){f=fl[i];break;}} else f=ff(q);
  if(!f) return 28;
  memset(M+FSTA,0,64);memcpy(M+FSTA,f->id,16);p16(FSTA+16,0x1223);p16(FSTA+18,0x1900);p16(FSTA+20,f->wp);p16(FSTA+22,f->rp);
  M[FSTA+24]=a2e['A'];M[FSTA+25]=a2e['1'];p16(FSTA+26,f->n);M[FSTA+30]=f->fm;M[FSTA+31]=0;p32(FSTA+32,f->lr);p16(FSTA+36,1);p16(FSTA+38,0xF2F6);
  p32(p+28,FSTA);return 0;}
static int svc202(void){ u32 p=R[1]&0xFFFFFF; char c[9]; Fl*f; u32 i,k; nm(p,c,8);
  if(am31) die("SVC 202 in 31 bits",p);
  if(verb) {char x[19];nm(p+8,x,18);fprintf(stderr,"[202 %s %s]\n",c,x);}
#define IS(s) (!strncmp(c,s "        ",8))
  if(IS("STATE")||IS("STATEW")||IS("ESTATE")) return state(p);
  if(IS("RDBUF")){ u32 it=g16(p+26)&0xFFFF,b=g32(p+28)&0xFFFFFF,sz=g32(p+32),nr=g16(p+38)&0xFFFF,got=0; f=ff(M+p+8); if(!f)return 1;
    if(it)f->rp=it; if(!nr)nr=1; if(f->rp>f->n)return 12;
    if(f->fm==0xE5)nr=1;
    for(k=0;k<nr&&f->rp<=f->n;k++){ u32 n=f->l[f->rp-1]; if(got+n>sz){ if(k)break; memcpy(P(b,sz),f->r[f->rp-1],sz);f->rp++;p32(p+40,sz);return 8;}
      if(n)memcpy(P(b+got,n),f->r[f->rp-1],n);got+=n;f->rp++;}
    p32(p+40,got);return 0;}
  if(IS("WRBUF")){ u32 it=g16(p+26)&0xFFFF,b=g32(p+28)&0xFFFFFF,sz=g32(p+32),nr=g16(p+38)&0xFFFF; int fm=g8(p+36);
    f=ff(M+p+8); if(!f)f=fnew(M+p+8,fm==0xC6?0xC6:0xE5); if(it)f->wp=it; else if(f->wp<=f->n)f->wp=f->n+1; if(!nr)nr=1;
    for(k=0;k<nr;k++)frec(f,f->wp++,P(b+k*(sz/nr),sz/nr),sz/nr); return 0;}
  if(IS("FINIS")){ f=ff(M+p+8); if(f){f->rp=1;f->wp=f->n+1;} return f?0:6;}
  if(IS("POINT")){ f=ff(M+p+8); if(!f)return 1; if(g16(p+26))f->wp=g16(p+26)&0xFFFF; if(g16(p+28))f->rp=g16(p+28)&0xFFFF; return 0;}
  if(IS("ERASE")){ for(i=0;i<(u32)nf;i++)if(fl[i]&&!memcmp(fl[i]->id,M+p+8,16)){fl[i]=0;return 0;} return 28;}
  if(IS("RENAME")){ f=ff(M+p+8); if(!f)return 28; if(ff(M+p+32))return 24; memcpy(f->id,M+p+32,16);return 0;}
  if(IS("TYPLIN")){ u32 b=g32(p+8)&0xFFFFFF; put(P(b,1),g16(p+14)&0xFFFF); if(e2a[M[p+12]]=='B'&&!(0)){} fflush(stdout);
    k=g16(p+14)&0xFFFF; if(!k||M[b+k-1]!=0x15) putchar('\n'); return 0;}
  if(IS("WAITRD")){ u32 b=g32(p+8)&0xFFFFFF; int n; int di=e2a[M[p+13]]=='D';
    if(ns&&!di){n=stl[0];memcpy(P(b,130),stk[0],n);free(stk[0]);memmove(stk,stk+1,--ns*sizeof*stk);memmove(stl,stl+1,ns*sizeof*stl);}
    else { char l[400];const char*q=l;n=0;if(!fgets(l,300,stdin))*l=0;l[strcspn(l,"\n")]=0;while(*q)P(b,130)[n++]=u1(&q);}
    p16(p+14,n);return 0;}
  if(IS("ATTN")){ u32 b=g32(p+12); int n=b>>24; b&=0xFFFFFF; push(n?P(b,n):M,n,e2a[M[p+8]]=='L'); return 0;}
  if(IS("LISTFILE")){ int n=0; for(i=0;i<(u32)nf;i++)if(fl[i]){u8 b[24];memset(b,0x40,24);memcpy(b,fl[i]->id,8);memcpy(b+9,fl[i]->id+8,8);b[18]=a2e['A'];b[19]=a2e['1'];push(b,20,1);n++;} return n?0:28;}
  if(IS("CONWAIT")||IS("DESBUF")||IS("WAITT")) return 0;
  { char o[200]; u32 q=p; int n=0; while(M[q]!=0xFF&&n<150){nm(q,o+n,8);n+=8;q+=8;} o[n]=0; if(!am31){printf("[CMS: %s]\n",o);} }
  return -3; }
static void svc(int n){ u32 a;
  svcn="";
  switch(n){
  case 202: R[15]=svc202(); if(!g8(pc)) { a=g32(pc); if((s32)R[15]<0||R[15]) { if(a!=1&&a){pc=a;break;} } pc+=4; } break;
  case 203: { int h=g16(pc); int ab=h<0?-h:h; pc+=2; if(am31)die("SVC 203 in 31 bits",R[1]);
    if(ab&1){R[15]=relst(R[1]&0xFFFFFF,R[0]*8); if(R[15]&&verb)fprintf(stderr,"[FRET %X %X: not right]\n",R[1],R[0]*8);}
    else { a=getst(R[0]*8,0,0); if(verb)fprintf(stderr,"[FREE %d %X -> %X]\n",h,R[0]*8,a); R[1]=a; R[15]=a?0:1; } break; }
  case 120: { u32 o=R[15]&255; if(verb||1)fprintf(stderr,"[SVC 120 R15=%08X R0=%X R1=%X",R[15],R[0],R[1]);
    if(o&1){ R[15]=relst(R[1],R[0]); if(R[15])die("FREEMAIN of what is not ours",R[1]); }
    else { a=(o&0x30)==0x30?getst(R[0],1,1):0; if(!a)a=getst(R[0],0,1); if(!a&&o&2)die("ABEND 878",R[0]); R[1]=a; R[15]=a?0:4; }
    fprintf(stderr," -> %X rc %d]\n",R[1],R[15]); R[14]=0xDEADBEEF; R[0]=0xDEADBEEF; break; }
  default: die("SVC not known",n); } }
static int cmp(s64 a,s64 b){return a==b?0:a<b?1:2;}
static void add(int r,u32 b){s64 v=(s64)(s32)R[r]+(s32)b;R[r]=(u32)v;cc=v!=(s32)v?3:!v?0:v<0?1:2;}
static void sub(int r,u32 b){s64 v=(s64)(s32)R[r]-(s32)b;R[r]=(u32)v;cc=v!=(s32)v?3:!v?0:v<0?1:2;}
static void al(int r,u32 b){u64 v=(u64)R[r]+b;R[r]=(u32)v;cc=(v>>32?2:0)|(R[r]?1:0);}
static void sl(int r,u32 b){u64 v=(u64)R[r]+(u32)~b+1;R[r]=(u32)v;cc=(v>>32?2:0)|(R[r]?1:0);}
static void lg(int r,u32 v){R[r]=v;cc=v!=0;}
static void mul(int r,u32 b){s64 v=(s64)(s32)R[r+1]*(s32)b;R[r]=v>>32;R[r+1]=v;}
static void dvd(int r,u32 b){s64 v=(s64)((u64)R[r]<<32|R[r+1]),q;if(!b)die("divide",0);q=v/(s32)b;if(q!=(s32)q)die("divide overflow",b);R[r]=v%(s32)b;R[r+1]=q;}
static void link(int r){ R[r]=am31?pc|0x80000000u:pc|(u32)((pc-ipc)>>1)<<30|cc<<28|pm<<24; }
static u64 tkn,mreg,lastpc,lastop,pgch,pgk[4]; static u32 lpg,wfa; static int cls(u32 p){return p>=wfa>>12&&p<=(wfa+0x2300)>>12?0:p<0x400?1:2;} static u32 awj,wjr,wjf,wjok,wjbad,natlo=~0u,nathi; static u64 inat,idis; static u32 *hist,amc,amf; static u64 szs[2][4096],mis,misb; static u64 opc[256];
static void run(void){
 for(;;){
  u8*p; int op,r1,r2,x,b; u32 a,a2,v; ipc=pc; ni++; if(am31)n31++;
  if(pc==0xFF0) return;
  if(pc>>12!=lpg){int o=cls(lpg),n=cls(pc>>12);pgch++; pgk[o==0&&n==0?0:o==2&&n==2?1:(o==2&&n==0)||(o==0&&n==2)?2:3]++;lpg=pc>>12;} if(pc<0x400000)hist[pc>>1]++; else inat++;
  if(pc==awj){wjf=g32(R[1]&AM)&AM;wjr=R[14]&AM;} else if(pc==wjr&&wjr){wjr=0; if(R[15])wjok++; else {wjbad++;printf("no: function %u, %u units\n",g32(wjf+8),g32(wjf+16));}}
  if(M[pc]==0x47&&M[pc+1]==0xF1&&M[pc+2]==0xC0&&!M[pc+3])idis++; if(pc==amc||pc==amf){ u32 q=R[1]&AM,d,sr,n; int k=pc==amf; if(k){d=g32(q+4);sr=d;n=g32(q+12);}else{d=g32(q+4);sr=g32(q+12);n=g32(q+16);} szs[k][n>4095?4095:n]++; if(!k&&((d^sr)&3))mis+=1,misb+=n; }
  p=P(pc,2); op=p[0]; opc[op]++; if(lastop&&pc!=lastpc)tkn++; lastop=op==0x47||op==0x07||op==0x46||op==0x06||op==0x45||op==0x05||op==0x0D; lastpc=pc+(op<0x40?2:4); if(op==0x90||op==0x98)mreg+=((p[1]&15)-(p[1]>>4)&15)+1; r1=p[1]>>4; r2=p[1]&15;
  if(op<0x40){ pc=(pc+2)&AM;
   switch(op){
   case 0x04: cc=R[r1]>>28&3; pm=R[r1]>>24&15; break;
   case 0x05: a=R[r2]; link(r1); if(r2)pc=a&AM; break;
   case 0x06: a=R[r2]; if(--R[r1]&&r2)pc=a&AM; break;
   case 0x07: if(r2&&(r1<<cc&8))pc=R[r2]&AM; break;
   case 0x0A: svc(p[1]); break;
   case 0x0B: a=R[r2]; if(r1){ if(am31)R[r1]|=0x80000000u; else R[r1]&=0x7FFFFFFF; } if(r2){amode(a>>31);pc=a&AM;} break;
   case 0x0C: a=R[r2]; link(r1); if(!am31)R[r1]=pc; if(r2){amode(a>>31);pc=a&AM;} break;
   case 0x0D: a=R[r2]; R[r1]=am31?pc|0x80000000u:pc; if(r2)pc=a&AM; break;
   case 0x0E: { u32 d=R[r1]&AM,n=R[r1+1]&0xFFFFFF,s=R[r2]&AM,m=R[r2+1]&0xFFFFFF; u8 f=R[r2+1]>>24; u32 k=n<m?n:m;
     cc=n==m?0:n<m?1:2; if(k&&d>s&&d<s+k){cc=3;break;}
     if(k){memmove(P(d,k),P(s,k),k);} if(n>k)memset(P(d+k,n-k),f,n-k);
     for(a=d>>12;n&&a<=(d+n-1)>>12;a++)if(!ok[a])die("MVCL",a<<12);
     R[r1]=(d+n)&AM;R[r1+1]&=0xFF000000;R[r2]=(s+k)&AM;R[r2+1]-=k; break; }
   case 0x0F: { u32 d=R[r1]&AM,n=R[r1+1]&0xFFFFFF,s=R[r2]&AM,m=R[r2+1]&0xFFFFFF; u8 f=R[r2+1]>>24; cc=0;
     while(n||m){u8 y=n?g8(d):f,z=m?g8(s):f;if(y!=z){cc=y<z?1:2;break;}if(n)d++,n--;if(m)s++,m--;}
     R[r1]=d;R[r1+1]=(R[r1+1]&0xFF000000)|n;R[r2]=s;R[r2+1]=(R[r2+1]&0xFF000000)|m;break;}
   case 0x10: v=R[r2]; if((s32)v<0)v=-v; R[r1]=v;cc=!v?0:(s32)v<0?3:2;break;
   case 0x11: v=R[r2]; if((s32)v>0)v=-v; R[r1]=v;cc=v?1:0;break;
   case 0x12: R[r1]=R[r2]; cc=cmp((s32)R[r1],0); break;
   case 0x13: v=-R[r2]; R[r1]=v;cc=!v?0:v==0x80000000u?3:(s32)v<0?1:2;break;
   case 0x14: lg(r1,R[r1]&R[r2]);break; case 0x15: cc=cmp(R[r1],R[r2]);break;
   case 0x16: lg(r1,R[r1]|R[r2]);break; case 0x17: lg(r1,R[r1]^R[r2]);break;
   case 0x18: R[r1]=R[r2];break; case 0x19: cc=cmp((s32)R[r1],(s32)R[r2]);break;
   case 0x1A: add(r1,R[r2]);break; case 0x1B: sub(r1,R[r2]);break;
   case 0x1C: mul(r1,R[r2]);break; case 0x1D: dvd(r1,R[r2]);break;
   case 0x1E: al(r1,R[r2]);break; case 0x1F: sl(r1,R[r2]);break;
   case 0x28: F[r1/2]=F[r2/2];break;
   default: die("RR not known",op);}
   continue; }
  if(op<0xC0){ p=P(pc,4); x=r2; b=p[2]>>4; a2=(p[2]&15)<<8|p[3];
   a=a2+(b?R[b]:0); pc=(pc+4)&AM;
   if(op<0x80&&op!=0x71){ a=(a+(x?R[x]:0))&AM; }
   else if(op==0x71) a=(a+(x?R[x]:0))&AM; else if(op<0x88||op>0x8F) a&=AM;
   switch(op){
   case 0x40: p16(a,R[r1]);break; case 0x41: R[r1]=a;break; case 0x42: g8(a)=R[r1];break;
   case 0x43: R[r1]=(R[r1]&~255u)|g8(a);break;
   case 0x44: { u8 s[6],o; u32 t=pc; if(a&1)die("EX",a); memcpy(s,P(a,2),2); p=P(a,s[0]<0x40?2:s[0]<0xC0?4:6);
      if(s[0]<0xC0&&s[0]!=0x0A) die("EX of",s[0]); o=p[1]; if(r1)p[1]|=R[r1]; 
      if(s[0]==0x0A){svc(p[1]);p[1]=o;break;}
      pc=a; { u32 si=ipc; extern void ss(void); ss(); ipc=si; } p[1]=o; pc=t; break; }
   case 0x45: link(r1); pc=a;break;
   case 0x46: if(--R[r1])pc=a;break; case 0x47: if(r1<<cc&8)pc=a;break;
   case 0x48: R[r1]=g16(a);break; case 0x49: cc=cmp((s32)R[r1],g16(a));break;
   case 0x4A: add(r1,g16(a));break; case 0x4B: sub(r1,g16(a));break;
   case 0x4C: R[r1]=(s32)R[r1]*g16(a);break; case 0x4D: R[r1]=am31?pc|0x80000000u:pc;pc=a;break;
   case 0x4E: { s64 y=(s32)R[r1]; u64 d=0; int i,n=y<0; if(n)y=-y; for(i=1;i<16;i++){d|=(u64)(y%10)<<4*i;y/=10;} d|=n?13:12; p32(a,d>>32);p32(a+4,d);break;}
   case 0x4F: { u64 d=(u64)g32(a)<<32|g32(a+4); s64 y=0;int i; for(i=15;i>0;i--)y=y*10+(d>>4*i&15); if((d&15)==13||(d&15)==11)y=-y; R[r1]=y;break;}
   case 0x50: p32(a,R[r1]);break; case 0x54: lg(r1,R[r1]&g32(a));break; case 0x55: cc=cmp(R[r1],g32(a));break;
   case 0x56: lg(r1,R[r1]|g32(a));break; case 0x57: lg(r1,R[r1]^g32(a));break; case 0x58: R[r1]=g32(a);break;
   case 0x59: cc=cmp((s32)R[r1],(s32)g32(a));break; case 0x5A: add(r1,g32(a));break; case 0x5B: sub(r1,g32(a));break;
   case 0x5C: mul(r1,g32(a));break; case 0x5D: dvd(r1,g32(a));break; case 0x5E: al(r1,g32(a));break; case 0x5F: sl(r1,g32(a));break;
   case 0x60: p32(a,F[r1/2]>>32);p32(a+4,F[r1/2]);break; case 0x68: F[r1/2]=(u64)g32(a)<<32|g32(a+4);break;
   case 0x70: p32(a,F[r1/2]>>32);break; case 0x78: F[r1/2]=(F[r1/2]&0xFFFFFFFFu)|(u64)g32(a)<<32;break;
   case 0x83: { u32 c=a2; if(am31)die("DIAGNOSE in 31 bits",c);
      if(c==0){ static u8 id[40]; const char*s="VM/ESA  ";int i;for(i=0;i<40;i++)id[i]=i<8?a2e[(u8)s[i]]:0; memcpy(P(R[r1]&AM,40),id,40<(int)R[r2]?40:R[r2]); R[r2]-=40; }
      else if(c==0x60) R[r1]=MS;
      else if(c==0xC){ time_t t=time(0);struct tm*q=localtime(&t);char s[20];int i;u32 us=(u32)(ni/20);strftime(s,20,"%m/%d/%y%H:%M:%S",q);for(i=0;i<16;i++)P(R[r1]&AM,32)[i]=a2e[(u8)s[i]];p32((R[r1]&AM)+16,0);p32((R[r1]&AM)+20,us);p32((R[r1]&AM)+24,0);p32((R[r1]&AM)+28,us);}
      else if(c==8){ char s[300];int n=R[r2]&0xFFFFFF;nm(R[r1]&AM,s,n<250?n:250);printf("[CP: %s]\n",s); if(R[r2]>>30&1){R[r2+1]=0;} R[r2]=0; }
      else if(c==0x24){ R[r1]=0x9;R[r2]=0x80000000;cc=0; }
      else die("DIAGNOSE not known",c); break; }
   case 0x86: { u32 i=R[r1]+R[r2],k=R[r2|1]; R[r1]=i; if((s32)i>(s32)k)pc=a;break;}
   case 0x87: { u32 i=R[r1]+R[r2],k=R[r2|1]; R[r1]=i; if((s32)i<=(s32)k)pc=a;break;}
   case 0x88: a&=63;R[r1]=a>31?0:R[r1]>>a;break; case 0x89: a&=63;R[r1]=a>31?0:R[r1]<<a;break;
   case 0x8A: a&=63;R[r1]=(s32)R[r1]>>(a>31?31:a);cc=cmp((s32)R[r1],0);break;
   case 0x8B: { s64 y=(s32)R[r1];u32 s=R[r1]&0x80000000u;int o=0;a&=63;while(a--){if(((u32)y<<1^(u32)y)&0x80000000u&&((R[r1]<<1)&0x80000000u)!=s)o=1;R[r1]=(R[r1]<<1&0x7FFFFFFF)|s;y=(s32)R[r1];}cc=o?3:cmp((s32)R[r1],0);break;}
   case 0x8C: {u64 d=(u64)R[r1]<<32|R[r1+1];d>>=a&63;R[r1]=d>>32;R[r1+1]=d;break;}
   case 0x8D: {u64 d=(u64)R[r1]<<32|R[r1+1];d<<=a&63;R[r1]=d>>32;R[r1+1]=d;break;}
   case 0x8E: {s64 d=(s64)((u64)R[r1]<<32|R[r1+1]);d>>=a&63;R[r1]=d>>32;R[r1+1]=d;cc=cmp(d,0);break;}
   case 0x8F: {u64 d=(u64)R[r1]<<32|R[r1+1];u64 s=d&1ull<<63;d=(d<<(a&63)&~(1ull<<63))|s;R[r1]=d>>32;R[r1+1]=d;cc=cmp((s64)d,0);break;}
   case 0x90: for(x=r1;;x=(x+1)&15){p32(a,R[x]);a+=4;if(x==r2)break;}break;
   case 0x98: for(x=r1;;x=(x+1)&15){R[x]=g32(a);a+=4;if(x==r2)break;}break;
   case 0x91: { u8 y=g8(a),m=p[1];cc=!(y&m)?0:(y&m)==m?3:1;break;}
   case 0x92: g8(a)=p[1];break; case 0x94: cc=(g8(a)&=p[1])!=0;break; case 0x95: cc=cmp(g8(a),p[1]);break;
   case 0x96: cc=(g8(a)|=p[1])!=0;break; case 0x97: cc=(g8(a)^=p[1])!=0;break;
   case 0xB2: if(p[1]==0x05){struct timespec t;u64 k;clock_gettime(CLOCK_REALTIME,&t);k=((u64)(t.tv_sec+2208988800ull)*1000000+t.tv_nsec/1000)<<12;p32(a,k>>32);p32(a+4,k);cc=0;}
      else if(p[1]==0x22){R[p[3]>>4]=(R[p[3]>>4]&0xFFFFFF)|(u32)cc<<28|pm<<24;}
      else die("B2 not known",p[1]);break;
   case 0xBD: case 0xBE: case 0xBF: { int i,n=0,sh=24,k=0;v=0;
      for(i=8;i;i>>=1,sh-=8)if(r2&i){ if(op==0xBF){u8 y=g8(a+n);R[r1]=(R[r1]&~(255u<<sh))|(u32)y<<sh; if(y)k=k?k:(n==0&&y&128)?1:2;n++;}
        else if(op==0xBE)g8(a+n++)=R[r1]>>sh; else {u8 y=R[r1]>>sh,z=g8(a+n++);if(y!=z&&!k)k=y<z?1:2;} } 
      if(op!=0xBE){ cc=k; if(op==0xBF&&n&&g8(a)&128)cc=1; } break; }
   default: die("not known",op);}
   continue; }
  { extern void ss(void); ss(); }
 } }
void ss(void){ u8*p=P(pc,6),op=p[0];int l=p[1],b1=p[2]>>4,b2=p[4]>>4,i; u32 a=(((p[2]&15)<<8|p[3])+(b1?R[b1]:0))&AM,b=(((p[4]&15)<<8|p[5])+(b2?R[b2]:0))&AM;
  pc=(pc+6)&AM;
  switch(op){
  case 0xD1: for(i=0;i<=l;i++)g8(a+i)=(g8(a+i)&0xF0)|(g8(b+i)&15);break;
  case 0xD2: P(a,l+1);P(b,l+1);for(i=0;i<=l;i++)M[a+i]=M[b+i];break;
  case 0xD3: for(i=0;i<=l;i++)g8(a+i)=(g8(a+i)&15)|(g8(b+i)&0xF0);break;
  case 0xD4: cc=0;for(i=0;i<=l;i++)if(g8(a+i)&=g8(b+i))cc=1;break;
  case 0xD5: cc=0;for(i=0;i<=l;i++)if(g8(a+i)!=g8(b+i)){cc=g8(a+i)<g8(b+i)?1:2;break;}break;
  case 0xD6: cc=0;for(i=0;i<=l;i++)if(g8(a+i)|=g8(b+i))cc=1;break;
  case 0xD7: cc=0;for(i=0;i<=l;i++)if(g8(a+i)^=g8(b+i))cc=1;break;
  case 0xDC: for(i=0;i<=l;i++)g8(a+i)=g8((b+g8(a+i))&AM);break;
  case 0xDD: cc=0;for(i=0;i<=l;i++){u8 y=g8((b+g8(a+i))&AM);if(y){R[1]=am31?a+i:(R[1]&0xFF000000)|(a+i);R[2]=(R[2]&~255u)|y;cc=i==l?2:1;break;}}break;
  case 0xF3: { int l1=l>>4,l2=l&15,j=l2*2;g8(a+l1)=(g8(b+l2)>>4)|(g8(b+l2)<<4);for(i=l1-1;i>=0;i--){j--;g8(a+i)=0xF0|(j>=0?(g8(b+j/2)>>(j&1?0:4)&15):0);}break;}
  case 0xF2: { int l1=l>>4,l2=l&15,j=l2;u8 o[16]={0};int k=l1*2;o[l1]=(g8(b+j)>>4)|(g8(b+j)<<4);for(j--;j>=0&&k>0;j--){k--;o[k/2]|=(g8(b+j)&15)<<(k&1?0:4);}for(i=0;i<=l1;i++)g8(a+i)=o[i];break;}
  default: die("SS not known",op);} }
/* ---- the loader ---- */
static struct{char n[9];u32 a;}sy[4000];static int nsy;
static int fsy(char*n){int i;for(i=0;i<nsy;i++)if(!strcmp(sy[i].n,n))return i;return -1;}
static u32 load(char*file,u32 at){ FILE*f=fopen(file,"rb");static u8 t[4000000];int n,i,k,ps,entry=0;u32 end=at; if(!f){perror(file);exit(2);} n=fread(t,1,sizeof t,f)/80;
  modlo=at; for(ps=0;ps<2;ps++){ u32 es[600]={0};int skip[600]={0};char en[600][9];u32 base[600];end=at;
   for(i=0;i<n;i++){ u8*c=t+80*i;char ty[4];for(k=0;k<3;k++)ty[k]=e2a[c[1+k]];ty[3]=0;
    if(!strcmp(ty,"ESD")){int len=c[10]<<8|c[11],id=c[14]<<8|c[15];for(k=0;k<len;k+=16){u8*x=c+16+k;char nn[9];int j,tt=x[8]&15,s;for(j=0;j<8;j++)nn[j]=e2a[x[j]];nn[8]=0;
       u32 ad=x[9]<<16|x[10]<<8|x[11],ln=x[13]<<16|x[14]<<8|x[15];
       if(tt==1){ if(!ps&&fsy(nn)<0&&!skip[ln]){strcpy(sy[nsy].n,nn);sy[nsy++].a=es[ln]+ad-base[ln];} continue; }
       strcpy(en[id],nn); skip[id]=0; base[id]=ad;
       if(tt==0||tt==4){ s=tt==0?fsy(nn):-1; if(s>=0&&(!ps)) {skip[id]=1;es[id]=sy[s].a;} else {end=(end+7)&~7u; if(ps&&s>=0&&sy[s].a!=end){skip[id]=1;es[id]=sy[s].a;} else {if(!ps&&tt==0){strcpy(sy[nsy].n,nn);sy[nsy++].a=end;} es[id]=end;end+=ln;}} }
       else if(ps){ s=fsy(nn); es[id]=s<0?0:sy[s].a; if(s<0)fprintf(stderr,"unresolved %s\n",nn); base[id]=0; }
       id++; }}
    else if(!strcmp(ty,"TXT")&&ps){u32 ad=c[5]<<16|c[6]<<8|c[7];int len=c[10]<<8|c[11],id=c[14]<<8|c[15];if(!skip[id])memcpy(M+es[id]+ad-base[id],c+16,len);}
    else if(!strcmp(ty,"RLD")&&ps){int len=c[10]<<8|c[11];int r=0,pp=0,fg=0;u8*x=c+16;while(len>0){ if(!(fg&1)){r=x[0]<<8|x[1];pp=x[2]<<8|x[3];x+=4;len-=4;} fg=x[0];{u32 ad=x[1]<<16|x[2]<<8|x[3];int w=(fg>>2&3)+1;u32 q=es[pp]+ad-base[pp],v=0;
         if(!skip[pp]){for(k=0;k<w;k++)v=v<<8|M[q+k]; v+=(fg&2)?-(es[r]-base[r]):(es[r]-base[r]);for(k=w;k--;v>>=8)M[q+k]=v;}}x+=4;len-=4;}}
    else if(!strcmp(ty,"END")&&ps&&!entry&&c[5]!=0x40){int id=c[14]<<8|c[15];entry=es[id]+(c[5]<<16|c[6]<<8|c[7])-base[id];}
   }} modhi=(end+4095)&~4095u; for(i=at>>12;i<(int)(modhi>>12);i++)ok[i]=1; return entry; }
int main(int ac,char**av){ int i,k; u32 e,q; char line[300]="";
  { static const u8 t[256]={
#include "cp1047.h"
   }; for(i=0;i<256;i++)e2a[i]=t[i]; for(i=0;i<256;i++)a2e[e2a[i]]=i; }
  for(i=1;i<ac&&av[i][0]=='-';i++){ if(av[i][1]=='m')MS=atoi(av[++i])<<20; else if(av[i][1]=='v')verb=1; else if(av[i][1]=='t')addf(av[++i],0); else if(av[i][1]=='x')addf(av[++i],1); }
  M=calloc(1,MS+8);ok=calloc(1,(MS>>12)+1); if(MS<=0x1000000)hilo=MS;
  ok[0]=ok[1]=ok[2]=ok[3]=1; e=load(av[i++],0x200000); if(verb)fprintf(stderr,"entry %X end %X\n",e,modhi);
  for(k=i;k<ac;k++){strcat(line,k>i?" ":"");strcat(line,av[k]);}
  /* tokens at 2000, and the extended list at 2400 */
  q=0x2000; { const char*p=line;while(*p){int j=0;while(*p==' ')p++;memset(M+q,0x40,8);if(*p=='('||*p==')'){M[q]=a2e[(u8)*p++];q+=8;continue;}while(*p&&*p!=' '&&*p!='('&&*p!=')'){if(j<8)M[q+j++]=a2e[(u8)(*p>='a'&&*p<='z'?*p-32:*p)];p++;}q+=8;}memset(M+q,0xFF,8);}
  for(k=0;line[k];k++)M[0x2500+k]=a2e[(u8)line[k]];
  { char*b=strchr(line,' ');int n=strlen(line),c=b?b-line:n;int ar=b?c+1:n; p32(0x2400,0x2500);p32(0x2404,0x2500+ar);p32(0x2408,0x2500+n);p32(0x240C,0);}
  R[0]=0x2400;R[1]=0x2000|0x0B000000;R[13]=0x3400;R[14]=0xFF0;R[15]=R[12]=e;pc=e;
  hist=calloc(0x200000,4); wfa=sy[fsy("WFAST   ")].a; awj=fsy("WJIT    ")<0?0:sy[fsy("WJIT    ")].a; amc=sy[fsy("MCOPY   ")].a; amf=sy[fsy("MFILL   ")].a; run(); fflush(stdout);
  for(k=0;k<2;k++){u64 t=0,b=0,c=0;int j;for(j=0;j<4096;j++)t+=szs[k][j],b+=szs[k][j]*j;printf("%s: %llu calls, %llu bytes;",k?"fill":"copy",t,b);for(j=0;j<4096;j++){c=szs[k][j];if(c>t/40)printf(" %d:%llu",j,c);}printf("\n");} printf("not in step %llu, bytes %llu\n",mis,misb);
  printf("changes of page %.1fM: in WFAST %.1f, between code of 370 %.1f, from it to WFAST or back %.1f, with C %.1f\n",pgch/1e6,pgk[0]/1e6,pgk[1]/1e6,pgk[2]/1e6,pgk[3]/1e6);
  printf("translated %u, not %u; instructions of the 370 made %.0fM, interpreted ones %.1fM\n",wjok,wjbad,inat/1e6,idis/1e6);
  { FILE*f=fopen("opx.out","w"); int i; for(i=0;i<256;i++) fprintf(f,"%d %llu\n",i,opc[i]); fprintf(f,"t %llu\np %llu\nm %llu\n",tkn,pgch,mreg); fclose(f); }
  { FILE*f=fopen("prof.out","w"); int i; for(i=0;i<0x200000;i++) if(hist[i]) fprintf(f,"%X %u %02X%02X%02X%02X%02X%02X\n",i*2,hist[i],M[i*2],M[i*2+1],M[i*2+2],M[i*2+3],M[i*2+4],M[i*2+5]); fclose(f); f=fopen("mem.out","wb"); fwrite(M+0x200000,1,0x60000,f); fclose(f); f=fopen("syms.out","w"); for(i=0;i<nsy;i++)fprintf(f,"%X %s\n",sy[i].a,sy[i].n); fclose(f);}
  { u64 t=0; for(k=0;k<nb;k++)t+=B[k].n; fprintf(stderr,"rc %d; %llu instructions, %.1f%% in 31 bits, %llu changes, %llu accesses over 16 MB; left without giving back: %llu bytes in %d\n",(s32)R[15],(unsigned long long)ni,100.0*n31/ni,(unsigned long long)nsw,(unsigned long long)hiacc,(unsigned long long)t,nb);}
  return R[15]; }
