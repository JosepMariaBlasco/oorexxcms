/* ooRexx on WASM/CMS: what its WebAssembly layer lets a host say
   (common/platform/hosted/SysWasmHost.hpp, interpreter/platform/hosted/
   SystemCommandsHosted.hpp), linked into rexx.wasm. Needs ORX_WASM */
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include "SysWasmHost.hpp"
#include "SystemCommandsHosted.hpp"
#define IMPORT(n) __attribute__((import_module("wasmcms"), import_name(n)))
extern "C" {
IMPORT("command") int cmsCommand(int kind, const char *command, size_t length,
                                 const char *input, size_t inputLength, int flags);
IMPORT("output_length") int cmsOutputLength(void);
IMPORT("output_copy") void cmsOutputCopy(char *buffer);

/* 16 MB for everything: a new thread's stack, not 8 MB */
size_t orxWasmThreadStackSize(size_t requested)
{ return requested > 262144 ? 262144 : requested; }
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

/* ADDRESS CMS (and "", SYSTEM), COMMAND and CP */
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
        if (*environment == 0 || strcasecmp(environment, "CMS") == 0 || strcasecmp(environment, "SYSTEM") == 0) kind = 0;
        else if (strcasecmp(environment, "COMMAND") == 0) kind = 1;
        else if (strcasecmp(environment, "CP") == 0) kind = 2;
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
    return &shell;
}
