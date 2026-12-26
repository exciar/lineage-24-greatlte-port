#define private public
#include "hwc2on1adapter/HWC2On1Adapter.h"
#undef private
#include <hardware/hwcomposer.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <map>
using namespace android;
static native_handle_t H[64]; static const hwc_procs_t* procs; static int fails;
#define CHECK(x) do{ if(!(x)){ printf("FAIL line %d: %s\n",__LINE__,#x); fails++; } }while(0)
// libexynosdisplay.so: layers start at 0x28 and are 0x80 bytes apart, whatever the header says
static hwc_layer_1_t& LAYER(hwc_display_contents_1_t*c,size_t l){ return *(hwc_layer_1_t*)((char*)c+0x28+l*0x80); }
struct Rec{ bool prep[3]; bool set[3]; size_t layers[3]; const void* fb[3]; int fences[3]; }; static Rec last;
static int nprep,nset; static int monW=1920; static bool forceClient[3]; static bool geom[3];
static int nfd(){ int n=0; DIR*d=opendir("/proc/self/fd"); while(readdir(d)) n++; closedir(d); return n; }
static int newfd(){ return open("/dev/null",O_RDONLY); }
static int prep(hwc_composer_device_1*, size_t n, hwc_display_contents_1_t** c){ nprep++; CHECK(n==3);
  for(int d=0;d<3;d++){ last.prep[d]=c[d]!=nullptr; if(!c[d]) continue; geom[d]=c[d]->flags&HWC_GEOMETRY_CHANGED;
    for(size_t l=0;l<c[d]->numHwLayers;l++){ auto&L=LAYER(c[d],l); CHECK(L.acquireFenceFd==-1);
      if(L.compositionType==HWC_FRAMEBUFFER && !(L.flags&HWC_SKIP_LAYER) && !forceClient[d]) L.compositionType=HWC_OVERLAY; } }
  return 0; }
static int set_(hwc_composer_device_1*, size_t n, hwc_display_contents_1_t** c){ nset++; CHECK(n==3);
  for(int d=0;d<3;d++){ last.set[d]=c[d]!=nullptr; last.fences[d]=0; if(!c[d]) continue; last.layers[d]=c[d]->numHwLayers;
    for(size_t l=0;l<c[d]->numHwLayers;l++){ auto&L=LAYER(c[d],l); if(L.acquireFenceFd>=0){ last.fences[d]++; CHECK(fcntl(L.acquireFenceFd,F_GETFD)>=0); close(L.acquireFenceFd);} 
      CHECK(L.handle>=&H[0]&&L.handle<&H[64]); if(l+1==c[d]->numHwLayers) CHECK(L.compositionType==HWC_FRAMEBUFFER_TARGET); if(L.compositionType==HWC_FRAMEBUFFER) CHECK(L.acquireFenceFd==-1);
      if(L.compositionType==HWC_FRAMEBUFFER_TARGET) last.fb[d]=L.handle; L.releaseFenceFd=newfd(); }
    c[d]->retireFenceFd=newfd(); }
  return 0; }
