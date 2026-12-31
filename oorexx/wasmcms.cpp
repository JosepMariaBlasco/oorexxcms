/* ooRexx on WASM/CMS: what its WebAssembly layer lets a host say
   (common/platform/hosted/SysWasmHost.hpp, interpreter/platform/hosted/
   SystemCommandsHosted.hpp), linked into rexx.wasm. Needs ORX_WASM */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wasi/api.h>
#include "rexx.h"
#include "SysWasmHost.hpp"
#include "SystemCommandsHosted.hpp"
#define IMPORT(n) __attribute__((import_module("wasmcms"), import_name(n)))
extern "C" {
IMPORT("command") int cmsCommand(int kind, const char *command, size_t length,
                                 const char *input, size_t inputLength, int flags);
IMPORT("output_length") int cmsOutputLength(void);
IMPORT("output_copy") void cmsOutputCopy(char *buffer);

IMPORT("stack_count") int cmsStackCount(void);
IMPORT("stack_put") int cmsStackPut(const char *line, size_t length, int lifo);
IMPORT("stack_get") int cmsStackGet(char *buffer, int wait);      /* 512 bytes; -1: none */

IMPORT("file_id") int cmsFileId(const char *name, size_t length, char *buffer);   /* 20 bytes */

IMPORT("stack_low") int cmsStackLow(void);
IMPORT("terminal_only") void cmsTerminalOnly(void);

/* A snapshot (snapshot.py): what ooRexx does before it looks at its arguments is always the
   same, and long: it reads rexx.img and puts right all the addresses in it. __main_void, of the C
   library, reads the arguments and calls main() (--wrap: build.sh). With the memory of the
   moment of cmsSnapshot(), a program begins in resume() */
IMPORT("snapshot") void cmsSnapshot(void);
/* the C library has read the environment already, in the snapshot: REXX_PATH, of now */
static void environment()
{
    __wasi_size_t count, size;
    if (__wasi_environ_sizes_get(&count, &size) != 0) return;
    uint8_t **names = (uint8_t **)malloc(count * sizeof(uint8_t *) + size);
    if (names == NULL || __wasi_environ_get(names, (uint8_t *)(names + count)) != 0) return;
    for (size_t i = 0; i < count; i++)
        if (strncmp((char *)names[i], "REXX_PATH=", 10) == 0) setenv("REXX_PATH", (char *)names[i] + 10, 1);
    free(names);
}
static bool started = false;           /* after the snapshot: CP can be asked */
int RexxInitialize(void) __asm__("_Z14RexxInitializev");   /* it is C++, in no header */
int __real___main_void(void);
int __wrap___main_void(void)
{
    RexxInitialize(); cmsSnapshot(); started = true; environment();
    return __real___main_void();
}
__attribute__((export_name("resume"))) void resume(void)
{
    started = true;
    cmsTerminalOnly();                 /* the host does not know that it was asked for */
    environment();
    exit(__real___main_void());
}

/* The session queue is the program stack of CMS, as in its REXX: PUSH, QUEUE, PULL, QUEUED()
   and .stdque. The linker gives us these calls (--wrap: build.sh); the queues with a name
   are still ooRexx's. A line of over 130 characters, or with one that EBCDIC does not have,
   is an error (reason codes 130 and 131): CMS would cut it without a word */
static bool session(const char *name) { return name == NULL || strcasecmp(name, "SESSION") == 0; }
RexxReturnCode __real_RexxAddQueue(const char *, PCONSTRXSTRING, size_t);
RexxReturnCode __real_RexxPullFromQueue(const char *, PRXSTRING, RexxQueueTime *, size_t);
RexxReturnCode __real_RexxQueryQueue(const char *, size_t *);
RexxReturnCode __real_RexxClearQueue(const char *);
RexxReturnCode __wrap_RexxAddQueue(const char *name, PCONSTRXSTRING data, size_t flag)
{
    if (!session(name)) return __real_RexxAddQueue(name, data, flag);
    return cmsStackPut(data->strptr, data->strlength, flag == RXQUEUE_LIFO);
}
RexxReturnCode __wrap_RexxQueryQueue(const char *name, size_t *count)
{
    if (!session(name)) return __real_RexxQueryQueue(name, count);
    *count = cmsStackCount(); return RXQUEUE_OK;
}
RexxReturnCode __wrap_RexxPullFromQueue(const char *name, PRXSTRING data, RexxQueueTime *time, size_t wait)
{
    if (!session(name)) return __real_RexxPullFromQueue(name, data, time, wait);
    char line[512];
    int n = cmsStackGet(line, wait == RXQUEUE_WAIT);
    if (n < 0) return RXQUEUE_EMPTY;
    if (data->strptr == NULL)
    {
        data->strptr = (char *)RexxAllocateMemory(n + 1);
        if (data->strptr == NULL) return RXQUEUE_MEMFAIL;
    }
    else if (data->strlength < (size_t)n) n = (int)data->strlength;
    memcpy(data->strptr, line, n); data->strlength = n;
    if (time != NULL) memset(time, 0, sizeof(*time));
    return RXQUEUE_OK;
}
RexxReturnCode __wrap_RexxClearQueue(const char *name)
{
    if (!session(name)) return __real_RexxClearQueue(name);
    char line[512];
    while (cmsStackGet(line, 0) >= 0) ;
    return RXQUEUE_OK;
}

/* 16 MB for everything: a new thread's stack, not 8 MB */
size_t orxWasmThreadStackSize(size_t requested)
{ return requested > 262144 ? 262144 : requested; }
/* calls are in frames of WASM's, not in the memory: Error 11 before there are none left */
int orxWasmNativeStackLow(void) { return cmsStackLow(); }
/* "Sample DATA A": a name with a blank is a fileid, as in the REXX of CMS (names.patch). 1 if
   NAME is one; in BUFFER (20 bytes, or NULL), always the same for the same file: one blank,
   the mode in capitals, without the 1 of A1 or an asterisk */
int orxWasmFileId(const char *name, char *buffer)
{
    static const char ok[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-_:$#@";
    char id[24]; size_t n = 0; int words = 0;
    for (const char *p = name; ; words++)
    {
        while (*p == ' ') p++;
        if (*p == 0) break;
        size_t k = strcspn(p, " ");
        if (words > 0) id[n++] = ' ';
        if (words < 2)
        {
            if (k > 8 || strspn(p, ok) < k) return 0;
            memcpy(id + n, p, k); n += k;
        }
        else
        {
            char m = *p >= 'a' && *p <= 'z' ? *p - 32 : *p;
            if (words > 2 || k > 2) return 0;
            if (m == '*' && k == 1) n--;
            else if (m < 'A' || m > 'Z' || (k == 2 && (p[1] < '0' || p[1] > '6'))) return 0;
            else { id[n++] = m; if (k == 2 && p[1] != '1') id[n++] = p[1]; }
        }
        p += k;
    }
    if (words < 2) return 0;
    if (buffer != NULL) { memcpy(buffer, id, n); buffer[n] = 0; }
    return 1;
}
/* SysFileTree (filetree.patch): '* REX A' is a pattern of fileids, with * and ?. DIRECTORY (8 bytes),
   the files of that disk, or of all, for opendir(); PATTERN (48), as they are there: * REX A? */
int orxWasmFilePattern(const char *spec, char *directory, char *pattern)
{
    static const char ok[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-_:$#@*?";
    char w[3][17] = { "", "", "*" }; int words = 0;
    for (const char *p = spec; ; words++)
    {
        while (*p == ' ') p++;
        if (*p == 0) break;
        size_t k = strcspn(p, " ");
        if (words > 2 || k > 16 || strspn(p, ok) < k) return 0;
        memcpy(w[words], p, k); w[words][k] = 0; p += k;
    }
    if (words < 2) return 0;
    char *m = w[2];
    if (*m >= 'a' && *m <= 'z') *m -= 32;
    if (strcmp(m, "*") != 0 && (*m < 'A' || *m > 'Z' || (m[1] != 0 && (m[1] < '0' || m[1] > '6' || m[2] != 0)))) return 0;
    sprintf(directory, "* * %c", *m);
    sprintf(pattern, "%s %s %s%s", w[0], w[1], *m == '*' ? "?" : m, m[1] == 0 ? "?" : "");
    return 1;
}
/* 1 if NAME has a blank, and is neither a fileid nor a path with directories: LINEOUT gives "" */
int orxWasmBadName(const char *name)
{
    return strchr(name, ' ') != NULL && strchr(name, '/') == NULL && !orxWasmFileId(name, NULL);
}
/* what STREAM ... QUERY EXISTS says of a fileid: Sample DATA A1, or nothing */
const char *orxWasmStoredFileId(const char *name)
{
    static char id[24];
    id[cmsFileId(name, strlen(name), id)] = 0;
    return id;
}
/* The search for programs (search.patch). hello.rex is not a file here, but what makes one with each
   place: HELLO REX on that disk. The places: the disk of the caller; those of PATH, of an
   application; REXX_PATH; and the disks, from A to Z.
   REXX_PATH, which WASM/CMS takes from the group OOREXX of GLOBALV: disks and directories, with blanks between
   them, and in quotes, as a string of Rexx, what has blanks: C '/u/me/my programs' F */
static const char *rexxPath()
{
    const char *value = getenv("REXX_PATH");
    return value == NULL ? "" : value;
}
/* the next place of a list, in WORD; its length, 0 at the end, -1 if a quote is not closed */
static int nextPlace(const char *&p, char *word, size_t size)
{
    size_t n = 0;
    while (*p == ' ') p++;
    if (*p == '\'' || *p == '"')
    {
        char quote = *p++;
        for (;; p++)
        {
            if (*p == 0) return -1;
            if (*p == quote && *++p != quote) break;
            if (n < size - 1) word[n++] = *p;
        }
        if (*p != 0 && *p != ' ') return -1;
    }
    else for (; *p != 0 && *p != ' '; p++) if (n < size - 1) word[n++] = *p;
    word[n] = 0; return (int)n;
}
static bool isDisk(const char *place)
{ char c = *place & ~32; return c >= 'A' && c <= 'Z' && place[1] == 0; }
/* 1, and the fileid in BUFFER (24 bytes), if there is one; -1, not to look anywhere else.
   ERROR: the list is not right */
int orxWasmSearch(const char *name, const char *extension, const char *parent, const char *path,
                  char *buffer, const char **error)
{
    static const char ok[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-_:$#@";
    static char message[600];
    char id[24], place[512], full[32];
    if (orxWasmFileId(name, NULL))
    {
        if (extension != NULL) return -1;
        int k = cmsFileId(name, strlen(name), buffer);
        buffer[k] = 0; return k > 0 ? 1 : -1;
    }
    if (extension == NULL) extension = "";
    if (strlen(name) + strlen(extension) > 17) return 0;
    strcpy(full, name); strcat(full, extension);
    size_t n = strspn(full, ok), t = full[n] == '.' ? strspn(full + n + 1, ok) : 0;
    if (n == 0 || n > 8 || t == 0 || t > 8 || full[n + 1 + t] != 0) return 0;
    for (size_t i = 0; full[i] != 0; i++) if (full[i] >= 'a' && full[i] <= 'z') full[i] -= 32;
    full[n] = ' ';
    auto on = [&](char disk)
    {
        snprintf(id, sizeof(id), "%s %c", full, disk >= 'a' && disk <= 'z' ? disk - 32 : disk);
        int k = cmsFileId(id, strlen(id), buffer);
        buffer[k] = 0; return k > 0;
    };
    /* first, that the lists are right: a bad one is not to be found out only some day */
    const char *lists[2] = { path == NULL ? "" : path, rexxPath() };
    for (int look = 0; look < 2; look++)
    {
        if (look == 1 && parent != NULL && isDisk(parent) && on(*parent)) return 1;
        for (int i = 0; i < 2; i++)
        {
            const char *p = lists[i]; int k;
            while ((k = nextPlace(p, place, sizeof(place))) > 0)
            {
                if (isDisk(place)) { if (look == 1 && on(*place)) return 1; }
                else if (*place != '/' || i == 1)     /* there is no byte file system yet */
                {
                    snprintf(message, sizeof(message), "REXX_PATH: \"%s\" is not a disk", place);
                    *error = message; return 0;
                }
            }
            if (k < 0) { *error = "REXX_PATH: a quote is not closed"; return 0; }
        }
    }
    return on('*');
}
/* the first word of PARSE SOURCE */
const char *orxWasmPlatformName() { return "CMS"; }

/* USERID(): the user of the virtual machine, the first word of the answer of CP, "CMSUSER AT VM370CE".
   ooRexx asks for it before the snapshot too, which is made on Linux: there is no answer then,
   or the snapshot would keep it for everybody */
int orxWasmHostInfo(const char *key, char *buffer, int size)
{
    static char user[9];
    if (strcmp(key, "user") != 0 || !started) return 0;
    if (user[0] == 0)
    {
        static const char query[] = "CP QUERY USERID";
        char line[80];
        if (cmsCommand(0, query, sizeof(query) - 1, NULL, 0, WASM_CMD_OUTPUT) != 0) return 0;
        size_t n = cmsOutputLength();
        if (n >= sizeof(line)) return 0;
        cmsOutputCopy(line); line[n] = 0;
        n = strcspn(line, " ");
        if (n == 0 || n >= sizeof(user)) return 0;
        memcpy(user, line, n);
    }
    const char *home = getenv("HOME");
    return snprintf(buffer, size, "%s\n%s\n/bin/sh", user, home != NULL ? home : "/") < size;
}

/* argv: "\1" and the kind of command, and the command (CmsShell) */
int orxWasmCommandRun(char **argv, char **, const char *, const char *input,
                      int inputLength, int flags)
{
    if (argv[0] == NULL || argv[0][0] != 1 || argv[1] == NULL) return WASM_CMD_NO_PROCESSES;
    int rc = cmsCommand(argv[0][1] - '0', argv[1], strlen(argv[1]), input,
                        input == NULL ? 0 : inputLength, flags);
    return rc == -3 ? WASM_CMD_NOT_STARTED : rc;
}
/* CMS has one output: there is nothing for ERROR */
int orxWasmCommandResultLength(int which) { return which == 0 ? cmsOutputLength() : 0; }
void orxWasmCommandResultCopy(int which, char *buffer) { if (which == 0) cmsOutputCopy(buffer); }
}

/* ADDRESS CMS, COMMAND (and "") and CMSMIXED, as in the REXX of CMS */
class CmsShell : public HostShell
{
 public:
    const char *name() override { return "CMS"; }
    bool isEscape(char) override { return false; }
    bool runsBareCd() override { return false; }
    bool command(const char *environment, const char *command, char **argv,
                 char *shell, size_t, AutoFree &, bool &) override
    {
        int kind;
        if (strcasecmp(environment, "CMS") == 0) kind = 0;
        else if (*environment == 0 || strcasecmp(environment, "COMMAND") == 0) kind = 1;
        else if (strcasecmp(environment, "CMSMIXED") == 0) kind = 2;
        else return false;
        shell[0] = 1; shell[1] = '0' + kind; shell[2] = 0;
        argv[0] = shell; argv[1] = (char *)command; argv[2] = NULL;
        return true;
    }
    bool inProcess(RexxExitContext *, const char *, RexxObjectPtr &) override { return false; }
    int notStartedRc() override { return -3; }     /* as CMS */
};
HostShell *orxWasmShell()
{
    static CmsShell shell;
    cmsTerminalOnly();                 /* LINEIN() does not read the stack */
    return &shell;
}
