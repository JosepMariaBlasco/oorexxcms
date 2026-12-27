/* clang --target=wasm32-wasi -O2 -s -o hello.wasm hello.c */
#include <stdio.h>
#include <string.h>
int main(int argc, char **argv)
{
    int i;
    printf("Hello, CMS. This is WebAssembly. Café, naïve: ¿piñata?\n");
    for (i = 1; i < argc; i++) printf("  %d: %s\n", i, argv[i]);
    printf("0.1 + 0.2 = %.17g\n", strlen(argv[0]) * 0 + 0.1 + 0.2);
    return 0;
}
