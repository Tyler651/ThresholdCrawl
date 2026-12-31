#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <array>
#include "SmoothCrawl.inc"
#pragma comment(lib,"bcrypt.lib")
enum Kind {Duration,Rate,Blend,CrawlPlay,Direction,Speed,CrawlStop,SteadyView};
struct Patch {uintptr_t rva; unsigned char before[64]; size_t size;Kind kind; const char* description;};
static const Patch specs[]={
#include "PatchSpec.inc"
};
static constexpr size_t patchCount=sizeof(specs)/sizeof(specs[0]);
using Replacements=std::array<std::array<unsigned char,64>,patchCount>;
struct Guard {uintptr_t rva;unsigned char before[128];size_t size;};
static const Guard guards[]={
#include "NativeGuards.inc"
};
static const char supported[]="B47E28BEFA3D7D86973930F2F119925EE8D0697246F28360C970A9772EF4AE20";
static unsigned char* arena;
static bool applied;
static FILE* report;
static void log(const char* s){if(report){fprintf(report,"%s\n",s);fflush(report);}}
static bool hash_supported(const wchar_t* path){
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;DWORD bytes=0,size=0;bool ok=false;
 std::vector<unsigned char> object,buffer(1024*1024);unsigned char digest[32];char hex[65];
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)goto done;
 if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&size,sizeof(size),&bytes,0)<0)goto done;
 object.resize(size);
 if(BCryptCreateHash(alg,&hash,object.data(),size,nullptr,0,0)<0)goto done;
 for(;;){if(!ReadFile(file,buffer.data(),(DWORD)buffer.size(),&bytes,nullptr))goto done;if(!bytes)break;if(BCryptHashData(hash,buffer.data(),bytes,0)<0)goto done;}
 if(BCryptFinishHash(hash,digest,sizeof(digest),0)<0)goto done;
 for(unsigned i=0;i<32;i++)sprintf_s(hex+i*2,3,"%02X",digest[i]);
 ok=strcmp(hex,supported)==0;
 done:if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(file);return ok;
}
static bool rel32(unsigned char* dst,const void* next,const void* target){
 int64_t delta=(int64_t)(uintptr_t)target-(int64_t)(uintptr_t)next;
 if(delta<INT32_MIN||delta>INT32_MAX)return false;int32_t value=(int32_t)delta;memcpy(dst,&value,4);return true;
}
static unsigned char* allocate_near(unsigned char* target){
 SYSTEM_INFO info;GetSystemInfo(&info);uintptr_t unit=info.dwAllocationGranularity,center=(uintptr_t)target&~(unit-1);
 for(uintptr_t distance=unit;distance<0x70000000;distance+=unit){
  uintptr_t choices[2]={center+distance,center>distance?center-distance:0};
  for(auto address:choices){if(address<(uintptr_t)info.lpMinimumApplicationAddress||address>(uintptr_t)info.lpMaximumApplicationAddress)continue;
   auto p=(unsigned char*)VirtualAlloc((void*)address,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(p)return p;
  }
 }return nullptr;
}
// Duration thunks are leaf code: no stack use, calls, or nonvolatile register changes.
static void absolute_jump(unsigned char* location,const void* target){location[0]=0x48;location[1]=0xb8;memcpy(location+2,&target,8);location[10]=0xff;location[11]=0xe0;}
static bool build(unsigned char* base,unsigned char* memory,Replacements& after){
 const float inverse=0.4f,rate=2.5f,blend=10.f;
 constexpr size_t constants=2048;
 static_assert(patchCount*64<constants,"Relay storage overlaps constants");
 memcpy(memory+constants,&inverse,4);memcpy(memory+constants+4,&rate,4);memcpy(memory+constants+8,&blend,4);
 memcpy(memory+constants+12,&crawlSpeedFactor,4);
 for(size_t i=0;i<patchCount;i++){
  auto site=base+specs[i].rva;auto stub=memory+i*64;auto replacement=after[i].data();memcpy(replacement,specs[i].before,specs[i].size);
  if(specs[i].kind==Duration||specs[i].kind==Speed){
   size_t at=0;
   if(specs[i].kind==Speed){memcpy(stub,specs[i].before,8);at=8;}
   const unsigned char mul[]={0xf3,0x0f,0x59,0x05};memcpy(stub+at,mul,4);
   if(!rel32(stub+at+4,stub+at+8,memory+constants+(specs[i].kind==Speed?12:0)))return false;
   at+=8;if(specs[i].kind==Duration){memcpy(stub+at,specs[i].before,8);at+=8;}
   stub[at]=0xe9;if(!rel32(stub+at+1,stub+at+5,site+8))return false;
   memset(replacement,0x90,8);replacement[0]=0xe9;if(!rel32(replacement+1,site+5,stub))return false;
  }else if(specs[i].kind==CrawlPlay||specs[i].kind==CrawlStop||specs[i].kind==SteadyView){
   const void* target=specs[i].kind==CrawlPlay?reinterpret_cast<const void*>(&smooth_play):(specs[i].kind==CrawlStop?reinterpret_cast<const void*>(&stop_crawl):reinterpret_cast<const void*>(&steady_view));
   absolute_jump(stub,target);replacement[0]=0xe8;
   if(!rel32(replacement+1,site+5,stub))return false;
  }else if(specs[i].kind==Direction){
   // The original point has no live volatile registers after the sector conversion.
   // The CALL uses the game's existing aligned shadow space; both relays are leaf tail jumps.
   const unsigned char args[]={0x0f,0x28,0xc1,0x8b,0x97,0x58,0x01,0x00,0x00};
   memcpy(stub,args,sizeof(args));absolute_jump(stub+sizeof(args),reinterpret_cast<const void*>(&select_sector));
   memset(replacement,0x90,specs[i].size);replacement[0]=0xe8;
   if(!rel32(replacement+1,site+5,stub))return false;
   replacement[5]=0x89;replacement[6]=0xc3;replacement[7]=0xe9;
   if(!rel32(replacement+8,site+12,site+specs[i].size))return false;
  }else if(!rel32(replacement+4,site+8,memory+constants+(specs[i].kind==Rate?4:8)))return false;
 }return true;
}
static bool write_bytes(void* address,const void* bytes,size_t size){
 DWORD old;if(!VirtualProtect(address,size,PAGE_EXECUTE_READWRITE,&old))return false;
 memcpy(address,bytes,size);FlushInstructionCache(GetCurrentProcess(),address,size);
 DWORD unused;return VirtualProtect(address,size,old,&unused)!=0;
}
static bool install(unsigned char* base){
 for(auto& g:guards)if(memcmp(base+g.rva,g.before,g.size)!=0){log("REFUSED: engine playback/layout guard mismatch. No patches applied.");return false;}
 for(auto& s:specs)if(memcmp(base+s.rva,s.before,s.size)!=0){log("REFUSED: movement instruction mismatch. No patches applied.");return false;}
 arena=allocate_near(base+specs[0].rva);if(!arena){log("REFUSED: no nearby thunk memory available.");return false;}
 Replacements after={};DWORD old;
 if(!build(base,arena,after)||!VirtualProtect(arena,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(arena,0,MEM_RELEASE);arena=nullptr;log("REFUSED: could not prepare movement thunks.");return false;}
 FlushInstructionCache(GetCurrentProcess(),arena,4096);
 for(size_t i=0;i<patchCount;i++){
  if(!write_bytes(base+specs[i].rva,after[i].data(),specs[i].size)){
   bool restored=true;for(size_t j=0;j<=i;j++)if(!write_bytes(base+specs[j].rva,specs[j].before,specs[j].size))restored=false;
   if(restored){VirtualFree(arena,0,MEM_RELEASE);arena=nullptr;log("FAILED: patch write failed; original bytes restored.");}
   else log("FAILED: rollback incomplete. Exit the game before continuing.");
   return false;
  }
  log(specs[i].description);
 }
 return true;
}
extern "C" __declspec(dllexport) int Apply(void*){
 if(applied)return 0;
 wchar_t path[32768];HMODULE self=nullptr;
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&Apply,&self);
 if(!GetModuleFileNameW(self,path,32768))return 0;
 wchar_t* last=wcsrchr(path,L'\\');if(!last)return 0;wcscpy_s(last+1,32768-(last+1-path),L"ThresholdCrawl-native.log");
 _wfopen_s(&report,path,L"w");if(!report)return 0;
 auto base=(unsigned char*)GetModuleHandleW(nullptr);auto dos=(IMAGE_DOS_HEADER*)base;auto nt=(IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
 if(nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt->FileHeader.TimeDateStamp!=0xe82793bf||nt->OptionalHeader.SizeOfImage!=0xbf88000){log("REFUSED: unsupported executable identity.");goto done;}
 if(!GetModuleFileNameW(nullptr,path,32768)||!hash_supported(path)){log("REFUSED: unsupported executable SHA-256.");goto done;}
 originalPlay=reinterpret_cast<OriginalPlay>(base+0x2758c90);
 findProne=reinterpret_cast<FindProneFn>(base+0x580d530);
 camcorderClass=reinterpret_cast<ComponentClassFn>(base+0x541a310);
 firstPersonArmsClass=reinterpret_cast<ComponentClassFn>(base+0x5420c20);markRenderDirty=reinterpret_cast<RenderDirtyFn>(base+0x28f4790);
 sceneVisible=reinterpret_cast<SceneVisibleFn>(base+0x29c96a0);
 resolveSoft=reinterpret_cast<ResolveSoftFn>(base+0x5d9e710);resolveWeak=reinterpret_cast<ResolveWeakFn>(base+0x17215d0);
 setRootMode=reinterpret_cast<SetRootModeFn>(base+0x2761690);stopMontage=reinterpret_cast<StopMontageFn>(base+0x2759530);
 sectionName=reinterpret_cast<SectionNameFn>(base+0x2753510);loopSection=reinterpret_cast<LoopSectionFn>(base+0x2759460);
 originalView=reinterpret_cast<OriginalViewFn>(base+0x5f6b970);clampView=reinterpret_cast<ClampViewFn>(base+0x5f69110);
 setViewLocation=reinterpret_cast<SetViewLocationFn>(base+0x26ccbc0);setViewRotation=reinterpret_cast<SetViewRotationFn>(base+0x26cd630);
 entryProgress=reinterpret_cast<EntryProgressFn>(base+0x5f6bec0);eyeHeightVariable=reinterpret_cast<const float* const*>(base+0xb4b1ef8);
 if(install(base)){applied=true;log("SUCCESS: ThresholdCrawl v0.3.1 patches verified and applied.");}
 done:fclose(report);report=nullptr;return 0;
}
extern "C" __declspec(dllexport) int WriteStatus(void*){
 wchar_t path[32768];HMODULE self=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&WriteStatus,&self)||!GetModuleFileNameW(self,path,32768))return 0;
 wchar_t* last=wcsrchr(path,L'\\');if(!last)return 0;
 wcscpy_s(last+1,32768-(last+1-path),L"ThresholdCrawl-status.txt");FILE* status=nullptr;
 _wfopen_s(&status,path,L"w");if(!status)return 0;
 fprintf(status,"ThresholdCrawl v0.3.1\nPatchesApplied=%s\nCrawlDirectionPlays=%ld\nPhasePreserved=%ld\nVisualSectorSelections=%ld\nContinuousBodyPlays=%ld\nContinuousHandsStarts=%ld\nContinuousHandsKept=%ld\nRootModeRestores=%ld\nSteadyViewUpdates=%ld\nHiddenOwnerMeshes=%zu\nOwnerViewChecks=%ld\nOwnerViewFallbacks=%ld\nCrawlSpeedFactor=%.6f\nDirectionBlendSeconds=%.3f\n",applied?"yes":"no",InterlockedCompareExchange(&crawlCalls,0,0),InterlockedCompareExchange(&phaseTransfers,0,0),InterlockedCompareExchange(&sectorSelections,0,0),InterlockedCompareExchange(&continuousBodyPlays,0,0),InterlockedCompareExchange(&continuousHandsStarts,0,0),InterlockedCompareExchange(&continuousHandsKept,0,0),InterlockedCompareExchange(&rootModeRestores,0,0),InterlockedCompareExchange(&steadyViewUpdates,0,0),ownerViewCount,InterlockedCompareExchange(&ownerViewChecks,0,0),InterlockedCompareExchange(&ownerViewFallbacks,0,0),double(crawlSpeedFactor),double(directionBlendSeconds));
 fclose(status);return 0;
}
BOOL WINAPI DllMain(HINSTANCE,DWORD,LPVOID){return TRUE;}
