/* sim_test.c - hardware-free test: loads US1800.driver in-process and plays the USB side itself, with a clock 100 ppm slow.
 * Run with tools/sim_test.sh. Expect 0 underruns, one resync at start-up, and residuals below about -80 dB. */
#include <CoreAudio/AudioServerPlugIn.h>
#include <CoreFoundation/CoreFoundation.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/us1800_shm.h"
static double res(const float*x,int n,double f){ /* exact 2x2 least squares */
 double cc=0,ss=0,cs=0,xc=0,xs=0,p=0;for(int i=0;i<n;i++){double w=2*M_PI*f*i/48000,C=cos(w),Z=sin(w);cc+=C*C;ss+=Z*Z;cs+=C*Z;xc+=x[i]*C;xs+=x[i]*Z;p+=(double)x[i]*x[i];}
 double D=cc*ss-cs*cs,a=(xc*ss-xs*cs)/D,b=(xs*cc-xc*cs)/D,e=0;for(int i=0;i<n;i++){double w=2*M_PI*f*i/48000,r=x[i]-a*cos(w)-b*sin(w);e+=r*r;}return 10*log10(e/p);}
static double fit(const float*x,int n,double f){double lo=f*(1-3e-4),hi=f*(1+3e-4);for(int k=0;k<40;k++){double m=lo+(hi-lo)/3,q=hi-(hi-lo)/3;if(res(x,n,m)<res(x,n,q))hi=q;else lo=m;}printf("[%.3f Hz] ",(lo+hi)/2);return res(x,n,(lo+hi)/2);}
int main(int c,char**v){
 CFURLRef u=CFURLCreateFromFileSystemRepresentation(0,(UInt8*)v[1],strlen(v[1]),true);
 CFBundleRef b=CFBundleCreate(0,u); void*(*mk)(CFAllocatorRef,CFUUIDRef)=CFBundleGetFunctionPointerForName(b,CFSTR("US1800_Create"));
 if(!mk){puts("load FAIL");return 1;}
 AudioServerPlugInDriverRef d=mk(0,kAudioServerPlugInTypeUUID); (*d)->Initialize(d,0);
 AudioObjectPropertyAddress a={kAudioObjectPropertyName,kAudioObjectPropertyScopeGlobal,0}; CFStringRef nm;UInt32 sz;
 (*d)->GetPropertyData(d,2,0,&a,0,0,sizeof nm,&sz,&nm); CFShow(nm);
 int fd=shm_open("/us1800",O_RDWR,0); if(fd<0){perror("shm");return 1;}
 us1800_shm*s=mmap(0,sizeof*s,3,MAP_SHARED,fd,0); printf("magic %s rate %u\n",s->magic==US1800_SHM_MAGIC?"ok":"BAD",s->rate);
 s->play_prefill=200;s->cap_cushion=240;s->running=1;
 (*d)->StartIO(d,2,0);
 enum{N=64}; int blocks=48000*60/N; float in[N*14],out[N*4]; double dev=0; uint64_t cw=0,pr=0; long under=0,pn=0;
 int T=48000; float*ci[14];for(int k=0;k<14;k++)ci[k]=calloc(T,4); float*po=calloc(T,4); long tot=(long)blocks*N;
 AudioServerPlugInIOCycleInfo info={0}; 
 for(long k=0;k<blocks;k++){
  dev+=N*(1-100e-6); // unit advances
  while(cw<(uint64_t)dev){for(int ch=0;ch<18;ch++)s->cap[cw&(US1800_RING_FRAMES-1)][ch]=ch<14?(int32_t)(0.25*8388607*sin(2*M_PI*(500+100*ch)*cw/48000.))*256:0;cw++;}
  atomic_store(&s->cap_w,cw);
  for(int f=0;f<N;f++)for(int ch=0;ch<4;ch++)out[f*4+ch]=0.25*sin(2*M_PI*(1000+ch*500)*(k*N+f)/48000.);
  (*d)->DoIOOperation(d,2,4,0,kAudioServerPlugInIOOperationWriteMix,N,&info,out,0);
  uint64_t w=s->play_w; static uint64_t base; if(!k)base=0;
  while(pr<(uint64_t)dev){ if(s->play_r<w){int32_t*x=s->play[s->play_r&(US1800_RING_FRAMES-1)]; if(pn<T&&k>blocks-1000)po[pn++]=x[0]/2147483648.f; s->play_r++;} else if(k>10)under++; pr++;}
  (*d)->DoIOOperation(d,2,3,0,kAudioServerPlugInIOOperationReadInput,N,&info,in,0);
  long pos=k*N-(tot-T); if(pos>=0)for(int f=0;f<N;f++)for(int ch=0;ch<14;ch++)ci[ch][pos+f]=in[f*14+ch];
 static uint32_t lr;if(s->plug_resyncs!=lr){lr=s->plug_resyncs;printf("resync at t=%.3f s\n",k*N/48000.);}
 }
 printf("60 s simulated: underruns %ld, plug resyncs %u, latency-ring fill %lld\n",under,s->plug_resyncs,(long long)(s->play_w-s->play_r));
 // tone shift from clock diff: input frequency seen by the host is f*(1-100ppm)
 for(int ch=0;ch<14;ch+=1)printf("in%-2d %4d Hz residual %.1f dB\n",ch+1,500+100*ch,fit(ci[ch],T,(500+100*ch)*(1-100e-6)));
 printf("out1 1000 Hz residual %.1f dB (n=%ld)\n",fit(po,pn,1000/(1-100e-6)),pn);
 (*d)->StopIO(d,2,0); s->running=0; return 0;}
