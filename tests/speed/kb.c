/* kb: kernel paths, best of 5, ns per operation; run pinned with a fixed clock.  kb load SECONDS: all cores busy, prints work done, clocks and temperature */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sched.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <sys/stat.h>
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e9+t.tv_nsec;}
#define B(name,N,body) do{double b=1e18;for(int r=0;r<5;r++){double t=now();for(int i=0;i<(N);i++){body;}t=(now()-t)/(N);if(t<b)b=t;}printf("%-12s %9.0f\n",name,b);}while(0)
static volatile long work[8];static volatile int stop;
static void*spin(void*a){long k=(long)a;cpu_set_t s;CPU_ZERO(&s);CPU_SET(k,&s);sched_setaffinity(0,sizeof s,&s);double x=1.1;float v[16];for(int i=0;i<16;i++)v[i]=i+k;while(!stop){for(int i=0;i<20000;i++){for(int j=0;j<16;j++)v[j]=v[j]*1.0001f+0.5f;x=x*1.0000001+1e-9;}asm volatile(""::"r"(v),"w"(x):"memory");work[k]++;}return 0;}
static long rd(const char*p){char b[64]={0};int f=open(p,O_RDONLY);if(f<0)return -1;read(f,b,60);close(f);return atol(b);}
int main(int c,char**v){setvbuf(stdout,0,_IONBF,0);if(c>2){pthread_t t[8];for(long i=0;i<8;i++)pthread_create(t+i,0,spin,(void*)i);int S=atoi(v[2]);long pb=0,pl=0;for(int s=0;s<S;s+=10){sleep(10);long b=0,l=0;for(int i=0;i<4;i++)l+=work[i],b+=work[i+4];printf("%3d s big %ld little %ld clock %ld/%ld chip %ld C battery %ld\n",s+10,b-pb,l-pl,rd("/sys/devices/system/cpu/cpu4/cpufreq/scaling_cur_freq")/1000,rd("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq")/1000,rd("/sys/class/thermal/thermal_zone0/temp")/1000,rd("/sys/class/power_supply/battery/temp"));pb=b;pl=l;}stop=1;return 0;}
 static char buf[65536];int p[2],q[2];pipe(p);pipe(q);int f=open("/data/local/tmp/part/hog",O_RDONLY);char fn[]="/data/local/tmp/part/kbf";int g=open(fn,O_CREAT|O_RDWR|O_TRUNC,0600);for(int i=0;i<64;i++)write(g,buf,65536);struct stat st;
 B("syscall",200000,syscall(SYS_getppid));B("stat",50000,stat(fn,&st));B("open+close",30000,close(open(fn,O_RDONLY)));B("read 64k",5000,pread(g,buf,65536,(i&63)*65536));B("write 64k",1000,pwrite(g,buf,65536,(i&63)*65536));
 B("page fault",40,{char*m=mmap(0,4<<20,3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);for(int k=0;k<4<<20;k+=4096)m[k]=1;munmap(m,4<<20);});B("fork+wait",200,{pid_t x=fork();if(!x)_exit(0);waitpid(x,0,0);});
 if(!fork()){char z;while(read(p[0],&z,1)==1)write(q[1],&z,1);_exit(0);}char z=1;B("pipe switch",20000,{write(p[1],&z,1);read(q[0],&z,1);});unlink(fn);close(p[1]);_exit(0);}
