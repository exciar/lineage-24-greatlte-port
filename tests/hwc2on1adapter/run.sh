#!/usr/bin/env bash
# Build the HWC2 on HWC1 adapter for the build machine and test it against a fake HWC1 library.
mkdir -p ~/l24/hwctest/stub/{log,utils,cutils} && cd ~/l24/hwctest && cp ~/l24/port/tests/hwc2on1adapter/test.cpp t.cpp
R=~/l24/src; A=$R/hardware/interfaces/graphics/composer/2.1/utils/hwc2on1adapter
I="-I$A/include -I$R/hardware/libhardware/include_all -I$R/hardware/libhardware/include -I$R/system/logging/liblog/include -I$R/system/core/libutils/include -I$R/system/core/libutils/binder/include -I$R/system/core/libcutils/include -I$R/system/core/libsystem/include -I$R/system/libbase/include -I$R/system/core/include"
cat > trace_stub.cpp <<'X'
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
extern "C" { uint64_t atrace_enabled_tags=0; void atrace_setup(){} void atrace_begin_body(const char*){} void atrace_end_body(){}
int __android_log_print(int p,const char*t,const char*f,...){ if(p<6) return 0; va_list a; va_start(a,f); static int n; if(n++<12){ vprintf(f,a); puts(""); } va_end(a); return 0; } 
void __android_log_assert(const char*,const char*,const char*,...){ __builtin_trap(); } int __android_log_is_loggable(int,const char*,int){return 0;} int __android_log_buf_print(int,int,const char*,const char*,...){return 0;} }
uint64_t atrace_get_enabled_tags_dummy;
extern "C" uint64_t atrace_get_enabled_tags(){return 0;}
namespace android { void sp_report_race(){ __builtin_trap(); } void sp_report_stack_pointer(){ __builtin_trap(); } }
X
printf "#include <atomic>\n#include <cstring>\n#include <cmath>\nusing std::atomic_bool;\n" > pre.h
for san in "-fsanitize=address,undefined"; do g++ -std=c++20 -O1 -g $san -fpermissive -w -include pre.h "-D__BIONIC_CAST(k,t,e)=(k<t>(e))" ${SIZE--DHWC_LAYER_1_SIZE_LP64=128} -DLOG_TAG=\"t\" $I t.cpp $A/HWC2On1Adapter.cpp $A/MiniFence.cpp trace_stub.cpp -o t -lpthread 2>&1 | grep -E "error|undefined" | head -20; done
ASAN_OPTIONS=alloc_dealloc_mismatch=0:detect_leaks=0 timeout 50 ./t 2>&1 | grep -v android_color_mode_t
