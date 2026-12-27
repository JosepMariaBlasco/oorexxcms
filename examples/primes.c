/* clang --target=wasm32-wasi -O2 -s -o primes.wasm primes.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 100, i, j, k = 0; char *s = malloc(n + 1);
    memset(s, 1, n + 1);
    for (i = 2; i <= n; i++) if (s[i]) {
        k++; if (n <= 100) printf("%d ", i);
        for (j = 2 * i; j <= n; j += i) s[j] = 0;
    }
    printf("%s%d primes up to %d\n", n <= 100 ? "\n" : "", k, n);
    return 0;
}
