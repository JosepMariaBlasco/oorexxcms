/* the Simula compiler, as bytecode, on rxlean: standard input to standard output */
#include <stdio.h>
#include <stdlib.h>
#include "rxbin.h"
#include "rxvml.h"
static unsigned char image[] = {
#include "slim.inc"
};
#include "redir.h"
int main(int argc, char **argv) {
    if (redir(argc, argv)) return 28;
    const char *args[] = {"main"}, *error = NULL; int status = 0;
    rxvml_context *vm = rxvml_create(NULL, 0);
    if (!vm || rxvml_load_module_buffer(vm, image, sizeof image) <= 0) {
        fprintf(stderr, "Cannot load RXBIN: %s\n", rxbin_last_error()); return 1;
    }
    if (rxvml_run(vm, 0, args, &status)) {
        rxvml_last_error(vm, &error); fprintf(stderr, "%s\n", error ? error : "Execution failed"); status = 1;
    }
    rxvml_destroy(vm); return status;
}
