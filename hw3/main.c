#include "life.h"
#include <errno.h>
#include <inttypes.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { SEQ, BASIC, PERSISTENT, OMP, MODES };
static const char *names[] = {"seq", "pthread", "persistent", "omp"};
static void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) { perror("malloc"); exit(EXIT_FAILURE); }
    return p;
}
static int run(int mode, uint8_t *a, uint8_t *b, size_t h, size_t w,
               size_t steps, uint64_t *alive, size_t threads) {
    switch (mode) {
        case SEQ: return simulate_seq(a,b,h,w,steps,alive);
        case BASIC: return simulate_pthreads(a,b,h,w,steps,alive,threads);
        case PERSISTENT: return simulate_persistent(a,b,h,w,steps,alive,threads);
        case OMP: return simulate_openmp(a,b,h,w,steps,alive,threads);
        default: return LIFE_ERROR;
    }
}
static uint8_t *final_grid(uint8_t *a, uint8_t *b, size_t steps) {
    return steps % 2 ? b : a;
}
static void reset(uint8_t *a, uint8_t *b, uint64_t *alive,
                  const uint8_t *initial, size_t n, size_t steps) {
    memcpy(a,initial,n); memset(b,0xA5,n);
    if (steps) memset(alive,0xFF,steps*sizeof(*alive));
}
static void fill(uint8_t *a, size_t n, uint32_t seed) {
    /* Deterministic generator, identical input for all modes. */
    uint32_t s = seed;
    for (size_t i=0; i<n; ++i) {
        s = s * UINT32_C(1664525) + UINT32_C(1013904223);
        a[i] = (s >> 24) < 77;
    }
}
static int fixture(int mode, const char *label, size_t h, size_t w,
                   size_t steps, size_t t, const char *initial,
                   const char *expected, const uint64_t *counts) {
    size_t n=h*w;
    uint8_t *a=xmalloc(n), *b=xmalloc(n), *input=xmalloc(n);
    uint64_t *alive=steps?xmalloc(steps*sizeof(*alive)):NULL;
    for(size_t i=0;i<n;++i) input[i]=(uint8_t)(initial[i]-'0');
    reset(a,b,alive,input,n,steps);
    int rc=run(mode,a,b,h,w,steps,alive,t), ok=rc==LIFE_OK;
    for(size_t i=0;ok && i<n;++i)
        ok=final_grid(a,b,steps)[i]==(uint8_t)(expected[i]-'0');
    if (ok && steps) ok=memcmp(alive,counts,steps*sizeof(*alive))==0;
    printf("%-11s %-20s %s%s\n",names[mode],label,ok?"PASS":"FAIL",
           rc==LIFE_TODO?" (not implemented)":"");
    free(a);free(b);free(input);free(alive);return !ok;
}
static int test_mode(int mode) {
    int fails=0;
    const uint64_t zero[]={0}, four[]={4,4}, three[]={3}, threes[]={3,3},
                   corner[]={4};
    const char *horizontal="00000" "00000" "01110" "00000" "00000";
    const char *vertical  ="00000" "00100" "00100" "00100" "00000";
    fails+=fixture(mode,"zero generations",2,3,0,4,"101010","101010",NULL);
    fails+=fixture(mode,"one cell",1,1,1,4,"1","0",zero);
    fails+=fixture(mode,"dead grid",2,3,1,4,"000000","000000",zero);
    fails+=fixture(mode,"stable block",3,4,2,2,"0000" "0110" "0110",
                   "0000" "0110" "0110",four);
    fails+=fixture(mode,"blinker odd",5,5,1,3,horizontal,vertical,three);
    fails+=fixture(mode,"blinker even",5,5,2,3,horizontal,horizontal,threes);
    fails+=fixture(mode,"corner birth",3,3,1,5,"110" "100" "000",
                   "110" "110" "000",corner);
    return fails;
}
static double now(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC,&ts)!=0) {
        perror("clock_gettime"); exit(EXIT_FAILURE);
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec*1e-9;
}
static int cmp_double(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static int bench(size_t h,size_t w,size_t steps,size_t t,size_t reps,uint32_t seed) {
    size_t n=h*w;
    uint8_t *input=xmalloc(n), *a=xmalloc(n), *b=xmalloc(n), *ref=xmalloc(n);
    uint64_t *alive=steps?xmalloc(steps*sizeof(*alive)):NULL;
    uint64_t *counts=steps?xmalloc(steps*sizeof(*counts)):NULL;
    double *times=xmalloc(reps*sizeof(*times));
    int status=EXIT_FAILURE;
    fill(input,n,seed);reset(a,b,alive,input,n,steps);
    if(run(SEQ,a,b,h,w,steps,alive,1)!=LIFE_OK) {
        fprintf(stderr,"Implement the sequential version first.\n"); goto done;
    }
    memcpy(ref,final_grid(a,b,steps),n);
    if(steps)memcpy(counts,alive,steps*sizeof(*counts));
    double baseline=0;
    puts("mode,height,width,steps,requested_threads,repeats,seed,median_seconds,speedup");
    for(int mode=0;mode<MODES;++mode) {
        size_t nt=mode==SEQ?1:t;
        for(size_t k=0;k<reps;++k) {
            reset(a,b,alive,input,n,steps);
            double start=now();int rc=run(mode,a,b,h,w,steps,alive,nt);
            times[k]=now()-start;
            if(rc!=LIFE_OK || memcmp(ref,final_grid(a,b,steps),n)!=0 ||
               (steps && memcmp(counts,alive,steps*sizeof(*counts))!=0)) {
                fprintf(stderr,"%s failed (rc=%d or output mismatch).\n",names[mode],rc);
                goto done;
            }
        }
        qsort(times,reps,sizeof(*times),cmp_double);
        double med=(reps%2)?times[reps/2]:(times[reps/2-1]+times[reps/2])/2;
        if(mode==SEQ)baseline=med;
        printf("%s,%zu,%zu,%zu,%zu,%zu,%" PRIu32 ",%.9f,%.5f\n",
               names[mode],h,w,steps,nt,reps,seed,med,med>0?baseline/med:0.0);
    }
    status=EXIT_SUCCESS;
 done:
    free(input);free(a);free(b);free(ref);free(alive);free(counts);free(times);
    return status;
}
static int parse(const char *s, uintmax_t lo,uintmax_t hi,size_t *out) {
    if(!*s)return 0;
    for(const char *p=s;*p;++p) if(*p<'0'||*p>'9')return 0;
    char *end;errno=0;uintmax_t v=strtoumax(s,&end,10);
    if(errno||*end||v<lo||v>hi||v>SIZE_MAX)return 0;
    *out=(size_t)v;return 1;
}
int main(int argc,char **argv) {
    omp_set_dynamic(0);
    if((argc==2||argc==3)&&strcmp(argv[1],"test")==0) {
        int fail=0,found=0;
        for(int m=0;m<MODES;++m) if(argc==2||strcmp(argv[2],names[m])==0) {
            fail+=test_mode(m);found=1;
        }
        if(found)return fail?EXIT_FAILURE:EXIT_SUCCESS;
    }
    if(argc==8&&strcmp(argv[1],"bench")==0) {
        size_t h,w,s,t,r,seed;
        if(parse(argv[2],1,4096,&h)&&parse(argv[3],1,4096,&w)&&
           parse(argv[4],0,1000,&s)&&parse(argv[5],1,64,&t)&&
           parse(argv[6],1,15,&r)&&parse(argv[7],0,UINT32_MAX,&seed))
            return bench(h,w,s,t,r,(uint32_t)seed);
    }
    fprintf(stderr,"Usage:\n  %s test [seq|pthread|persistent|omp]\n"
                   "  %s bench HEIGHT WIDTH STEPS THREADS REPEATS SEED\n",argv[0],argv[0]);
    return EXIT_FAILURE;
}
