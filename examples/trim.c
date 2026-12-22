/* A file that came in cards ends with a filling: this gives it its true
   length. TRIM name length
   clang --target=wasm32-wasip1 -O2 -s -o trim.wasm trim.c */
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv)
{
    FILE *f; char *b; size_t n, k;
    if (argc != 3) { puts("TRIM name length"); return 24; }
    n = strtoul(argv[2], 0, 10); b = malloc(n ? n : 1);
    f = fopen(argv[1], "rb");
    if (!f) { printf("%s not found\n", argv[1]); return 28; }
    k = b ? fread(b, 1, n, f) : 0; fclose(f);
    if (k != n) { printf("only %lu bytes\n", (unsigned long)k); return 8; }
    f = fopen(argv[1], "wb");
    if (!f || fwrite(b, 1, n, f) != n || fclose(f)) {
        puts("not written"); return 12;
    }
    printf("%s: %lu bytes\n", argv[1], (unsigned long)n); return 0;
}
