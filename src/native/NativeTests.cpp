#include "ThresholdCrawlNative.cpp"
#include <assert.h>
extern "C" void RunDuration(void* code,void* destination,float input);
extern "C" float RunRate(void* code);
extern "C" float RunBlend(void* code,float input);
extern "C" int RunDirection(void* code,void* component,float angle);
extern "C" float RunCrawlCall(void* code,void* anim,void* montage,float rate);
extern "C" float RunSpeed(void* code,void* component);
extern "C" void DirectionDone();extern "C" void CrawlDone();extern "C" void StopDone();extern "C" void ViewDone();
static float capturedPosition,capturedRate;static MontageBlendSettings capturedSettings;
static float mockBlend(void*,void*,const MontageBlendSettings& settings,float rate,uint8_t type,float start,bool stop){
 capturedPosition=start;capturedRate=rate;capturedSettings=settings;assert(type==0&&stop);return 123.f;
}
static float mockOriginal(void*,void*,float rate,uint8_t,float,bool){capturedRate=rate;return -1;}
template<class T,size_t N> static void set(std::array<unsigned char,N>& data,size_t offset,T value){memcpy(data.data()+offset,&value,sizeof(value));}
static void smooth_tests(void* patchedCall){
 originalPlay=&mockOriginal;knownCount=0;
 std::array<unsigned char,0x200> a={},b={},entry={},active={},other={};
 set(a,0xc,1);set(b,0xc,2);set(entry,0xc,3);set(a,0x18,uint64_t(100));set(b,0x18,uint64_t(200));set(entry,0x18,uint64_t(300));
 set(a,0x90,2.f);set(b,0x90,4.f);set(entry,0x90,6.f);
 set(active,0,static_cast<void*>(entry.data()));set(active,0x168,3.f);set(active,0x190,1.f);
 void* instances[2]={active.data(),other.data()};void* vtable[0x60]={};vtable[0x2e8/8]=reinterpret_cast<void*>(&mockBlend);
 std::array<unsigned char,0xb0> anim={};set(anim,0,static_cast<void*>(vtable));set(anim,0x98,static_cast<void*>(instances));set(anim,0xa0,1);
 auto beforeA=a,beforeB=b;
 assert(RunCrawlCall(patchedCall,anim.data(),a.data(),1.f)==123.f);
 assert(capturedPosition==0); // Unrelated/entry animations never supply crawl phase.
 set(active,0,static_cast<void*>(a.data()));set(active,0x168,0.75f);
 assert(RunCrawlCall(patchedCall,anim.data(),b.data(),1.f)==123.f);
 assert(std::fabs(capturedPosition-1.5f)<0.0001f&&std::fabs(capturedRate-crawlSpeedFactor)<0.0001f);
 assert(capturedSettings.blend.time==0.14f&&capturedSettings.blend.option==1&&capturedSettings.mode==0);
 assert(a==beforeA&&b==beforeB); // No shared asset or CDO writes.
 set(other,0,static_cast<void*>(b.data()));set(other,0x168,2.f);set(other,0x190,0.8f);set(active,0x190,0.2f);set(anim,0xa0,2);
 assert(RunCrawlCall(patchedCall,anim.data(),a.data(),1.f)==123.f&&std::fabs(capturedPosition-1.f)<0.0001f);
 set(active,0x190,1.f);set(anim,0xa0,1);set(a,0xc,9); // Recycled object identity is not the registered old asset.
 assert(RunCrawlCall(patchedCall,anim.data(),b.data(),1.f)==123.f&&capturedPosition==0);
 assert(smooth_play(nullptr,b.data(),1.f,0,0,true)==-1.f);
 assert(std::fabs(capturedRate-crawlSpeedFactor)<0.0001f);
 assert(phase_position(2.5f,2.f,4.f)==1.f&&phase_position(NAN,2.f,4.f)==0&&phase_position(1.f,0,4.f)==0);
}
#include "ContinuousTests.inc"
int wmain(int argc,wchar_t** argv){
 wchar_t executable[32768];assert(GetModuleFileNameW(nullptr,executable,32768));assert(!hash_supported(executable));
 if(argc==3&&wcscmp(argv[1],L"--supported-game")==0){assert(hash_supported(argv[2]));puts("PASS optional supported-game file hash.");}
 else if(argc==1)puts("SKIP positive game-file hash: proprietary game not needed in CI. Runtime still enforces the full supported hash.");
 else{fputs("Usage: NativeTests.exe [--supported-game path]\n",stderr);return 2;}
 auto fake=(unsigned char*)VirtualAlloc(nullptr,0xbf88000,MEM_RESERVE,PAGE_NOACCESS);assert(fake);
 for(auto& g:guards){auto page=(void*)((uintptr_t)(fake+g.rva)&~4095ull);assert(VirtualAlloc(page,4096,MEM_COMMIT,PAGE_EXECUTE_READWRITE));memcpy(fake+g.rva,g.before,g.size);}
 for(auto& s:specs){auto page=(void*)((uintptr_t)(fake+s.rva)&~4095ull);assert(VirtualAlloc(page,4096,MEM_COMMIT,PAGE_EXECUTE_READWRITE));memcpy(fake+s.rva,s.before,s.size);fake[s.rva+s.size]=0xc3;}
 absolute_jump(fake+specs[4].rva+specs[4].size,reinterpret_cast<const void*>(&CrawlDone));
 absolute_jump(fake+specs[5].rva+specs[5].size,reinterpret_cast<const void*>(&DirectionDone));
 absolute_jump(fake+specs[7].rva+specs[7].size,reinterpret_cast<const void*>(&StopDone));
 absolute_jump(fake+specs[8].rva+specs[8].size,reinterpret_cast<const void*>(&ViewDone));
 // A mismatch must refuse the entire group before allocating or changing anything.
 fake[specs[patchCount-1].rva]^=1;assert(!install(fake));assert(arena==nullptr);
 for(size_t i=0;i<patchCount-1;i++)assert(!memcmp(fake+specs[i].rva,specs[i].before,specs[i].size));
 fake[specs[patchCount-1].rva]^=1;
 for(auto& g:guards){fake[g.rva]^=1;assert(!install(fake));assert(arena==nullptr);fake[g.rva]^=1;}
 assert(install(fake));
 unsigned char target[0x300]={};
 RunDuration(fake+specs[0].rva,target,3.f);float value;memcpy(&value,target+0x1d8,4);assert(value>1.1999f&&value<1.2001f);
 RunDuration(fake+specs[1].rva,target,2.f);memcpy(&value,target+0x258,4);assert(value>0.7999f&&value<0.8001f);
 assert(RunRate(fake+specs[2].rva)==2.5f);assert(RunBlend(fake+specs[3].rva,0.016f)>0.1599f&&RunBlend(fake+specs[3].rva,0.016f)<0.1601f);
 smooth_tests(fake+specs[4].rva);
 int old=0;memcpy(target+0x158,&old,4);
 assert(RunDirection(fake+specs[5].rva,target,25.f)==0&&RunDirection(fake+specs[5].rva,target,28.f)==1);
 old=7;memcpy(target+0x158,&old,4);assert(RunDirection(fake+specs[5].rva,target,-20.f)==7&&RunDirection(fake+specs[5].rva,target,-17.f)==0);
 old=4;memcpy(target+0x158,&old,4);assert(RunDirection(fake+specs[5].rva,target,-179.f)==4);
 assert(select_sector(0,-1)==0&&select_sector(90,-1)==2&&select_sector(NAN,3)==3);
 float speed=52.f;memcpy(target+0x13c,&speed,4);assert(std::fabs(RunSpeed(fake+specs[6].rva,target)-72.f)<0.001f);
 continuous_tests(fake);
 for(auto& s:specs)assert(write_bytes(fake+s.rva,s.before,s.size));
 for(auto& s:specs)assert(!memcmp(fake+s.rva,s.before,s.size));
 VirtualFree(arena,0,MEM_RELEASE);VirtualFree(fake,0,MEM_RELEASE);
 puts("PASS hashes, mismatch refusal, nine executed patch paths, phase continuity, cubic crossfade settings, entry/item exclusion, dominant blend choice, identity guards, visual sector hysteresis, retained speed, and restoration. No game launched or modified.");
}
