/* WASM/CMS: files, between wfile.c and wasi.c */
#define E_BADF 8
#define E_BUSY 10
#define E_EXIST 20
#define E_FBIG 22
#define E_INVAL 28
#define E_IO 29
#define E_ISDIR 31
#define E_MFILE 33
#define E_LONG 37
#define E_NOENT 44
#define E_NOMEM 48
#define E_NOSPC 51
#define E_NOSYS 52
#define E_NOTDIR 54
#define E_NOTSUP 58
#define E_ROFS 69
#define E_SPIPE 70
#define E_XDEV 75
#define NFIL 40
#define P_FILE 1
#define P_DIR 2
#define O_CRE 1
#define O_EXC 4
#define O_TRU 8
#define O_APP 16
#define O_RD 32
#define O_WR 64
typedef struct { int fmt; u32 lrecl, recs, mtime; } Finfo;
/* a file, in storage, in pieces: one that grows gets one more, and what it
   had stays where it is. AT: where the piece begins in the file; GOT: all
   that was asked for. The first one is in the node, and the others have
   this at their beginning */
typedef struct Piece Piece;
struct Piece { Piece *next; u8 *b; u32 at, cap, got; };
typedef struct Node Node;
struct Node { char id[19]; u8 bin, dirty, gone, all, big;
              int refs; u32 len, cap, mtime;
              Piece p, *cur; Node *next; };   /* CUR: the last one used */
typedef struct { int kind, fl; Node *d; u32 pos; char disk;
               char *ls; u32 nls; } Fil;   /* a directory: its names */
#define LSZ 20                           /* a fileid, and its order */
extern Fil fils[NFIL];                   /* 3 is "/" */
int wpath(u8 *s, u32 n, char *id);
int wfstat(char *id, u32 *len, u32 *mtime);
int wfopen(char *id, int fl, int *fd);
int wfclos(int fd);
int wfwrit(int fd, Mem *m, u32 a, u32 n);
u32 wfread(int fd, Mem *m, u32 a, u32 n);
int wfunln(char *id);
int wfren(char *a, char *b);
int wfsync(void);
void wfcopy(Node *d, u32 i, u8 *b, u32 n);
int wflist(int fd);
int wup(int c);                          /* to upper case */
int wispth(char *id);                    /* a path can say it: HELLO REX */
u8 *wsget(u32 n);                        /* storage of CMS */
void wsput(u8 *p, u32 n);
void wcmend(void);
int wglobv(char *b, int n);              /* REXX_PATH, of GLOBALV */
void wenvir(void);
u32 wfree(void);                         /* CMS: free over us */
int whas(u32 n);                         /* so much, in one piece? */
int wsvc202(char *pl, char **ep, int how);
int wnewcm(void);                        /* CMS is later than VM/370 */
u8 *wfmod(char *name, u32 *len);         /* a module: NAME WASM */
void wfmend(void); void wfmcut(u32 n);
int wfimg(Mem *q);                       /* its memory, if it is apart */