static int cfgs(hwc_composer_device_1*,int,uint32_t*c,size_t*n){ c[0]=0;*n=1; return 0; }
static int attrs(hwc_composer_device_1*,int d,uint32_t,const uint32_t*a,int32_t*v){ for(int i=0;a[i]!=HWC_DISPLAY_NO_ATTRIBUTE;i++) switch(a[i]){case HWC_DISPLAY_VSYNC_PERIOD:v[i]=16666667;break;case HWC_DISPLAY_WIDTH:v[i]=d?monW:1440;break;case HWC_DISPLAY_HEIGHT:v[i]=d?1080:2960;break;case HWC_DISPLAY_DPI_X:case HWC_DISPLAY_DPI_Y:v[i]=125000;break;default:return -22;} return 0; }
static int nPower; static int pwr(hwc_composer_device_1*,int,int){ nPower++; return 0; }
static std::map<hwc2_display_t,int> plugged; static hwc2_display_t phone,mon;
static void hot(hwc2_callback_data_t,hwc2_display_t d,int32_t c){ plugged[d]=c; if(!phone) phone=d; else if(c==1) mon=d; }
#define FN(t,f) ((t)a->getFunction(a,f))
struct Scr{ hwc2_display_t d; std::vector<hwc2_layer_t> L; int seq=0; };
static hwc2_device_t* a; 
static void addLayer(Scr&s,int z){ hwc2_layer_t l; CHECK(FN(HWC2_PFN_CREATE_LAYER,HWC2_FUNCTION_CREATE_LAYER)(a,s.d,&l)==0); FN(HWC2_PFN_SET_LAYER_COMPOSITION_TYPE,HWC2_FUNCTION_SET_LAYER_COMPOSITION_TYPE)(a,s.d,l,HWC2_COMPOSITION_DEVICE); FN(HWC2_PFN_SET_LAYER_Z_ORDER,HWC2_FUNCTION_SET_LAYER_Z_ORDER)(a,s.d,l,z); s.L.push_back(l);}
static int validate(Scr&s,bool newbuf=true){ int k=0; if(newbuf) for(auto l:s.L) CHECK(FN(HWC2_PFN_SET_LAYER_BUFFER,HWC2_FUNCTION_SET_LAYER_BUFFER)(a,s.d,l,&H[(s.d*8+k++)%64],newfd())==0);
  uint32_t t,r; int e=FN(HWC2_PFN_VALIDATE_DISPLAY,HWC2_FUNCTION_VALIDATE_DISPLAY)(a,s.d,&t,&r); if(e==HWC2_ERROR_HAS_CHANGES) FN(HWC2_PFN_ACCEPT_DISPLAY_CHANGES,HWC2_FUNCTION_ACCEPT_DISPLAY_CHANGES)(a,s.d); return e; }
static int present(Scr&s){ hwc_region_t rg{}; CHECK(FN(HWC2_PFN_SET_CLIENT_TARGET,HWC2_FUNCTION_SET_CLIENT_TARGET)(a,s.d,&H[40+s.d],newfd(),0,rg)==0); int32_t f=-1; int e=FN(HWC2_PFN_PRESENT_DISPLAY,HWC2_FUNCTION_PRESENT_DISPLAY)(a,s.d,&f); if(f>=0) close(f);
  uint32_t n=0; if(e==0){ FN(HWC2_PFN_GET_RELEASE_FENCES,HWC2_FUNCTION_GET_RELEASE_FENCES)(a,s.d,&n,nullptr,nullptr); std::vector<hwc2_layer_t> l(n); std::vector<int32_t> fs(n); FN(HWC2_PFN_GET_RELEASE_FENCES,HWC2_FUNCTION_GET_RELEASE_FENCES)(a,s.d,&n,l.data(),fs.data()); for(int x:fs) close(x);} return e; }
