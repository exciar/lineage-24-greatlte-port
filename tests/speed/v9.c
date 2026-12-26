/* v9 file codec csd(0|1) [out.txt]: decode a whole clip to memory, one hash of the visible luma and chroma per frame, time and CPU use */
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
static long busy(void){FILE*f=fopen("/proc/stat","r");long a[8]={0};fscanf(f,"cpu %ld %ld %ld %ld %ld %ld %ld %ld",a,a+1,a+2,a+3,a+4,a+5,a+6,a+7);fclose(f);return a[0]+a[1]+a[2]+a[5]+a[6];}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static uint32_t h;static void H(uint8_t b){h=(h^b)*16777619u;}
int main(int c,char**v){setvbuf(stdout,0,_IONBF,0);int fd=open(v[1],O_RDONLY);struct stat st;fstat(fd,&st);AMediaExtractor*x=AMediaExtractor_new();if(AMediaExtractor_setDataSourceFd(x,fd,0,st.st_size)){puts("open fail");return 1;}
 AMediaFormat*f=0;const char*m=0;for(size_t i=0;i<AMediaExtractor_getTrackCount(x);i++){f=AMediaExtractor_getTrackFormat(x,i);AMediaFormat_getString(f,"mime",&m);if(!strncmp(m,"video/",6)){AMediaExtractor_selectTrack(x,i);break;}}
 int W,Ht;AMediaFormat_getInt32(f,"width",&W);AMediaFormat_getInt32(f,"height",&Ht);AMediaFormat*g=f;
 if(!atoi(v[3])){g=AMediaFormat_new();AMediaFormat_setString(g,"mime",m);AMediaFormat_setInt32(g,"width",W);AMediaFormat_setInt32(g,"height",Ht);AMediaFormat_setInt32(g,"max-input-size",4<<20);}
 AMediaFormat_setInt32(g,"color-format",0x7f420888);
 AMediaCodec*k=AMediaCodec_createCodecByName(v[2]);if(!k){puts("no codec");return 1;}int e=AMediaCodec_configure(k,g,0,0,0);if(e||(e=AMediaCodec_start(k))){printf("codec fail %d\n",e);return 1;}
 FILE*o=c>4?fopen(v[4],"w"):0;int eos=0,ni=0,no=0,w=W,ht=Ht,sd=W,sl=Ht,cf=0,l=0,t=0;double T=now(),last=T;long B=busy();
 while(now()-last<4){if(!eos){ssize_t i=AMediaCodec_dequeueInputBuffer(k,2000);if(i>=0){size_t z;uint8_t*b=AMediaCodec_getInputBuffer(k,i,&z);ssize_t n=AMediaExtractor_readSampleData(x,b,z);static int64_t off,lt;if(n<0&&getenv("NEXT")){int f2=open(getenv("NEXT"),O_RDONLY);fstat(f2,&st);unsetenv("NEXT");x=AMediaExtractor_new();AMediaExtractor_setDataSourceFd(x,f2,0,st.st_size);AMediaExtractor_selectTrack(x,0);off=lt+33333;n=AMediaExtractor_readSampleData(x,b,z);}if(n<0){eos=1;AMediaCodec_queueInputBuffer(k,i,0,0,0,4);}else{ni++;lt=AMediaExtractor_getSampleTime(x)+off;AMediaCodec_queueInputBuffer(k,i,0,n,lt,0);AMediaExtractor_advance(x);}}else if(i<-1){printf("input error %zd\n",i);break;}}
  AMediaCodecBufferInfo bi;ssize_t q=AMediaCodec_dequeueOutputBuffer(k,&bi,2000);if(q==-2){AMediaFormat*F=AMediaCodec_getOutputFormat(k);sd=w=0;AMediaFormat_getInt32(F,"width",&w);AMediaFormat_getInt32(F,"height",&ht);sl=ht;sd=w;AMediaFormat_getInt32(F,"stride",&sd);AMediaFormat_getInt32(F,"slice-height",&sl);AMediaFormat_getInt32(F,"color-format",&cf);int32_t r;if(AMediaFormat_getRect(F,"crop",&l,&t,&r,&e)){w=r-l+1;ht=e-t+1;}printf("format %dx%d stride %d slice %d color %d\n",w,ht,sd,sl,cf);}
  else if(q<-3){printf("codec error %zd\n",q);break;}else if(q>=0){last=now();{AMediaFormat*F=AMediaCodec_getBufferFormat(k,q);AMediaFormat_getInt32(F,"width",&w);AMediaFormat_getInt32(F,"height",&ht);sl=ht;sd=w;AMediaFormat_getInt32(F,"stride",&sd);AMediaFormat_getInt32(F,"slice-height",&sl);int32_t r;if(AMediaFormat_getRect(F,"crop",&l,&t,&r,&e)){w=r-l+1;ht=e-t+1;}if(bi.size&&(size_t)sd*sl*3/2>(size_t)bi.size+sd)sl=bi.size*2/3/sd;AMediaFormat_delete(F);}if(bi.size>0){size_t z;uint8_t*b=AMediaCodec_getOutputBuffer(k,q,&z);if(b&&o){b+=bi.offset;h=2166136261u;for(int y=0;y<ht;y++)for(int i=0;i<w;i++)H(b[y*sd+i]);uint32_t hy=h;h=2166136261u;uint8_t*C=b+(size_t)sd*sl;int cw=(w+1)/2,ch=(ht+1)/2;for(int p=0;p<2;p++)for(int y=0;y<ch;y++)for(int i=0;i<cw;i++)H(cf==19?C[p*(size_t)(sd/2)*(sl/2)+y*(sd/2)+i]:C[y*sd+2*i+p]);fprintf(o,"%lld %dx%d %08x %08x\n",(long long)bi.presentationTimeUs,w,ht,hy,h);}no++;}int en=bi.flags&4;if(getenv("PACE")){double u=T+no/30.;while(now()<u)usleep(2000);}AMediaCodec_releaseOutputBuffer(k,q,0);if(en)break;}}
 T=now()-T;printf("in %d out %d in %.2f s = %.0f fps, cpu %.2f s\n",ni,no,T,no/T,(busy()-B)/100.);if(o)fclose(o);AMediaCodec_stop(k);AMediaCodec_delete(k);_exit(0);}
