// C11 Gray-code learning lab. Build: cc -std=c11 -Wall -Wextra -Werror gray_code_lab.c -o gray_code_lab
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>

static uint32_t mask(unsigned w) { return (UINT32_C(1)<<w)-1; }
static void bits(uint32_t x,unsigned w) {
    for(unsigned i=w;i>0;--i) {
        putchar((x>>(i-1))&1?'1':'0');
        if(i>1 && (i-1)%4==0) putchar('_');
    }
}
static void show(const char *title,uint32_t x,unsigned w) {
    printf("%-32s",title); bits(x&mask(w),w); putchar('\n');
}
// ZipCPU: wgraynext = (wbinnext >> 1) ^ wbinnext
static uint32_t zip(uint32_t bin) { return bin^(bin>>1); }
// PULP: a_ext={1'b0,a_i}; z_o=a_i ^ a_ext[Width:1]
static uint32_t pulp(uint32_t bin,unsigned w) {
    uint32_t a_ext=bin; // zero-extended by one bit
    return (bin^(a_ext>>1))&mask(w);
}
// PULP inverse: z_o[i] = ^a_i[Width-1:i]
static uint32_t reduction(uint32_t gray,unsigned w,int trace) {
    uint32_t result=0;
    if(trace) puts("PULP: suffix reduction XOR of Gray bits");
    for(int i=(int)w-1;i>=0;--i) {
        unsigned parity=0;
        for(unsigned j=(unsigned)i;j<w;++j) parity^=(gray>>j)&1;
        result|=(uint32_t)parity<<i;
        if(trace) {
            printf("i=%2d suffix=",i); bits(gray>>i,w);
            printf(" XOR=%u partial=",parity);bits(result,w);putchar('\n');
        }
    }
    return result;
}
// Algebraic derivation: b[i] = b[i+1] XOR g[i].
static uint32_t chain(uint32_t gray,unsigned w,int trace) {
    uint32_t result=0;
    unsigned previous=0;
    if(trace) puts("Recursive decoder: b[i] = b[i+1] ^ gray[i]");
    for(int i=(int)w-1;i>=0;--i) {
        unsigned g=(gray>>i)&1;
        unsigned b=previous^g;
        result|=(uint32_t)b<<i;
        if(trace) {
            printf("i=%2d previous=%u gray=%u new=%u partial=",i,previous,g,b);
            bits(result,w);putchar('\n');
        }
        previous=b;
    }
    return result;
}
// Alternative parallel-prefix algorithm, not a direct copy of PULP.
static uint32_t parallel(uint32_t gray,unsigned w,int trace) {
    uint32_t x=gray;
    if(trace) { puts("Progressive shift/XOR decoder");show("Initial Gray",x,w); }
    for(unsigned s=1;s<w;s*=2) {
        uint32_t shifted=x>>s;
        if(trace) { printf("Shift by %u\n",s);show("x >> s",shifted,w); }
        x=(x^shifted)&mask(w);
        if(trace) show("x ^= x >> s",x,w);
    }
    return x;
}
static void demonstrate(uint32_t n,unsigned w) {
    n&=mask(w);
    puts("BINARY -> GRAY: compare the two source expressions");
    show("binary",n,w);
    show("PULP a_ext={1'b0,a_i}",n,w+1);
    show("PULP a_ext[Width:1]",n>>1,w);
    show("ZipCPU (n>>1)^n",zip(n),w);
    show("PULP a_i ^ a_ext[Width:1]",pulp(n,w),w);
    uint32_t g=zip(n)&mask(w);
    puts("\nGRAY -> BINARY: compare three algorithms");
    uint32_t a=reduction(g,w,1);
    putchar('\n');
    uint32_t b=chain(g,w,1);
    putchar('\n');
    uint32_t c=parallel(g,w,1);
    putchar('\n');
    show("PULP reduction result",a,w);
    show("Recursive result",b,w);
    show("Parallel-prefix result",c,w);
    printf("%s\n",(a==b&&b==c&&c==n)?"PASS: all recover original binary":"FAIL");
}
static int selftest(void) {
    unsigned long total=0;
    for(unsigned w=1;w<=16;++w) {
        uint32_t max=mask(w),prev=0;
        for(uint32_t n=0;n<=max;++n) {
            uint32_t g=zip(n)&max;
            if(g!=pulp(n,w)||reduction(g,w,0)!=n||
               chain(g,w,0)!=n||parallel(g,w,0)!=n) {
                fprintf(stderr,"FAIL width=%u value=%" PRIu32 "\n",w,n);return 1;
            }
            uint32_t diff=g^prev;
            if(n && (diff==0 || (diff&(diff-1))!=0)) {
                fprintf(stderr,"FAIL Gray transition width=%u n=%" PRIu32 "\n",w,n);return 1;
            }
            prev=g;
            ++total;
        }
        printf("PASS width=%u all %u patterns\n",w,max+1);
    }
    printf("PASS total=%lu values and adjacent transitions\n",total);
    return 0;
}
int main(int argc,char **argv) {
    if(argc==2 && strcmp(argv[1],"--test")==0) return selftest();
    if(argc<2 || argc>3) {
        fprintf(stderr,"Usage: %s <binary integer> [width 1..16] | --test\n",argv[0]);return 1;
    }
    char *end;
    unsigned long raw=strtoul(argv[1],&end,0);
    if(argv[1][0]=='-'||!*argv[1]||*end || raw>UINT32_MAX) return 1;
    unsigned long width=4;
    if(argc==3) {
        width=strtoul(argv[2],&end,0);
        if(argv[2][0]=='-'||!*argv[2]||*end) return 1;
    }
    if(width<1 || width>16) {fputs("Width must be 1..16\n",stderr);return 1;}
    demonstrate((uint32_t)raw,(unsigned)width);
    return 0;
}
