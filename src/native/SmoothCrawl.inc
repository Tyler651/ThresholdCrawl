// Called only from the game's crawl-direction montage call site, on its game thread.
#include <cmath>
#include <stddef.h>
static constexpr float crawlSpeedFactor=72.f/52.f;
static constexpr float directionBlendSeconds=0.14f;
static volatile LONG crawlCalls,phaseTransfers,sectorSelections;
static bool readable(const void* p,size_t n){
 MEMORY_BASIC_INFORMATION m;if(!p||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return false;
 auto a=(uintptr_t)p,b=(uintptr_t)m.BaseAddress+m.RegionSize;return a+n>=a&&a+n<=b;
}
template<class T> static T field(const void* p,size_t offset){T value;memcpy(&value,(const unsigned char*)p+offset,sizeof(value));return value;}
struct CrawlAssetIdentity {const void* address;const void* klass;int index;uint64_t name;};
static CrawlAssetIdentity knownAssets[128];static size_t knownCount;static SRWLOCK assetsLock=SRWLOCK_INIT;
static bool identity(const void* p,CrawlAssetIdentity& id){
 if(!readable(p,0x20))return false;
 id={p,field<void*>(p,0x10),field<int>(p,0xc),field<uint64_t>(p,0x18)};return true;
}
static bool same_identity(const CrawlAssetIdentity& a,const CrawlAssetIdentity& b){return a.address==b.address&&a.klass==b.klass&&a.index==b.index&&a.name==b.name;}
static void remember_crawl(const void* montage){
 CrawlAssetIdentity id;if(!identity(montage,id))return;
 AcquireSRWLockExclusive(&assetsLock);
 bool seen=false;for(size_t i=0;i<knownCount;i++)if(same_identity(id,knownAssets[i])){seen=true;break;}
 if(!seen&&knownCount<128)knownAssets[knownCount++]=id;
 ReleaseSRWLockExclusive(&assetsLock);
}
static bool known_crawl(const void* montage){
 CrawlAssetIdentity id;if(!identity(montage,id))return false;
 bool found=false;AcquireSRWLockShared(&assetsLock);
 for(size_t i=0;i<knownCount;i++)if(same_identity(id,knownAssets[i])){found=true;break;}
 ReleaseSRWLockShared(&assetsLock);return found;
}
static float phase_position(float oldPosition,float oldLength,float newLength){
 if(!std::isfinite(oldPosition)||!std::isfinite(oldLength)||!std::isfinite(newLength)||oldPosition<0||oldLength<=0.001f||newLength<=0.001f)return 0;
 return std::fmod(oldPosition,oldLength)/oldLength*newLength;
}
static int select_sector(float degrees,int previous){
 InterlockedIncrement(&sectorSelections);
 if(!std::isfinite(degrees))return previous>=0&&previous<8?previous:0;
 degrees=std::remainder(degrees,360.f);
 if(previous>=0&&previous<8){
  float difference=std::remainder(degrees-45.f*float(previous),360.f);
  if(std::fabs(difference)<=27.5f)return previous;
 }
 int chosen=int(std::floor((degrees+22.5f)/45.f));return (chosen%8+8)%8;
}
struct AlphaBlendArgs {void* customCurve;float time;uint8_t option;uint8_t padding[3];};
struct MontageBlendSettings {void* profile;AlphaBlendArgs blend;uint8_t mode;uint8_t padding[7];};
static_assert(sizeof(MontageBlendSettings)==32,"Unsupported blend settings layout");
static_assert(offsetof(MontageBlendSettings,blend)==8&&offsetof(MontageBlendSettings,mode)==0x18,"Unsupported blend field offsets");
using OriginalPlay=float(*)(void*,void*,float,uint8_t,float,bool);
using BlendPlay=float(*)(void*,void*,const MontageBlendSettings&,float,uint8_t,float,bool);
static OriginalPlay originalPlay;
#include "ContinuousCrawl.inc"
static float smooth_play(void* anim,void* montage,float rate,uint8_t returnType,float start,bool stopAll){
 InterlockedIncrement(&crawlCalls);
 bool fixedHands=false;montage=presentation_montage(anim,montage,fixedHands);
 if(fixedHands&&montage_active(anim,montage)){InterlockedIncrement(&continuousHandsKept);return field<float>(montage,0x90);}
 // Register only incoming assets from this particular call site. Entry/exit and item montages are excluded.
 remember_crawl(montage);
 float newStart=start;
 if(readable(anim,0xa8)&&readable(montage,0x94)){
  int count=field<int>(anim,0xa0);auto list=field<void**>(anim,0x98);float bestWeight=0;
  if(count>0&&count<=64&&readable(list,size_t(count)*sizeof(void*))){
   for(int i=count-1;i>=0;i--){
    auto instance=list[i];if(!readable(instance,0x194))continue;
    auto previous=field<void*>(instance,0);float weight=field<float>(instance,0x190);
    if(!std::isfinite(weight)||weight<=bestWeight||!known_crawl(previous)||!readable(previous,0x94))continue;
    float length=field<float>(previous,0x90),newLength=field<float>(montage,0x90),position=field<float>(instance,0x168);
    if(!std::isfinite(length)||!std::isfinite(newLength)||!std::isfinite(position)||length<=0.001f||newLength<=0.001f||position<0)continue;
    bestWeight=weight;newStart=phase_position(position,length,newLength);
   }
  }
  if(bestWeight>0)InterlockedIncrement(&phaseTransfers);
  auto vtable=field<void**>(anim,0);
  if(readable(vtable,0x2f0)){
   auto play=reinterpret_cast<BlendPlay>(vtable[0x2e8/8]);
   if(play){
    MontageBlendSettings settings={}; // Uniform profile; never resolve or edit shared asset handles.
    settings.blend.time=directionBlendSeconds;settings.blend.option=1; // EAlphaBlendOption::Cubic
    settings.mode=0; // Standard crossfade; does not require an inertialization node in the AnimGraph.
    float result=play(anim,montage,settings,rate*crawlSpeedFactor,returnType,newStart,stopAll);
    if(fixedHands){loop_hands(anim,montage);InterlockedIncrement(&continuousHandsStarts);}
    return result;
   }
  }
 }
 float result=originalPlay(anim,montage,rate*crawlSpeedFactor,returnType,start,stopAll);
 if(fixedHands){loop_hands(anim,montage);InterlockedIncrement(&continuousHandsStarts);}
 return result;
}
