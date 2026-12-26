#include "VideoStabilizer.h"
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <sched.h>
extern int kModel;
static double ms(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){kModel=atoi(v[3]);int w=1920,h=1080,n=12;std::vector<uint8_t>a((size_t)w*h*n);FILE*f=fopen(v[2],"rb");if(!f||fread(&a[0],1,a.size(),f)!=a.size())return 1;cpu_set_t s;CPU_ZERO(&s);int p=atoi(v[1]);for(int i=p;i<p+4;i++)CPU_SET(i,&s);sched_setaffinity(0,sizeof s,&s);
MotionEstimator e;double T=0,W=0;int k=0;for(int r=0;r<8;r++)for(int i=0;i<n;i++){double t=ms();Motion m=e.next(&a[(size_t)w*h*i],w,h,w);t=ms()-t;if(r||i){T+=t;W=std::max(W,t);k++;}}printf("variant %d cpu %d-%d: measure %.1f ms, longest %.1f\n",kModel,p,p+3,T/k,W);}