int main(){ static hw_module_t m{}; m.author="t";m.name="t";m.id="hwcomposer"; static hwc_composer_device_1 dev{}; dev.common.version=HWC_DEVICE_API_VERSION_1_5; dev.common.module=&m; dev.common.close=[](hw_device_t*){return 0;};
  dev.prepare=prep; dev.set=set_; dev.getDisplayConfigs=cfgs; dev.getDisplayAttributes=attrs; dev.setPowerMode=pwr; dev.registerProcs=[](hwc_composer_device_1*,hwc_procs_t const*p){procs=p;}; dev.getActiveConfig=[](hwc_composer_device_1*,int){return 0;}; dev.setActiveConfig=[](hwc_composer_device_1*,int,int){return 0;}; dev.query=[](hwc_composer_device_1*,int,int*v){*v=0;return 0;}; dev.eventControl=[](hwc_composer_device_1*,int,int,int){return 0;}; dev.dump=[](hwc_composer_device_1*,char*,int){};
  auto* ad=new HWC2On1Adapter(&dev); a=ad; CHECK(FN(HWC2_PFN_REGISTER_CALLBACK,HWC2_FUNCTION_REGISTER_CALLBACK)(a,HWC2_CALLBACK_HOTPLUG,nullptr,(hwc2_function_pointer_t)hot)==0); CHECK(phone!=0);
  Scr P{phone}; addLayer(P,0); addLayer(P,1); CHECK(validate(P)>=0); CHECK(present(P)==0); CHECK(last.set[0]&&!last.set[1]&&last.layers[0]==3); CHECK(last.fences[0]==3);
  procs->hotplug(procs,1,1); CHECK(mon!=0); Scr E{mon}; addLayer(E,0);
  auto power=FN(HWC2_PFN_SET_POWER_MODE,HWC2_FUNCTION_SET_POWER_MODE); CHECK(power(a,E.d,HWC2_POWER_MODE_ON)==0&&nPower==1);
  // monitor-only frames never set the phone
  for(int i=0;i<50;i++){ CHECK(validate(E)!=HWC2_ERROR_BAD_DISPLAY); CHECK(last.prep[0]&&last.prep[1]); CHECK(present(E)==0); CHECK(!last.set[0]&&last.set[1]); CHECK(last.fb[1]==&H[40+E.d]); CHECK(last.fences[1]==2);} 
  // both, one after the other
  for(int i=0;i<50;i++){ validate(P); CHECK(present(P)==0); CHECK(last.set[0]&&!last.set[1]); validate(E); CHECK(present(E)==0); CHECK(!last.set[0]&&last.set[1]); }
  // unaccepted changes of the phone must not block the monitor (old failure)
  forceClient[0]=true; validate(E,true); CHECK(present(E)==0); validate(P); CHECK(present(P)==0); forceClient[0]=false;
  // validated phone, then monitor frame, then phone present
  validate(P); validate(E); CHECK(present(E)==0); CHECK(present(P)==0); validate(P); validate(P); CHECK(present(P)==0);
  // geometry marker of the phone survives a monitor frame
  validate(P); present(P); validate(P,false); CHECK(!geom[0]); present(P); hwc_rect_t fr{1,1,9,9}; FN(HWC2_PFN_SET_LAYER_DISPLAY_FRAME,HWC2_FUNCTION_SET_LAYER_DISPLAY_FRAME)(a,P.d,P.L[0],fr); validate(E); present(E); validate(P,false); CHECK(geom[0]); present(P);
  // not validated
  { int32_t f=-1; int before=nset; CHECK(FN(HWC2_PFN_PRESENT_DISPLAY,HWC2_FUNCTION_PRESENT_DISPLAY)(a,P.d,&f)==0); if(f>=0)close(f); CHECK(nset==before);} 
  // fd leak
  int b=nfd(); for(int i=0;i<500;i++){ validate(E); present(E); if(i%3==0){validate(P);present(P);} } int c=nfd(); printf("open files: %d -> %d\n",b,c); CHECK(c<=b+4);
  // unplug: still usable until the phone is presented, then gone
  hwc2_display_t old=mon; procs->hotplug(procs,1,0); CHECK(plugged[old]==2); CHECK(validate(E)!=HWC2_ERROR_BAD_DISPLAY); CHECK(present(E)==0); validate(P); CHECK(present(P)==0); CHECK(validate(E,false)==HWC2_ERROR_BAD_DISPLAY); validate(P); CHECK(!last.prep[1]); CHECK(present(P)==0);
  // plug in again: new id
  procs->hotplug(procs,1,1); CHECK(mon!=old); Scr E2{mon}; addLayer(E2,0); power(a,mon,HWC2_POWER_MODE_ON); validate(E2); CHECK(present(E2)==0);
  // quick unplug and another monitor while the phone is not presented: same id, new size, power on works
  FN(HWC2_PFN_DESTROY_LAYER,HWC2_FUNCTION_DESTROY_LAYER)(a,E2.d,E2.L[0]); old=mon; monW=2560; procs->hotplug(procs,1,0); procs->hotplug(procs,1,0); procs->hotplug(procs,1,1); CHECK(mon==old); int pw=nPower; CHECK(power(a,mon,HWC2_POWER_MODE_ON)==0&&nPower==pw+1);
  uint32_t nc=0; hwc2_config_t ac; int32_t w=0; FN(HWC2_PFN_GET_DISPLAY_CONFIGS,HWC2_FUNCTION_GET_DISPLAY_CONFIGS)(a,mon,&nc,nullptr); CHECK(nc==1); CHECK(FN(HWC2_PFN_GET_ACTIVE_CONFIG,HWC2_FUNCTION_GET_ACTIVE_CONFIG)(a,mon,&ac)==0); FN(HWC2_PFN_GET_DISPLAY_ATTRIBUTE,HWC2_FUNCTION_GET_DISPLAY_ATTRIBUTE)(a,mon,ac,HWC2_ATTRIBUTE_WIDTH,&w); CHECK(w==2560);
  Scr E3{mon}; addLayer(E3,0); validate(E3); CHECK(present(E3)==0); validate(P); CHECK(present(P)==0); validate(E3); CHECK(present(E3)==0);
  printf("prepare %d set %d failures %d\n",nprep,nset,fails); return fails!=0; }
