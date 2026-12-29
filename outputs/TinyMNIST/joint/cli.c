#include <stdio.h>
#include "classifier.c"
int main(void) {
    unsigned char p[784];
    while(fread(p,1,784,stdin)==784) putchar(f(p));
}
