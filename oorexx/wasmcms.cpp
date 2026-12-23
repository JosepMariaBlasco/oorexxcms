/* ooRexx on WASM/CMS: what its WebAssembly layer lets a host say
   (common/platform/hosted/SysWasmHost.hpp, interpreter/platform/hosted/
   SystemCommandsHosted.hpp), linked into rexx.wasm. Needs ORX_WASM */
#include <stddef.h>
#include <string.h>
#include <strings.h>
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

IMPORT("stack_low") int cmsStackLow(void);
IMPORT("terminal_only") void cmsTerminalOnly(void);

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
/* the first word of PARSE SOURCE */
const char *orxWasmPlatformName() { return "CMS"; }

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
