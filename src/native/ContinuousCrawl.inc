// v0.3: decouple crawl steering and the local view from montage root motion.
using FindProneFn=void*(*)(void*);
using ComponentClassFn=void*(*)(bool);
using ResolveSoftFn=void*(*)(const void*);
using ResolveWeakFn=void*(*)(const void*);
using SetRootModeFn=void(*)(void*,uint8_t);
using StopMontageFn=void(*)(void*,float,void*);
using SectionNameFn=uint64_t*(*)(void*,uint64_t*,int);
using LoopSectionFn=void(*)(void*,uint64_t,uint64_t,void*);
using OriginalViewFn=void(*)(void*,void*);
struct ViewVector {double x,y,z;};
struct ViewRotation {double pitch,yaw,roll;};
using ClampViewFn=ViewVector*(*)(ViewVector*,void*,void*,const ViewVector*);
using SetViewLocationFn=bool(*)(void*,const ViewVector&,bool,void*,uint8_t);
using SetViewRotationFn=bool(*)(void*,const ViewRotation&,uint8_t);
using EntryProgressFn=float(*)(void*);
using GetControlRotationFn=ViewRotation*(*)(void*,ViewRotation*);
static FindProneFn findProne;
static ComponentClassFn camcorderClass;
static ComponentClassFn firstPersonArmsClass;
using RenderDirtyFn=void(*)(void*);
static RenderDirtyFn markRenderDirty;
using SceneVisibleFn=bool(*)(void*);
static SceneVisibleFn sceneVisible;
static ResolveSoftFn resolveSoft;
static ResolveWeakFn resolveWeak;
static SetRootModeFn setRootMode;
static StopMontageFn stopMontage;
static SectionNameFn sectionName;
static LoopSectionFn loopSection;
static OriginalViewFn originalView;
static ClampViewFn clampView;
static SetViewLocationFn setViewLocation;
static SetViewRotationFn setViewRotation;
static EntryProgressFn entryProgress;
static const float* const* eyeHeightVariable;
static volatile LONG continuousBodyPlays,continuousHandsStarts,continuousHandsKept,rootModeRestores,steadyViewUpdates;
static volatile LONG ownerViewChecks,ownerViewFallbacks;
struct RootModeRecord {CrawlAssetIdentity identity;uint8_t before;};
static RootModeRecord rootModes[64];static size_t rootModeCount;
struct OwnerViewRecord {CrawlAssetIdentity mesh;CrawlAssetIdentity pawn;};
static OwnerViewRecord ownerViews[64];static size_t ownerViewCount;
struct AnimContext {void* mesh;void* pawn;void* prone;bool body;bool localBody;};
static void* find_component(void* pawn,ComponentClassFn componentClass){
 if(!componentClass||!readable(pawn,0x28))return nullptr;
 auto table=field<void**>(pawn,0);if(!readable(table,0x718)||!table[0x710/8])return nullptr;
 void* klass=componentClass(false);if(!klass)return nullptr;
 return reinterpret_cast<void*(*)(void*,void**)>(table[0x710/8])(pawn,&klass);
}
static void* find_camcorder(void* pawn){return find_component(pawn,camcorderClass);}
static void owner_no_see(void* mesh,bool hide){
 if(!markRenderDirty||!readable(mesh,0x29d))return;
 uint8_t flags=field<uint8_t>(mesh,0x29c),next=hide?uint8_t(flags|0x10):uint8_t(flags&~0x10);
 if(flags!=next){memcpy(static_cast<unsigned char*>(mesh)+0x29c,&next,1);markRenderDirty(mesh);}
}
static void restore_owner_view(void* pawn){
 CrawlAssetIdentity owner;if(!identity(pawn,owner))return;
 for(size_t i=0;i<ownerViewCount;){
  if(!same_identity(ownerViews[i].pawn,owner)){i++;continue;}
  CrawlAssetIdentity current;if(identity(ownerViews[i].mesh.address,current)&&same_identity(current,ownerViews[i].mesh))owner_no_see(const_cast<void*>(current.address),false);
  ownerViews[i]=ownerViews[--ownerViewCount];
 }
}
static bool locally_controlled(void* pawn){
 if(!readable(pawn,0x28))return false;auto table=field<void**>(pawn,0);
 return readable(table,0x810)&&table[0x808/8]&&reinterpret_cast<bool(*)(void*)>(table[0x808/8])(pawn);
}
static void hide_duplicate(void* mesh,void* kept,void* pawn){
 if(!mesh||mesh==kept||!readable(mesh,0x29d)||field<void*>(mesh,0xa8)!=pawn)return;
 CrawlAssetIdentity part,owner;if(!identity(mesh,part)||!identity(pawn,owner))return;
 bool owned=false;
 for(size_t i=0;i<ownerViewCount;){CrawlAssetIdentity now;
  if(!identity(ownerViews[i].mesh.address,now)||!same_identity(now,ownerViews[i].mesh)){ownerViews[i]=ownerViews[--ownerViewCount];continue;}
  if(same_identity(ownerViews[i].mesh,part))owned=true;i++;
 }
 if(!owned){
  if((field<uint8_t>(mesh,0x29c)&0x10)||ownerViewCount==64)return;
  ownerViews[ownerViewCount++]={part,owner};
 }
 owner_no_see(mesh,true);
}
static void update_owner_view(void* pawn){
 if(!locally_controlled(pawn))return;
 InterlockedIncrement(&ownerViewChecks);
 auto camera=find_camcorder(pawn);if(!readable(camera,0x2e8))return;
 auto kept=field<void*>(camera,0x2d8);
 // Use the guarded engine getter: bVisible is +0x1a8 mask 0x20 in this build.
 // v0.3 incorrectly tested +0x1a9 mask 0x08 and always took the safety fallback.
 if(!readable(kept,0x29d)||!sceneVisible||!sceneVisible(kept)||(field<uint8_t>(kept,0x29c)&0x10)){
  InterlockedIncrement(&ownerViewFallbacks);
  restore_owner_view(pawn);return; // Never remove the remaining visible set of limbs.
 }
 hide_duplicate(field<void*>(pawn,0x328),kept,pawn);
 hide_duplicate(field<void*>(camera,0x2d0),kept,pawn);
 hide_duplicate(find_component(pawn,firstPersonArmsClass),kept,pawn);
 // PlayerBodyCaptureProxyComponent (+0x2e0) is deliberately left alone.
}
static bool context(void* anim,AnimContext& c){
 if(!findProne||!readable(anim,0x38))return false;
 c.mesh=field<void*>(anim,0x20);if(!readable(c.mesh,0xb0))return false;
 c.pawn=field<void*>(c.mesh,0xa8);if(!readable(c.pawn,0x340))return false;
 c.prone=findProne(c.pawn);if(!readable(c.prone,0x170))return false;
 c.body=c.mesh==field<void*>(c.pawn,0x328);c.localBody=false;
 if(locally_controlled(c.pawn)){auto camcorder=find_camcorder(c.pawn);if(readable(camcorder,0x2e0))c.localBody=c.mesh==field<void*>(camcorder,0x2d8);}
 return true;
}
static bool live_prone(void* prone){return readable(prone,0x143)&&field<uint8_t>(prone,0x142)!=0;}
static void ignore_crawl_root(void* anim){
 CrawlAssetIdentity id;if(!setRootMode||!identity(anim,id))return;
 for(size_t i=0;i<rootModeCount;){CrawlAssetIdentity now;
  if(!identity(rootModes[i].identity.address,now)||!same_identity(now,rootModes[i].identity))rootModes[i]=rootModes[--rootModeCount];else i++;
 }
 bool tracked=false;for(size_t i=0;i<rootModeCount;i++)if(same_identity(rootModes[i].identity,id)){tracked=true;break;}
 if(!tracked){
  if(rootModeCount==64)return; // Never make an untracked change.
  rootModes[rootModeCount++]={id,field<uint8_t>(anim,0x30)};
 }
 setRootMode(anim,1); // Extract and ignore root motion; CharacterMovement consumes the unquantized input.
 InterlockedIncrement(&continuousBodyPlays);
}
static void restore_crawl_root(void* anim){
 CrawlAssetIdentity id;if(!setRootMode||!identity(anim,id))return;
 for(size_t i=0;i<rootModeCount;i++)if(same_identity(rootModes[i].identity,id)){
  if(field<uint8_t>(anim,0x30)==1){setRootMode(anim,rootModes[i].before);InterlockedIncrement(&rootModeRestores);}
  rootModes[i]=rootModes[--rootModeCount];break;
 }
}
static void stop_crawl(void* anim,float blend,void* montage){
 stopMontage(anim,blend,montage);
 AnimContext c={};if(context(anim,c)&&c.body&&!live_prone(c.prone)){restore_crawl_root(anim);restore_owner_view(c.pawn);}
}
static void* presentation_montage(void* anim,void* incoming,bool& fixedHands){
 fixedHands=false;AnimContext c={};if(!context(anim,c)||!live_prone(c.prone))return incoming;
 if(c.body)ignore_crawl_root(anim);
 if(!c.localBody)return incoming; // Preserve capture-proxy and remote body animation selection.
 // Use the visible local body for one uninterrupted first-person cycle.
 auto array=field<unsigned char*>(c.prone,0x160);int count=field<int>(c.prone,0x168);
 if(!resolveSoft||count<1||count>32||!readable(array,40))return incoming;
 auto forward=resolveSoft(array);if(!readable(forward,0x94))return incoming;
 fixedHands=true;return forward;
}
static bool montage_active(void* anim,void* montage){
 if(!readable(anim,0xa8))return false;int count=field<int>(anim,0xa0);auto array=field<void**>(anim,0x98);
 if(count<1||count>64||!readable(array,size_t(count)*8))return false;
 for(int i=count-1;i>=0;i--){auto instance=array[i];if(readable(instance,0x194)&&field<void*>(instance,0)==montage&&field<float>(instance,0x190)>0)return true;}
 return false;
}
static void loop_hands(void* anim,void* montage){
 if(!sectionName||!loopSection)return;uint64_t first=0;sectionName(montage,&first,0);
 if(first)loopSection(anim,first,first,montage);
}
static bool actor_position(void* actor,ViewVector& out){
 if(!readable(actor,0x1c0))return false;auto root=field<void*>(actor,0x1b8);if(!readable(root,0x228))return false;
 out=field<ViewVector>(root,0x210);return std::isfinite(out.x)&&std::isfinite(out.y)&&std::isfinite(out.z);
}
static ViewVector steady_target(const ViewVector& center,double halfHeight,double scale,double eyeHeight){
 return {center.x,center.y,center.z-halfHeight*scale+eyeHeight*scale};
}
static ViewVector blend_view(const ViewVector& current,const ViewVector& target,float progress){
 double t=std::isfinite(progress)?double(progress):1.;t=t<0?0:(t>1?1:t);t=t*t*(3.-2.*t);
 return {current.x+(target.x-current.x)*t,current.y+(target.y-current.y)*t,current.z+(target.z-current.z)*t};
}
static void steady_view(void* prone,void* pawn){
 // Retain native setup, entry/exit bookkeeping and fallback for special states.
 originalView(prone,pawn);
 if(!live_prone(prone)||!resolveWeak||!readable(pawn,0x340))return;
 auto view=resolveWeak(static_cast<unsigned char*>(prone)+0x1dc);if(!view)return;
 if(!locally_controlled(pawn))return;
 update_owner_view(pawn);
 auto capsule=field<void*>(pawn,0x338);auto controller=field<void*>(pawn,0x2d8);
 if(!readable(capsule,0x59c)||!readable(controller,0x28))return;
 ViewVector center,current;if(!actor_position(pawn,center)||!actor_position(view,current))return;
 double scale=field<double>(capsule,0x240),halfHeight=double(field<float>(capsule,0x598)),eye=36.;
 if(!std::isfinite(scale)||scale<=0||scale>10||!std::isfinite(halfHeight)||halfHeight<1)return;
 if(eyeHeightVariable&&readable(eyeHeightVariable,8)){
  auto value=*eyeHeightVariable;if(readable(value,4)&&std::isfinite(*value)&&*value>0)eye=double(*value);
 }
 ViewVector target=blend_view(current,steady_target(center,halfHeight,scale,eye),entryProgress(prone)),clamped={};
 clampView(&clamped,pawn,view,&target); // Retain the game's ProneEyeWallClamp trace.
 if(!std::isfinite(clamped.x)||!std::isfinite(clamped.y)||!std::isfinite(clamped.z))return;
 auto table=field<void**>(controller,0);if(!readable(table,0x788)||!table[0x780/8])return;
 ViewRotation rotation={};reinterpret_cast<GetControlRotationFn>(table[0x780/8])(controller,&rotation);
 if(!std::isfinite(rotation.pitch)||!std::isfinite(rotation.yaw))return;
 rotation.roll=0;setViewLocation(view,clamped,false,nullptr,0);setViewRotation(view,rotation,0);
 InterlockedIncrement(&steadyViewUpdates);
}
