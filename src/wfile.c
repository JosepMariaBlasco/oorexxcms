/* WASM/CMS: files. A program sees one directory, "/", with the disks
   inside: /a/hello.rex is HELLO REX A, and /hello.rex is HELLO REX on the
   first disk that has it (a new one goes to A). A file is read whole
   when it is opened and written when it is closed.
   A name with a blank is a fileid, as in the REXX of CMS: "Sample DATA A"
   is that file, in small letters. A path is always in capitals */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "wasm.h"
#include "wfile.h"
#if ('A' & 255) == 0xC1
#define CMS 1
#include <cmssys.h>
#else
#define CMS 0
#include <dirent.h>
#endif
#define RECMAX 65535
#define NBIN 24
static char btype[NBIN][9] = { "WASM", "IMG", "MODULE", "TEXT", "TXTLIB",
    "MACLIB", "LOADLIB", "BIN", "ORX", "ZIP" };
static int nbt = 10;
static Node *nodes, *kept;               /* open; the last one asked for */
Fil fils[NFIL];
int wup(int c)                            /* EBCDIC has holes */
{
    static char l[] = "abcdefghijklmnopqrstuvwxyz",
                u[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char *p = c ? strchr(l, c) : 0;
    return p ? u[p - l] : c;
}
/* not memcmp: with a length that is a constant, GCC 3.2.3 may say that
   they are the same when the first one is higher (R15 is not set) */
static int differ(char *a, char *b, int n)
{ for (; n; n--) if (*a++ != *b++) return 1; return 0; }
/* in a path, only what is the same in every EBCDIC: not $, # or @ */
static int okch(int c)
{
    static char s[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-_:";
    return c && strchr(s, c) != 0;
}
static int okid(int c)                   /* in a fileid */
{ return c && (okch(wup(c)) || strchr("$#@", c)); }
/* 1: a path can say it. 0: only a fileid. -1: neither */
int wispth(char *id)
{
    int i, n, r = 1;
    for (i = 0; i < 16; i += 8) {
        for (n = 8; n && id[i + n - 1] == ' '; n--) ;
        if (!n) return -1;
        while (n--) {
            if (!okid((u8)id[i + n])) return -1;
            if (!okch((u8)id[i + n])) r = 0;
        }
    }
    return r;
}
void wbinty(char *s)                     /* one more binary type */
{
    int i;
    if (nbt == NBIN || !*s) return;
    for (i = 0; i < 8 && s[i]; i++) btype[nbt][i] = (char)wup(s[i]);
    btype[nbt++][i] = 0;
}
static int isbin(char *id)
{
    char b[9]; int i;
    memcpy(b, id + 8, 8);
    for (i = 8; i && b[i - 1] == ' '; i--) ;
    b[i] = 0;
    for (i = 0; i < nbt; i++) if (!strcmp(b, btype[i])) return 1;
    return 0;
}

/* ---- the system ---- */
#if CMS
static int bcd(int x) { return ((x >> 4) & 15) * 10 + (x & 15); }
static u32 secs(int y, int mo, int d, int h, int mi)
{
    static int c[] = { 0,31,59,90,120,151,181,212,243,273,304,334 };
    u32 n;
    if (mo < 1 || mo > 12) return 0;
    y += y < 70 ? 2000 : 1900;
    n = (u32)(y - 1970) * 365 + (u32)(y - 1969) / 4 + (u32)c[mo - 1] +
        (u32)d - 1 + (u32)(mo > 2 && y % 4 == 0);
    return ((n * 24 + (u32)h) * 60 + (u32)mi) * 60;
}
/* the functions of the C library make names capitals: these do not. PL:
   a parameter list; EP: the extended one, or 0 */
int wsvc202(char *pl, char **ep, int how)
{
    register int r0 __asm__("0"); register int r1 __asm__("1");
    register int rf __asm__("15");
    r0 = (int)ep; r1 = (int)pl | how << 24; rf = 0;
    __asm__ __volatile__(" SVC 202\n DC AL4(1)"
        : "+r"(rf), "+r"(r0), "+r"(r1) : : "14", "memory");
    return rf;
}
static CMSFILE rf;                       /* the one being read or written */
static void plist(CMSFILE *p, char *cmd, char *id)
{
    memset(p, 0, sizeof *p); memcpy(p->command, cmd, 8);
    memcpy(p->filename, id, 18);
}
static int state(char *id, CMSFILEINFO **r)
{
    CMSFILE p; int rc;
    plist(&p, "STATE   ", id); if (id[16] == '*') p.filemode[1] = ' ';
    rc = wsvc202((char *)&p, 0, 0);
    *r = (CMSFILEINFO *)((u32)p.buffer & 0xFFFFFF); return rc;
}
/* ERASE and RENAME are commands: tokens, and a fence */
static int cmd2(char *cmd, char *a, char *b)
{
    static double al[8]; char *t = (char *)al; int n = 32;
    memset(t, ' ', 56); memcpy(t, cmd, 8); memcpy(t + 8, a, 18);
    if (b) { memcpy(t + 32, b, 18); n = 56; }
    memset(t + n, 0xFF, 8); return wsvc202(t, 0, 0);
}
static int sstat(char *id, Finfo *f)
{
    CMSFILEINFO *p; int rc, y;
    rc = state(id, &p);
    if (rc) return rc == 28 || rc == 36 ? E_NOENT : E_INVAL;
    memcpy(id + 16, p->filemode, 2);
    f->fmt = p->format; f->lrecl = (u32)p->lrecl;
    f->recs = (u16)p->numRecords;
    y = p->fileYear;                     /* two digits, characters */
    y = ((y >> 8) & 15) * 10 + (y & 15);
    f->mtime = secs(y, bcd(p->filedate >> 8), bcd(p->filedate),
                    bcd(p->filetime >> 8), bcd(p->filetime));
    return 0;
}
static int sdisk(int c)
{
    CMSFILEINFO *p; char w[20];
    memcpy(w, "*       *       A1", 19); w[16] = (char)c; w[17] = ' ';
    return state(w, &p) != 36;
}
/* a CMS later than that of VM/370? DIAGNOSE 0 begins with the name of the
   system. The tables of CMS that we know are only those of VM/370 */
int wnewcm(void)
{
    static int is = -1; static double al[5]; char *t = (char *)al;
    register int r2 __asm__("2"); register int r3 __asm__("3");
    if (is >= 0) return is;
    r2 = (int)t; r3 = 40;
    __asm__ __volatile__(" DC X'83230000'"
        : "+r"(r3) : "r"(r2) : "memory");
    return is = differ(t, "VM/370  ", 8);
}
/* there, what STATE says of any file of a disk: 0, it is not there, or
   its flags: X'80', to be written; X'40', an extension. 1 if unknown */
static int sflag(int c)
{
    CMSFILEINFO *p; char w[20]; int rc;
    memcpy(w, "*       *       A1", 19); w[16] = (char)c; w[17] = ' ';
    rc = state(w, &p); if (rc == 36) return 0;
    return rc ? 0x81 : ((u8 *)p)[31] | 1;
}
/* and its files: LISTFILE puts them over what is in the stack, and we
   take as many lines as there are more */
static int slist(int c, int (*see)(char *id, int file, int sys), int sys)
{
    static double al[8]; char *t = (char *)al, id[20], b[300];
    int n, k, e = 0;
    memcpy(t, "LISTFILE*       *               (       LIFO    ", 48);
    t[24] = (char)c; memset(t + 48, 0xFF, 8);
    n = CMSstackQuery(); k = wsvc202(t, 0, 0);
    if (k && k != 28) e = E_IO;
    for (n = CMSstackQuery() - n; n > 0; n--) {
        memset(b, ' ', 24); k = CMSconsoleRead(b);
        if (k >= 0 && k < 24) b[k] = ' ';
        memcpy(id, b, 8); memcpy(id + 8, b + 9, 8); id[18] = 0;
        id[16] = (char)c; id[17] = b[19];
        if (!e && b[0] != ' ') e = see(id, 1, sys);
    }
    return e;
}
static int snew(int disk, int (*see)(char *id, int file, int sys))
{
    static char l[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char *p, id[20]; int f, sys, e = 0;
    for (p = l; *p && !e; p++) {
        if (disk != '*' && disk != *p) continue;
        f = sflag(*p); if (!f) continue;
        sys = *p == 'S' || (f & 0xC0) == 0x40;   /* as Y/S */
        memset(id, ' ', 18); id[18] = 0; id[16] = *p;
        e = see(id, 0, sys);
        if (!e && (disk != '*' || !sys)) e = slist(*p, see, sys);
    }
    return e;
}
/* every disk (FILE = 0) and every file, from the directories which CMS
   has in storage: the active disk tables, and blocks of entries of 40
   with the next block after them. The first one has before it the length
   of an entry and its own; the others are of 800 */
#define AT(p, n) (*(u32 *)((p) + (n)) & 0xFFFFFF)
static int sdir(int disk, int (*see)(char *id, int file, int sys))
{
    u8 *d, *b, *q; char id[20]; int sys, e = 0; u32 n, k;
    if (wnewcm()) return snew(disk, see);
    for (d = (u8 *)AT((u8 *)0, 0x644); d && !e; d = (u8 *)AT(d, 8)) {
        if (!(d[0x46] & 0x60) || d[0x47] & 5) continue;  /* of OS, DOS */
        if (disk != '*' && d[0x44] != disk) continue;
        sys = d[0x44] == 'S' || d[0x45] == 'S';
        memset(id, ' ', 18); id[18] = 0; id[16] = (char)d[0x44];
        if ((e = see(id, 0, sys)) != 0) break;
        n = AT(d, 0x20);                 /* how many files */
        b = (u8 *)AT(d, 0x10); if (!b || !n) continue;
        k = AT(b, 4); if (AT(b, 0) != 40 || !k || k % 40) return E_IO;
        for (b += 8; b && n && !e; b = (u8 *)AT(b, k), k = 800)
            for (q = b; q < b + k && n && !e; q += 40) {
                if (!q[0]) continue;     /* erased */
                n--; if (q[0x19] == '0' && d[0x46] & 0x40) continue;
                memcpy(id, q, 16); id[17] = (char)q[0x19];
                e = see(id, 1, sys);
            }
    }
    return e;
}
static int sro(int c)                    /* a disk only to be read? */
{
    u8 *d;
    if (wnewcm()) { int f = sflag(c); return f && !(f & 0x80); }
    d = (u8 *)AT((u8 *)0, 0x644);
    while (d && d[0x44] != c) d = (u8 *)AT(d, 8);
    return d && d[0x46] & 0x40;
}
static int serase(char *id)
{ int rc = cmd2("ERASE   ", id, 0);
  return !rc ? 0 : rc == 28 ? E_NOENT : E_ROFS; }
static int sren(char *a, char *b)
{ int rc = cmd2("RENAME  ", a, b);
  return !rc ? 0 : rc == 28 ? E_NOENT : E_IO; }
static void ready(char *cmd, char *id, char *b, u32 n, int fmt)
{
    plist(&rf, cmd, id); rf.buffer = b; rf.bufferSize = (int)n;
    rf.format[0] = (char)fmt; rf.format[1] = ' '; rf.numRecords = 1;
}
static int sropen(char *id, char *b, u32 n)
{
    CMSFILEINFO *p;
    if (state(id, &p)) return E_NOENT;
    ready("RDBUF   ", id, b, n, p->format); rf.recordNum = 1; return 0;
}
static int sread(char *b, u32 max)       /* its length, or -1 */
{
    int rc;
    (void)b; rf.bufferSize = (int)max;
    rc = wsvc202((char *)&rf, 0, 0); rf.recordNum = 0;
    return rc && rc != 8 ? -1 : rf.bytesRead;
}
static int swopen(char *id, char *b, u32 n)
{ ready("WRBUF   ", id, b, n, 'V'); return 0; }
static int swrite(char *b, u32 n)
{
    int rc;
    (void)b; rf.bufferSize = (int)n; rc = wsvc202((char *)&rf, 0, 0);
    return !rc ? 0 : rc == 20 ? E_INVAL : rc == 12 ? E_ROFS :
        rc == 13 ? E_NOSPC :
        rc == 6 || rc == 19 ? E_FBIG : E_IO;
}
static void sclose(void)
{ memcpy(rf.command, "FINIS   ", 8); wsvc202((char *)&rf, 0, 0); }
#else                                    /* for the tests: disk A only */
static FILE *rf; static int rbin;
/* SAMPLE DATA is sample.data, and Sample DATA, s=a=m=p=l=e.data */
static char *hname(char *id)
{
    static char b[2][40]; static int k; char *p = b[k ^= 1], *q = p; int i;
    for (i = 0; i < 16; i++) {
        if (i == 8) *p++ = '.';
        if (id[i] == ' ') continue;
        *p++ = (char)(id[i] >= 'A' && id[i] <= 'Z' ? id[i] + 32 : id[i]);
        if (id[i] >= 'a' && id[i] <= 'z') *p++ = '=';
    }
    *p = 0; return q;
}
static int sread(char *b, u32 max)
{
    u32 n = 0; int c = 0;
    if (rbin) { n = (u32)fread(b, 1, max, rf); return n ? (int)n : -1; }
    while (n < max && (c = getc(rf)) != EOF && c != '\n') b[n++] = (char)c;
    if (!n && c == EOF) return -1;
    if (!n) b[n++] = ' ';
    return (int)n;
}
static int sropen(char *id, char *b, u32 n)
{ (void)b; (void)n; rbin = isbin(id);
  return (rf = fopen(hname(id), "rb")) ? 0 : E_NOENT; }
static int swopen(char *id, char *b, u32 n)
{ (void)b; (void)n; rbin = isbin(id);
  return (rf = fopen(hname(id), "wb")) ? 0 : E_ROFS; }
static int swrite(char *b, u32 n)
{ fwrite(b, 1, n, rf); if (!rbin) putc('\n', rf); return 0; }
static void sclose(void) { fclose(rf); }
static int sstat(char *id, Finfo *f)
{
    FILE *p; long n;
    if (id[16] != 'A' && id[16] != '*') return E_NOENT;
    p = fopen(hname(id), "rb"); if (!p) return E_NOENT;
    id[16] = 'A'; id[17] = '1';
    fseek(p, 0L, SEEK_END); n = ftell(p); fclose(p);
    f->fmt = isbin(id) ? 'F' : 'V'; f->lrecl = f->fmt == 'F' ? 1 : RECMAX;
    f->recs = (u32)n; f->mtime = 0; return 0;
}
static int sdisk(int c) { return c == 'A'; }
static int sro(int c) { return c != 'A'; }
static int sdir(int disk, int (*see)(char *id, int file, int sys))
{
    DIR *d; struct dirent *x; char id[20], *p; int i, k, e;
    memset(id, ' ', 18); id[18] = 0; id[16] = 'A';
    if (disk != '*' && disk != 'A') return 0;
    e = see(id, 0, 0); d = opendir("."); if (!d) return e;
    while (!e && (x = readdir(d)) != 0) {
        memset(id, ' ', 16); id[17] = '1'; p = strchr(x->d_name, '.');
        if (!p || p == x->d_name) continue;
        for (i = k = 0, p = x->d_name; *p; p++) {
            if (*p == '.') { if (i > 7) break; i = 8; k = 0; continue; }
            if (k++ > 7) break;
            id[i] = (char)wup(*p);
            if (p[1] == '=') id[i] = *p++;
            i++;
        }
        if (!*p) e = see(id, 1, 0);
    }
    closedir(d); return e;
}
static int serase(char *id) { return remove(hname(id)) ? E_NOENT : 0; }
static int sren(char *a, char *b)
{ return rename(hname(a), hname(b)) ? E_NOENT : 0; }
#endif

/* ---- names ---- */
/* a fileid, S to S + N: two or three words, as they are, but the mode.
   DISK: what the path said before, or 0 */
static int fileid(u8 *s, u32 n, char *id, int disk)
{
    u32 i = 0; int w = 0, k, c, m, d;
    for (;;) {
        while (i < n && s[i] == 0x20) i++;
        if (i == n) break;
        if (w == 3) return -E_INVAL;
        for (k = 0; i < n && s[i] != 0x20; i++, k++) {
            c = s[i] > 127 ? 0 : toloc(s[i]);
            if (w == 2) {
                if (k > 1) return -E_INVAL;
                c = wup(c); id[16 + k] = (char)c; continue;
            }
            if (!okid(c)) return -E_INVAL;
            if (k == 8) return -E_LONG;
            id[w * 8 + k] = (char)c;
        }
        if (w == 2 && k == 1) id[17] = ' ';
        w++;
    }
    if (w < 2) return -E_INVAL;
    if (w == 2) { id[16] = '*'; id[17] = '*'; }  /* not to be created */
    m = id[16]; d = id[17];
    if (m == '*') {
        if (w == 3 && d != ' ') return -E_INVAL;
        id[17] = '*';
        if (disk) { id[16] = (char)disk; id[17] = ' '; }
        return P_FILE;
    }
    if (!m || !strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ", m) ||
        (d != ' ' && (!d || !strchr("0123456", d)))) return -E_INVAL;
    if (disk && m != disk) return -E_INVAL;
    return sdisk(m) ? P_FILE : -E_NOENT;
}
/* a path to a fileid: P_FILE, P_DIR (id[16] is the disk or '*'), or
   an error, negative. CMS has no other files: a name it cannot have */
int wpath(u8 *s, u32 n, char *id)
{
    u32 i = 0, b, k; int c, disk = 0, got = 0, dots;
    char *q; int lim;
    memset(id, ' ', 18); id[16] = '*'; id[18] = 0;
    while (i < n) {
        while (i < n && s[i] == 0x2F) i++;
        for (b = i; i < n && s[i] != 0x2F; i++) ;
        k = i - b; if (!k) break;
        if (k == 1 && s[b] == 0x2E) continue;
        if (k == 2 && s[b] == 0x2E && s[b + 1] == 0x2E) {
            if (got) return -E_NOTDIR;
            disk = 0; id[16] = '*'; continue;
        }
        if (got) return -E_NOTDIR;
        if (memchr(s + b, 0x20, k)) {
            c = fileid(s + b, k, id, disk ? id[16] : 0);
            if (c < 0) return c;
            got = 1; continue;
        }
        if (k == 1 && !disk) {
            c = wup(toloc(s[b]));
            if (!okch(c) || !wup(c) || strchr("0123456789+-_:", c))
                return -E_INVAL;
            if (!sdisk(c)) return -E_NOENT;
            disk = 1; id[16] = (char)c; continue;
        }
        q = id; lim = 8; dots = 0;
        for (; b < i; b++) {
            if (s[b] == 0x2E) {
                if (dots++ || q == id) return -E_INVAL;
                q = id + 8; lim = 8; continue;
            }
            c = wup(toloc(s[b]));
            if (s[b] > 127 || !okch(c)) return -E_INVAL;
            if (!lim--) return -E_LONG;
            *q++ = (char)c;
        }
        if (!dots || id[8] == ' ') return -E_INVAL;
        got = 1;
    }
    if (got && s[n - 1] == 0x2F) return -E_NOTDIR;    /* hello.rex/ */
    return got ? P_FILE : P_DIR;
}

/* ---- contents ---- */
/* a big buffer is taken from CMS, and goes back to it at once: what a
   command can use is what is free below all of ours, in one piece. With
   CUSH, what we ask for next will not be below the buffer */
#ifndef BIGB
#define BIGB 0x20000u
#endif
#define CUSH 0x40000u
/* a file which grows gets PIECE, or a quarter of what it has; if there is
   not so much, less, down to LEASTP. KEEP is left for all the others, and
   KEEPR by one that is read: what could be written can be read again */
#ifndef PIECE
#define PIECE 0x10000u
#define LEASTP 0x4000u
#endif
#define KEEP 0x38000u
#define KEEPR 0x18000u
#define PHEAD 24u                        /* a Piece, to a doubleword */
#if CMS
/* DMSFREE and DMSFRET, of N bytes (CMSmemoryAlloc gives up to 1 MB). If
   there is not so much, 0, and no message: X'1C04', without X'0200' */
u8 *wsget(u32 n)
{
    register int r0 __asm__("0"); register int r1 __asm__("1");
    register int rf __asm__("15");
    r0 = (int)(n >> 3); r1 = 0; rf = 0;
    __asm__ __volatile__(" SVC 203\n DC H'-7172'"
        : "+r"(rf), "+r"(r0), "+r"(r1) : : "14", "memory");
    return rf ? 0 : (u8 *)r1;
}
void wsput(u8 *p, u32 n)
{
    register int r0 __asm__("0"); register int r1 __asm__("1");
    register int rf __asm__("15");
    r0 = (int)(n >> 3); r1 = (int)p; rf = 0;
    __asm__ __volatile__(" SVC 203\n DC H'-517'"
        : "+r"(rf), "+r"(r0), "+r"(r1) : : "14", "memory");
}
/* over the 16 MB: GETMAIN and FREEMAIN with LOC=ANY, which a program of
   24 bits can use too. A machine with more than that, DIAGNOSE 60, is not
   a 370, and has BSM. If there is none: 0. VM/370+, a VM/370 of 31 bits,
   has a command for it, HIGHSTOR, when its CMS is the one of EC mode */
static u32 gmain(u32 n, u32 p, u32 how)
{
    register u32 r0 __asm__("0"); register u32 r1 __asm__("1");
    register u32 rf __asm__("15");
    r0 = n; r1 = p; rf = how;
    __asm__ __volatile__(" SVC 120"
        : "+r"(rf), "+r"(r0), "+r"(r1) : : "14", "memory");
    return rf ? 0 : r1;
}
static u32 hstor(char *what, u32 n, u32 p)
{
    struct { char cmd[8], what[8]; u32 n, p, end[2]; } pl;
    memcpy(pl.cmd, "HIGHSTOR", 8); memcpy(pl.what, what, 8);
    pl.n = n; pl.p = p; pl.end[0] = pl.end[1] = 0xFFFFFFFFu;
    return wsvc202((char *)&pl, 0, 0) ? 0 : pl.p;
}
u8 *whget(u32 n)
{
    static u32 size; u32 p;
    register u32 r2 __asm__("2");
    if (!size) {
        r2 = 0; __asm__ __volatile__(" DC X'83220060'" : "+r"(r2));
        size = r2;
    }
    if (size < 0x1000000u + n) return 0;
    if (!wnewcm()) return (u8 *)hstor("OBTAIN  ", n, 0);
    p = gmain(n, 0, 0x30);
    if (p && p < 0x1000000u) { gmain(n, p, 0x31); p = 0; }
    return (u8 *)p;
}
void whput(u8 *p, u32 n)
{
    if (wnewcm()) gmain(n, (u32)p, 0x31);
    else hstor("RELEASE ", n, (u32)p);
}
#endif
static int wmod;                         /* a module: all in one piece */
static u32 keep = KEEP;
static u8 *bget(u32 c, int cush)         /* a big one: 0 if it cannot */
{
#if CMS
    /* freed, the C library keeps it for what is small: on VM/370 once is
       enough. And there a malloc that cannot does not come back */
    static int had; char *q = 0; u8 *p; u32 k = keep;
    if (!wmod) {
        if (!wnewcm()) { if (!whas(c + k)) return 0; }
        else {
            if (k == KEEP) k += CUSH;    /* who reads it asks for one */
            p = wsget(c + k); if (!p) return 0;
            wsput(p, c + k);
        }
    }
    if (cush && (wnewcm() || (!had && whas(c + CUSH + keep))))
        q = (char *)malloc(CUSH);
    if (q) had = 1;
    p = wsget(c);
    if (q) free(q);
    return p;
#else
    (void)cush; return (u8 *)malloc(c);
#endif
}
static void bput(u8 *p, u32 c)
{
#if CMS
    wsput(p, c);
#else
    (void)c; free(p);
#endif
}
static void bfree(Node *d)
{
    Piece *q, *n;
    for (q = d->p.next; q; q = n) { n = q->next; bput((u8 *)q, q->got); }
    if (d->big) bput(d->p.b, d->p.got); else free(d->p.b);
    memset(&d->p, 0, sizeof d->p); d->big = 0; d->cap = 0; d->cur = &d->p;
}
static Node *newnod(char *id)
{
    Node *d = (Node *)calloc(1, sizeof(Node)); if (!d) return 0;
    memcpy(d->id, id, 19); d->cur = &d->p; return d;
}
/* room for N bytes. What is there already is only moved if it is small */
static int room(Node *d, u32 n)
{
    u8 *p; u32 c; Piece *q, *l;
    if (n <= d->cap) return 1;
    if (!d->p.next && !d->big) {         /* only the first one, or none */
        c = d->cap + (d->cap >> 1); if (c < n) c = n;
        c = (c + 4095) & ~4095u; p = 0;
        if (c < BIGB)
            p = d->p.b ? (u8 *)realloc(d->p.b, c) : (u8 *)malloc(c);
        else if (!d->cap && (p = bget(c, 1)) != 0) d->big = 1;
        if (p) { d->p.b = p; d->p.got = d->p.cap = d->cap = c; return 1; }
        if (c < BIGB || wmod) return 0;
    }
    for (l = d->cur; l->next; l = l->next) ;
    c = d->cap >> 2; if (c < PIECE) c = PIECE;
    if (c < n - d->cap + PHEAD) c = n - d->cap + PHEAD;
    c = (c + 4095) & ~4095u; if (c < n - d->cap) return 0;
    while (n > d->cap) {
        p = bget(c, l == &d->p);
        if (!p) {
            if (c <= LEASTP) return 0;
            c = ((c >> 1) + 4095) & ~4095u; continue;
        }
        q = (Piece *)p; q->next = 0; q->b = p + PHEAD; q->got = c;
        q->cap = c - PHEAD; q->at = d->cap; d->cap += q->cap;
        l->next = q; l = q;
    }
    return 1;
}
/* where byte I is, which has room; K: how many are there, in one piece */
static u8 *spot(Node *d, u32 i, u32 *k)
{
    Piece *q = d->cur;
    if (i < q->at) q = &d->p;
    while (i - q->at >= q->cap) q = q->next;
    d->cur = q; if (k) *k = q->cap - (i - q->at);
    return q->b + (i - q->at);
}
#define BP(d, i) ((i) - (d)->cur->at < (d)->cur->cap ? \
    (d)->cur->b + ((i) - (d)->cur->at) : spot(d, i, 0))
void wfcopy(Node *d, u32 i, u8 *b, u32 n)     /* N bytes from I, to B */
{
    u32 k; u8 *p;
    for (; n; n -= k, i += k, b += k) {
        p = spot(d, i, &k); if (k > n) k = n;
        memcpy(b, p, k);
    }
}
static void putn(Node *d, char *b, u32 n)     /* at the end */
{
    u32 k; u8 *p;
    for (; n; n -= k, d->len += k, b += k) {
        p = spot(d, d->len, &k); if (k > n) k = n;
        memcpy(p, b, k);
    }
}
/* CNT: only how long it is */
static int load1(Node *d, Finfo *f, int cnt)
{
    char *b; int n, e, i, c; u32 max = f->lrecl ? f->lrecl : 1;
    if (!CMS) max = RECMAX;
    b = (char *)malloc(max + 8); if (!b) return E_NOMEM;
    e = sropen(d->id, b, max);
    if (e) { free(b); return e; }
    if (wmod && f->fmt != 'F') room(d, f->recs * f->lrecl);
#if CMS
    if (d->bin && f->fmt == 'F') {       /* a call for each 60 K */
        u32 left = f->recs, k, h; char *q;
        if (!room(d, left * max)) e = E_NOMEM;
        for (d->len = 0; left && !e; left -= k) {
            q = (char *)spot(d, d->len, &h);
            k = (h < 61440u ? h : 61440u) / max;
            if (k > left) k = left;
            if (!k) { k = 1; q = b; }    /* it is in two pieces */
            rf.buffer = q; rf.numRecords = (short)k;
            if (sread(q, k * max) != (int)(k * max)) e = E_IO;
            else if (q == b) putn(d, b, max);
            else d->len += k * max;
        }
        if (e) d->len = 0;
        sclose(); free(b); return e;
    }
#endif
    while ((n = sread(b, max)) >= 0) {
        if (d->bin) {
            if (cnt) { d->len += (u32)n; continue; }
            if (!room(d, d->len + (u32)n)) { e = E_NOMEM; break; }
            putn(d, b, (u32)n); continue;
        }
        if (f->fmt == 'F') while (n && b[n - 1] == ' ') n--;
        if (n == 1 && b[0] == ' ') n = 0;    /* an empty line */
        if (cnt) {
            for (i = 0; CMS && i < n; i++)
                if (toasc((u8)b[i]) > 127) d->len++;
            d->len += (u32)n + 1; continue;
        }
        if (!room(d, d->len + (u32)n * 2 + 1)) { e = E_NOMEM; break; }
        if (!CMS) putn(d, b, (u32)n);
        else for (i = 0; i < n; i++) {
            c = toasc((u8)b[i]);
            if (c < 128) *BP(d, d->len) = (u8)c;
            else { *BP(d, d->len) = (u8)(0xC0 | c >> 6); d->len++;
                   *BP(d, d->len) = (u8)(0x80 | (c & 63)); }
            d->len++;
        }
        *BP(d, d->len) = 10; d->len++;
    }
    sclose(); free(b); return e;
}
static int load(Node *d, Finfo *f, int cnt)
{ int e; keep = KEEPR; e = load1(d, f, cnt); keep = KEEP; return e; }
/* the next character of a UTF-8 text, in the system's code */
static int nextc(Node *d, u32 *at)
{
    u32 c = *BP(d, *at);
    (*at)++;
    if (c < 128 || !CMS) return CMS ? toloc((int)c) : (int)c;
    if ((c == 0xC2 || c == 0xC3) && *at < d->len &&
        (*BP(d, *at) & 0xC0) == 0x80) {
        c = (c & 3) << 6 | (*BP(d, *at) & 63); (*at)++;
        return toloc((int)c);
    }
    while (*at < d->len && (*BP(d, *at) & 0xC0) == 0x80) (*at)++;
    return 0x3F;                         /* SUB: EBCDIC does not have it */
}
/* to a file of its own first: if it does not fit, the old one stays */
static int save(Node *d)
{
    char *b, t[20]; u32 i = 0, n = 0, max; int e = 0;
    d->dirty = 0;
    if (d->id[16] == '*') { d->id[16] = 'A'; d->id[17] = '1'; }
    if (!d->len) { serase(d->id); return 0; }
    max = 800;                           /* or the longest line */
    if (!d->bin) for (; i < d->len; i++) {
        if (*BP(d, i) == 10) n = 0; else if (++n > max) max = n;
    }
    i = 0; if (max > RECMAX) max = RECMAX;
    b = (char *)malloc(max + 1); if (!b) return E_NOMEM;
    memcpy(t, d->id, 19); memcpy(t, "WASMCMS CMSUT1  ", 16);
    if (d->bin) memcpy(t + 8, d->id + 8, 8);
    serase(t);
    e = swopen(t, b, max);
    while (!e && i < d->len) {
        n = 0;
        if (d->bin) {
            n = d->len - i < max ? d->len - i : max;
            wfcopy(d, i, (u8 *)b, n); i += n;
        } else {
            while (i < d->len && *BP(d, i) != 10) {
                if (n == RECMAX) { e = E_FBIG; break; }
                b[n++] = (char)nextc(d, &i);
            }
            i++;
            if (!n) b[n++] = ' ';
        }
        if (!e) e = swrite(b, n);
    }
    sclose(); free(b);
    if (e) { serase(t); return e; }
    serase(d->id);
    return sren(t, d->id);
}
static void drop(Node *d) { bfree(d); free(d); }
static Node *isopen(char *id)
{
    Node *d;
    for (d = nodes; d; d = d->next)
        if (!differ(d->id, id, 16) &&
            (id[16] == '*' || d->id[16] == id[16])) return d;
    return 0;
}
#define SMALL 65536u                    /* so much is kept, to be read */
/* the node of a file that exists; it is in the list only if open */
static int look(char *id, Node **r, int whole)
{
    Finfo f; int e, cnt; Node *d;
    *r = d = isopen(id); if (d) return 0;
    e = sstat(id, &f); if (e) return e;
    if (kept && !differ(kept->id, id, 17) && (kept->all || !whole)) {
        *r = kept; return 0;
    }
    if (kept) { drop(kept); kept = 0; }
    d = newnod(id); if (!d) return E_NOMEM;
    d->bin = isbin(id); d->mtime = f.mtime;
    if (d->bin && f.fmt == 'F' && !whole) d->len = f.recs * f.lrecl;
    else {
        cnt = !whole && f.recs * f.lrecl > SMALL;
        e = load(d, &f, cnt); d->all = (u8)!cnt;
        if (e) { drop(d); return e; }
    }
    *r = kept = d; return 0;
}
int wfstat(char *id, u32 *len, u32 *mtime)
{
    Node *d; int e = look(id, &d, 0);
    if (!e) { *len = d->len; *mtime = d->mtime;
              memcpy(id, d->id, 19); }
    return e;
}
int wfopen(char *id, int fl, int *fd)
{
    Node *d; int e, k;
    for (k = 4; k < NFIL && fils[k].kind; k++) ;
    if (k == NFIL) return E_MFILE;
    e = look(id, &d, 1);
    if (e && (e != E_NOENT || !(fl & O_CRE))) return e;
    if (!e && (fl & O_EXC)) return E_EXIST;
    if (e) {
        if (id[17] == '*') return E_NOENT;   /* a fileid with no mode */
        if (id[16] == '*') { id[16] = 'A'; id[17] = '1'; }
        if (id[17] == ' ') id[17] = '1';
        if (sro((u8)id[16])) return E_ROFS;
        d = newnod(id); if (!d) return E_NOMEM;
        d->bin = isbin(id); d->all = 1;
        d->mtime = (u32)time(0); d->dirty = 1;
    } else if (fl & O_WR && sro((u8)d->id[16])) return E_ROFS;
    else if (fl & O_TRU) { d->len = 0; d->dirty = 1; }
    if (!d->refs++) { if (d == kept) kept = 0;
                      d->next = nodes; nodes = d; }
    fils[k].kind = P_FILE; fils[k].d = d; fils[k].pos = 0;
    fils[k].fl = fl; *fd = k; return 0;
}
int wfclos(int fd)
{
    Node *d = fils[fd].d, **p; int e = 0;
    fils[fd].kind = 0;
    if (fils[fd].ls) { free(fils[fd].ls); fils[fd].ls = 0; }
    if (!d) return 0;
    fils[fd].d = 0;
    if (--d->refs) return 0;
    for (p = &nodes; *p != d; p = &(*p)->next) ;
    *p = d->next;
    if (d->dirty && !d->gone) e = save(d);
    drop(d); return e;
}
int wfwrit(int fd, Mem *m, u32 a, u32 n)
{
    Fil *f = &fils[fd]; Node *d = f->d; u32 k; u8 *p;
    if (f->fl & O_APP) f->pos = d->len;
    if (f->pos + n < n || !room(d, f->pos + n)) return E_NOSPC;
    for (; f->pos > d->len; d->len += k) {    /* a hole */
        p = spot(d, d->len, &k); if (k > f->pos - d->len) k = f->pos - d->len;
        memset(p, 0, k);
    }
    for (; n; n -= k, a += k, f->pos += k) {
        p = spot(d, f->pos, &k); if (k > n) k = n;
        mget(m, a, p, k);
    }
    if (f->pos > d->len) d->len = f->pos;
    d->mtime = (u32)time(0); d->dirty = 1; return 0;
}
u32 wfread(int fd, Mem *m, u32 a, u32 n)
{
    Fil *f = &fils[fd]; Node *d = f->d; u32 k, r; u8 *p;
    if (f->pos >= d->len) return 0;
    if (n > d->len - f->pos) n = d->len - f->pos;
    for (r = n; r; r -= k, a += k, f->pos += k) {
        p = spot(d, f->pos, &k); if (k > r) k = r;
        mput(m, a, p, k);
    }
    return n;
}
int wfunln(char *id)
{
    Finfo f; Node *d = isopen(id);
    if (kept) { drop(kept); kept = 0; }
    if (d && sro((u8)d->id[16])) return E_ROFS;
    if (d) { d->gone = 1; memcpy(id, d->id, 19); d->id[0] = ' ';
             serase(id); return 0; }
    if (sstat(id, &f)) return E_NOENT;
    if (sro((u8)id[16])) return E_ROFS;
    return serase(id);
}
int wfren(char *a, char *b)              /* as in UNIX: B is replaced */
{
    Finfo f; int e;
    if (kept) { drop(kept); kept = 0; }
    if (isopen(a) || isopen(b)) return E_BUSY;
    e = sstat(a, &f); if (e) return e;
    if (sro((u8)a[16])) return E_ROFS;
    if (b[16] == '*') b[16] = a[16];
    b[17] = a[17];
    if (b[16] != a[16]) return E_XDEV;
    if (!differ(a, b, 16)) return 0;
    if (isbin(a) != isbin(b)) return E_INVAL;
    serase(b); return sren(a, b);
}
int wfsync(void)                         /* they stay open */
{
    Node *d; int e, r = 0;
    if (kept) { drop(kept); kept = 0; }
    for (d = nodes; d; d = d->next)
        if (d->dirty && !d->gone && (e = save(d)) != 0) r = e;
    return r;
}
int wfend(void)                          /* what was left open */
{
    int i, e, r = 0;
    for (i = 0; i < NFIL; i++)
        if (i != 3 && fils[i].kind && (e = wfclos(i)) != 0) r = e;
    return r;
}
/* ---- directories ---- */
/* the names of a directory, all at once: CMS moves them when a file is
   erased. In "/", the disks and the files of those which are not of the
   system, each name once, on the first disk that has it */
static char *ls; static u32 nls, cls; static int root;
static int add(char *id, int file, int sys)
{
    char *p;
    if (file ? root && sys : !root) return 0;
    if (file && wispth(id) < 0) return 0;
    if (nls == cls) {
        p = (char *)malloc((cls + 200) * LSZ); if (!p) return E_NOMEM;
        if (ls) { memcpy(p, ls, nls * LSZ); free(ls); }
        ls = p; cls += 200;
    }
    p = ls + nls * LSZ; memcpy(p, id, 18);
    p[18] = (char)(nls >> 8); p[19] = (char)nls; nls++; return 0;
}
static int cmp(const void *a, const void *b)
{
    u8 *p = (u8 *)a, *q = (u8 *)b; int i;
    for (i = 0; i < LSZ; i++)            /* not the mode */
        if (p[i] != q[i] && (i < 16 || i > 17)) return p[i] - q[i];
    return 0;
}
int wflist(int fd)
{
    Node *d; u32 i, k; int e;
    ls = 0; nls = cls = 0; root = fils[fd].disk == '*';
    e = sdir(fils[fd].disk, add);
    for (d = nodes; d && !e; d = d->next)    /* not written yet */
        if (!d->gone && (root || d->id[16] == fils[fd].disk ||
            (d->id[16] == '*' && fils[fd].disk == 'A')))
            e = add(d->id, 1, 0);
    if (e) { if (ls) free(ls); return e; }
    if (nls) qsort(ls, nls, LSZ, cmp);
    for (i = k = 0; i < nls; i++)
        if (!k || ls[i * LSZ] == ' ' ||
            differ(ls + i * LSZ, ls + (k - 1) * LSZ, 16))
            memmove(ls + k++ * LSZ, ls + i * LSZ, LSZ);
    if (fils[fd].ls) free(fils[fd].ls);
    fils[fd].ls = ls; fils[fd].nls = k; return 0;
}
/* all of NAME WASM. It is ours until the end: then, wfmend */
#if CMS
static u8 *mb; static u32 mcap;
/* A snapshot ends with the memory, 1.4 MB. It is not read with the module,
   but later, to its place: both together were what left the program less.
   Only in files of cards. IOFF: where that section is; 0, none */
static u32 ioff, isz, iat, ibn; static char iid[20]; static u8 *ib;
#define IRECS 768u
static int cards(u8 *b, u32 r, u32 n)    /* N of them from R, 0 the first */
{
    if (r >= isz) return 0;
    if (n > isz - r) n = isz - r;
    rf.buffer = (char *)b; rf.recordNum = (short)(r + 1);
    rf.numRecords = (short)n;
    return sread((char *)b, n * 80) == (int)(n * 80) ? (int)n : 0;
}
static u32 wleb(u8 *p, u32 *i)
{
    u32 v = 0; int s = 0;
    do { v |= (u32)(p[*i] & 127) << s; s += 7; }
    while (p[(*i)++] & 128 && s < 35);
    return v;
}
static u32 findim(void)
{
    static u8 nm[] = { 13,119,97,115,109,99,109,115,46,105,109,97,103,101 };
    u8 b[160]; u32 i = 8, j, k, n = isz * 80, at = 0;
    if (sropen(iid, (char *)b, 80)) return 0;
    while (i < n - 80 && cards(b, i / 80, 2)) {
        j = i % 80 + 1; k = wleb(b, &j);
        if (!b[i % 80]) {
            if (!k) break;
            if (!differ((char *)b + j, (char *)nm, 14)) { at = i; break; }
        }
        j += i - i % 80; if (k > n - j) break;
        i = j + k;
    }
    sclose(); return at;
}
static int more(u8 *d, u32 n)            /* the next N bytes, to D */
{
    u32 k, r;
    for (; n; n -= k, iat += k) {
        r = iat % (IRECS * 80);
        if (!r || !ibn) {
            ibn = 80 * (u32)cards(ib, (iat - r) / 80, IRECS);
        }
        if (r >= ibn) return 0;
        k = ibn - r; if (k > n) k = n;
        if (whi) whmv(d, ib + r, k, k); else memcpy(d, ib + r, k);
        if (d) d += k;
    }
    return 1;
}
/* the memory, from the file. As wimage does: 0 if it is not right */
int wfimg(Mem *q)
{
    u8 b[4], *t; u32 n, i, a, l, w = whi; int ok = 0;
    if (!ioff) return 1;
    ib = (u8 *)malloc(IRECS * 80); if (!ib) return 0;
    iat = ioff; ibn = 0;
    if (!sropen(iid, (char *)ib, 80)) {
        whi = 0;                         /* these come here, below */
        ok = more(b, 1);
        while (ok && (ok = more(b, 1)) && b[0] & 128) ;
        for (i = 0; ok && i < 14; i++) ok = more(b, 1);
        ok = ok && more(b, 4); n = ok ? g32le(b) : 0;
        t = n && n < 100000u ? (u8 *)malloc(n * 8) : 0;
        ok = t && more(t, n * 8); whi = w;
        for (i = 0; ok && i < n; i++) {
            a = g32le(t + i * 8); l = g32le(t + i * 8 + 4);
            ok = !((a | l) & 3) && INMEM(q, a, l) && mneed(q, a + l) &&
                more(q->d + a, l);
        }
        if (t) free(t);
        sclose();
    }
    free(ib); ioff = 0; return ok;
}
u8 *wfmod(char *name, u32 *len)
{
    char id[20]; Node *d; int i; u8 *p; Finfo f;
    memset(id, ' ', 18); memcpy(id + 8, "WASM    *", 9); id[18] = 0;
    for (i = 0; i < 8 && name[i]; i++) id[i] = (char)wup(name[i]);
    ioff = 0;
    if (!sstat(id, &f) && f.fmt == 'F' && f.lrecl == 80) {
        memcpy(iid, id, 19); isz = f.recs; ioff = findim();
    }
    if (ioff) {
        d = newnod(id); if (!d) return 0;
        d->bin = 1; f.recs = (ioff + 79) / 80;
        wmod = 1; i = load(d, &f, 0); wmod = 0; if (i) return 0;
        p = d->p.b; *len = ioff;
    } else {
        wmod = 1; i = look(id, &d, 1); wmod = 0; if (i) return 0;
        p = d->p.b; *len = d->len; kept = 0;
    }
    if (d->p.next) return 0;             /* it was open, and in pieces */
    if (d->big) { mb = p; mcap = d->p.got; }
    free(d); return p;
}
/* what is after N bytes of it is not needed any more */
void wfmcut(u32 n)
{
    n = (n + 4095) & ~4095u;
    if (mb && n < mcap) { wsput(mb + n, mcap - n); mcap = n; }
}
void wfmend(void) { if (mb) wsput(mb, mcap); mb = 0; }
#endif
