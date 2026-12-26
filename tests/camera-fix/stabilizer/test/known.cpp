// known.cpp clip first count model: adds a known shake and compares what is measured with and without it
#include "VideoStabilizer.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <chrono>
extern int kModel;
static Motion kn(int i){double t=i/30.;Motion m;m.x=18*sin(6.28*1.0*t)+6*sin(6.28*2.3*t+1)+3*sin(6.28*6*t);m.y=14*fabs(sin(3.14*2*t))+5*sin(6.28*1.4*t)+3*sin(6.28*7*t+2);m.a=.008*sin(6.28*1.1*t+.5);return m;}
int main(int c,char**v){int w=1920,h=1080,a=atoi(v[2]),n=atoi(v[3]);kModel=atoi(v[4]);size_t F=w*h*3/2;std::vector<uint8_t>b(F),p(F),q(F);MotionEstimator e0,e1;FILE*f=fopen(v[1],"rb");double T=0;
for(int i=a;i<a+n;i++){fseeko(f,(off_t)i*F,0);if(fread(&b[0],1,F,f)!=F)break;warpRows(&b[0],&b[w*h],w,&p[0],&p[w*h],w,w,h,Motion(),1.12,0,h);warpRows(&b[0],&b[w*h],w,&q[0],&q[w*h],w,w,h,kn(i),1.12,0,h);
auto t0=std::chrono::steady_clock::now();Motion m0=e0.next(&p[0],w,h,w);T+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();Motion m1=e1.next(&q[0],w,h,w);if(i==a)continue;
Motion k0=kn(i-1),k1=kn(i);printf("%d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.2f\n",i,(int)e0.ok(),(int)e1.ok(),e0.fit(),e1.fit(),m0.x,m0.y,m0.a,m1.x-m0.x-(k1.x-k0.x),m1.y-m0.y-(k1.y-k0.y),(m1.a-m0.a-(k1.a-k0.a))*57.3,hypot(k1.x-k0.x,k1.y-k0.y),T/(i-a+1));}}
