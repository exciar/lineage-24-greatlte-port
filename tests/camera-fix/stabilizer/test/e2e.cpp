// e2e clip first count shake out: old and new stabilizer on real frames (made shakier by a known shake); what is left is measured with the new model
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <algorithm>
#include <deque>
#include <vector>
#include <chrono>
namespace Old {
#include "old/VideoStabilizer.cpp"
}
#include "VideoStabilizer.h"
static Motion kn(int i,double s){double t=i/30.;Motion m;m.x=s*(18*sin(6.28*1.0*t)+6*sin(6.28*2.3*t+1)+1.5*sin(6.28*6*t));m.y=s*(14*fabs(sin(3.14*2*t))+5*sin(6.28*1.4*t)+1.5*sin(6.28*7*t+2));m.a=s*.008*sin(6.28*1.1*t+.5);return m;}
int main(int c,char**v){int w=1920,h=1080,a=atoi(v[2]),n=atoi(v[3]);double sh=atof(v[4]);size_t F=w*h*3/2;std::vector<uint8_t>b(F),q(F),o(F);FILE*f=fopen(v[1],"rb");double z=1.15,mx=(z-1)/2/z*.9*w,my=(z-1)/2/z*.9*h;
Old::MotionEstimator oe;Old::PathSmoother os(mx,my,0);MotionEstimator ne,r0,r1,r2;PathSmoother ns(mx,my);
for(int i=a;i<a+n;i++){fseeko(f,(off_t)i*F,0);if(fread(&b[0],1,F,f)!=F)break;if(sh>0){warpRows(&b[0],&b[w*h],w,&q[0],&q[w*h],w,w,h,kn(i,sh),1.08,0,h);}else q=b;
Motion m0=r0.next(&q[0],w,h,w);Old::Motion oc;os.push(oe.next(&q[0],w,h,w));os.pop(oc);Old::warpRows(&q[0],&q[w*h],w,&o[0],&o[w*h],w,w,h,oc,z,0,h);Motion m1=r1.next(&o[0],w,h,w);
Motion nc=ns.next(ne.next(&q[0],w,h,w));warpRows(&q[0],&q[w*h],w,&o[0],&o[w*h],w,w,h,nc,z,0,h);Motion m2=r2.next(&o[0],w,h,w);
if(i>a)printf("%d %d %d %d %d %d %.3f %.3f %.5f %.3f %.3f %.5f %.3f %.3f %.5f %.1f %.1f\n",i,oe.ok(),ne.ok(),r0.ok(),r1.ok(),r2.ok(),m0.x,m0.y,m0.a,m1.x,m1.y,m1.a,m2.x,m2.y,m2.a,hypot(oc.x/mx,oc.y/my),hypot(nc.x/mx,nc.y/my));}}
