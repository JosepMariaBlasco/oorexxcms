#include <stdio.h>
int main(void)
{
    int i, n = 0;
    for (i = 1; i <= 100; i++) n += i;
    printf("Hello, CMS. The sum is %d\n", n);
    return 0;
}
