#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/resource.h>
static double stamp(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static double frames[100000][3],startTime,cpuStart;
static int samples;
static int record(double t,double rendered,double end){
 if(!startTime){startTime=t;cpuStart=clock();}
 if(end-startTime<1)return 1;
 if(!samples)cpuStart=clock();
 frames[samples][0]=(end-t)*1000;
 frames[samples][1]=(rendered-t)*1000;
 frames[samples++][2]=(end-rendered)*1000;
 return end-startTime<5 && samples<100000;
}
static void report(void){
 struct rusage r;getrusage(RUSAGE_SELF,&r);
 printf("MEASURE %d %.5f %ld %ld\n",samples,(clock()-cpuStart)/CLOCKS_PER_SEC,r.ru_maxrss,r.ru_majflt);
 for(int i=0;i<samples;i++)printf("T %.6f %.6f %.6f\n",frames[i][0],frames[i][1],frames[i][2]);
}
