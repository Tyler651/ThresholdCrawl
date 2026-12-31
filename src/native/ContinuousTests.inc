extern "C" void RunCrawlStop(void* code,void* anim,void* montage,float blend);
extern "C" void RunViewCall(void* code,void* prone,void* pawn);
static void* testPawn;static void* testProne;static void* testCamera;static void* testForward;static void* testArms;static void* testView;
static bool testLocal;static int dirtyCalls,stopCalls,loopCalls,blendCalls,viewCalls,clampCalls,locationCalls;
static void* capturedMontage;static ViewVector capturedView;static ViewRotation capturedRotation;static float testEntryAlpha;
static void* test_find_prone(void* pawn){return pawn==testPawn?testProne:nullptr;}
static void* test_camera_class(bool){return reinterpret_cast<void*>(0x111);}
static void* test_arms_class(bool){return reinterpret_cast<void*>(0x222);}
static void* test_find_component(void* pawn,void** klass){return pawn!=testPawn?nullptr:(*klass==reinterpret_cast<void*>(0x111)?testCamera:(*klass==reinterpret_cast<void*>(0x222)?testArms:nullptr));}
static bool test_is_local(void*){return testLocal;}
static void* test_resolve_soft(const void*){return testForward;}
static void* test_resolve_weak(const void*){return testView;}
static void test_root(void* anim,uint8_t mode){memcpy(static_cast<unsigned char*>(anim)+0x30,&mode,1);}
static void test_dirty(void*){dirtyCalls++;}
static void test_stop(void*,float,void*){stopCalls++;}
static uint64_t* test_section(void*,uint64_t* out,int index){assert(index==0);*out=0x1234;return out;}
static void test_loop(void*,uint64_t from,uint64_t to,void* asset){assert(from==0x1234&&to==from&&asset==testForward);loopCalls++;}
static float test_blend(void*,void* asset,const MontageBlendSettings& settings,float rate,uint8_t type,float start,bool stop){
 blendCalls++;capturedMontage=asset;capturedPosition=start;capturedRate=rate;capturedSettings=settings;assert(type==0&&stop);return 123.f;
}
static void test_original_view(void*,void*){viewCalls++;}
static ViewVector* test_clamp(ViewVector* out,void* pawn,void* view,const ViewVector* target){assert(pawn==testPawn&&view==testView);clampCalls++;*out=*target;out->z-=0.25;return out;}
static bool test_location(void* view,const ViewVector& target,bool sweep,void* hit,uint8_t teleport){assert(view==testView&&!sweep&&!hit&&!teleport);capturedView=target;locationCalls++;return true;}
static bool test_rotation(void* view,const ViewRotation& rotation,uint8_t teleport){assert(view==testView&&!teleport);capturedRotation=rotation;return true;}
static float test_progress(void*){return testEntryAlpha;}
static ViewRotation* test_control_rotation(void*,ViewRotation* out){*out={-89.9,37.5,13.};return out;}
template<size_t N>static void object_id(std::array<unsigned char,N>& obj,int id){set(obj,0xc,id);set(obj,0x18,uint64_t(id*100));}
static void continuous_tests(unsigned char* fake){
 rootModeCount=ownerViewCount=knownCount=0;testLocal=true;dirtyCalls=stopCalls=loopCalls=blendCalls=viewCalls=clampCalls=locationCalls=0;
 std::array<unsigned char,0x700> pawn={};std::array<unsigned char,0x300> prone={},camera={},world={},localBody={},equipmentArms={},extraArms={},capture={},peer={};
 std::array<unsigned char,0xb0> worldAnim={},localAnim={};std::array<unsigned char,0x200> forward={},incoming={},active={};
 std::array<unsigned char,0x600> capsule={};std::array<unsigned char,0x250> root={},viewRoot={};std::array<unsigned char,0x1c0> viewActor={};std::array<unsigned char,0x28> controller={};
 unsigned char soft[40]={};void* activeList[1]={active.data()};void* animTable[0x60]={};void* pawnTable[0x110]={};void* controllerTable[0x100]={};
 animTable[0x2e8/8]=reinterpret_cast<void*>(&test_blend);pawnTable[0x710/8]=reinterpret_cast<void*>(&test_find_component);pawnTable[0x808/8]=reinterpret_cast<void*>(&test_is_local);controllerTable[0x780/8]=reinterpret_cast<void*>(&test_control_rotation);
 object_id(pawn,1001);object_id(prone,1002);object_id(world,1003);object_id(localBody,1004);object_id(equipmentArms,1005);object_id(extraArms,1006);object_id(capture,1007);object_id(peer,1008);object_id(worldAnim,1009);object_id(localAnim,1010);object_id(forward,1011);object_id(incoming,1012);
 testPawn=pawn.data();testProne=prone.data();testCamera=camera.data();testForward=forward.data();testArms=extraArms.data();testView=viewActor.data();
 findProne=&test_find_prone;camcorderClass=&test_camera_class;firstPersonArmsClass=&test_arms_class;resolveSoft=&test_resolve_soft;resolveWeak=&test_resolve_weak;
 setRootMode=&test_root;markRenderDirty=&test_dirty;stopMontage=&test_stop;sectionName=&test_section;loopSection=&test_loop;
 // Execute the supported executable's actual leaf getter, not a mock of our assumed bitfield.
 sceneVisible=reinterpret_cast<SceneVisibleFn>(fake+0x29c96a0);
 originalView=&test_original_view;clampView=&test_clamp;setViewLocation=&test_location;setViewRotation=&test_rotation;entryProgress=&test_progress;eyeHeightVariable=nullptr;
 set(pawn,0,static_cast<void*>(pawnTable));set(pawn,0x328,static_cast<void*>(world.data()));set(pawn,0x338,static_cast<void*>(capsule.data()));set(pawn,0x1b8,static_cast<void*>(root.data()));set(pawn,0x2d8,static_cast<void*>(controller.data()));
 set(controller,0,static_cast<void*>(controllerTable));set(viewActor,0x1b8,static_cast<void*>(viewRoot.data()));
 set(prone,0x142,uint8_t(1));set(prone,0x160,static_cast<void*>(soft));set(prone,0x168,8);
 set(camera,0x2d8,static_cast<void*>(localBody.data()));set(camera,0x2d0,static_cast<void*>(equipmentArms.data()));set(camera,0x2e0,static_cast<void*>(capture.data()));
 for(auto component:{world.data(),localBody.data(),equipmentArms.data(),extraArms.data(),capture.data()})memcpy(component+0xa8,&testPawn,8);
 set(peer,0xa8,reinterpret_cast<void*>(0x777));
 set(localBody,0x1a8,uint8_t(0x20));set(localBody,0x1a9,uint8_t(0));set(localBody,0x29c,uint8_t(0x20));
 assert(sceneVisible(localBody.data())); // Real bVisible set, old v0.3 bit clear.
 set(worldAnim,0,static_cast<void*>(animTable));set(worldAnim,0x20,static_cast<void*>(world.data()));set(worldAnim,0x30,uint8_t(3));
 set(localAnim,0,static_cast<void*>(animTable));set(localAnim,0x20,static_cast<void*>(localBody.data()));set(localAnim,0x30,uint8_t(1));
 set(forward,0x90,2.f);set(incoming,0x90,4.f);
 auto pawnBefore=pawn;
 assert(RunCrawlCall(fake+specs[4].rva,worldAnim.data(),incoming.data(),1.f)==123.f);
 assert(field<uint8_t>(worldAnim.data(),0x30)==1&&capturedMontage==incoming.data()&&rootModeCount==1&&pawn==pawnBefore);
 assert(RunCrawlCall(fake+specs[4].rva,localAnim.data(),incoming.data(),1.f)==123.f);
 assert(capturedMontage==forward.data()&&loopCalls==1&&field<uint8_t>(localAnim.data(),0x30)==1);
 set(active,0,static_cast<void*>(forward.data()));set(active,0x168,0.7f);set(active,0x190,1.f);set(localAnim,0x98,static_cast<void*>(activeList));set(localAnim,0xa0,1);
 int played=blendCalls;assert(RunCrawlCall(fake+specs[4].rva,localAnim.data(),incoming.data(),1.f)==2.f);assert(blendCalls==played&&loopCalls==1);
 RunCrawlStop(fake+specs[7].rva,worldAnim.data(),incoming.data(),0.3f);assert(field<uint8_t>(worldAnim.data(),0x30)==1&&rootModeCount==1);
 set(capsule,0x598,40.f);set(capsule,0x240,1.);set(root,0x210,ViewVector{10,20,100});set(viewRoot,0x210,ViewVector{500,600,110});testEntryAlpha=1.f;
 auto captureBefore=capture;auto peerBefore=peer;
 RunViewCall(fake+specs[8].rva,prone.data(),pawn.data());
 assert(viewCalls==1&&clampCalls==1&&locationCalls==1&&std::fabs(capturedView.x-10)<1e-8&&std::fabs(capturedView.y-20)<1e-8&&std::fabs(capturedView.z-95.75)<1e-8);
 assert(capturedRotation.pitch==-89.9&&capturedRotation.yaw==37.5&&capturedRotation.roll==0);
 assert(ownerViewCount==3&&(field<uint8_t>(world.data(),0x29c)&0x10)&&(field<uint8_t>(extraArms.data(),0x29c)&0x10));
 assert(field<uint8_t>(localBody.data(),0x29c)==0x20&&capture==captureBefore&&peer==peerBefore);
 hide_duplicate(peer.data(),localBody.data(),pawn.data());assert(peer==peerBefore&&ownerViewCount==3);
 // Engine presentation can rewrite flags each frame: reassert only our owned view flags.
 set(extraArms,0x29c,uint8_t(0));update_owner_view(pawn.data());assert(field<uint8_t>(extraArms.data(),0x29c)&0x10);
 set(prone,0x142,uint8_t(0));RunCrawlStop(fake+specs[7].rva,worldAnim.data(),incoming.data(),0.3f);
 assert(field<uint8_t>(worldAnim.data(),0x30)==3&&rootModeCount==0&&ownerViewCount==0&&field<uint8_t>(world.data(),0x29c)==0&&field<uint8_t>(extraArms.data(),0x29c)==0);
 // Preserve pre-existing invisibility, and never hide everything if the kept body disappears.
 set(world,0x29c,uint8_t(0x10));update_owner_view(pawn.data());assert(ownerViewCount==2);restore_owner_view(pawn.data());assert(field<uint8_t>(world.data(),0x29c)==0x10);
 set(world,0x29c,uint8_t(0));update_owner_view(pawn.data());
 set(localBody,0x1a8,uint8_t(0xdf));set(localBody,0x1a9,uint8_t(8)); // All other flags set, bVisible clear; stale v0.3 bit set.
 assert(!sceneVisible(localBody.data()));update_owner_view(pawn.data());assert(ownerViewCount==0&&field<uint8_t>(world.data(),0x29c)==0);
 set(localBody,0x1a8,uint8_t(0x20));set(localBody,0x1a9,uint8_t(0));
 // A peer/spectator path is not hidden or camera-stabilized by these owner-only changes.
 testLocal=false;set(prone,0x142,uint8_t(1));int writes=dirtyCalls,positions=locationCalls;RunViewCall(fake+specs[8].rva,prone.data(),pawn.data());assert(dirtyCalls==writes&&locationCalls==positions&&ownerViewCount==0);
 testLocal=true;testEntryAlpha=0.5f;RunViewCall(fake+specs[8].rva,prone.data(),pawn.data());assert(std::fabs(capturedView.x-255)<1e-8&&std::fabs(capturedView.z-102.75)<1e-8);restore_owner_view(pawn.data());
 // Respect another system changing root-motion mode before exit.
 set(worldAnim,0x30,uint8_t(3));ignore_crawl_root(worldAnim.data());set(worldAnim,0x30,uint8_t(2));set(prone,0x142,uint8_t(0));stop_crawl(worldAnim.data(),0.3f,incoming.data());assert(field<uint8_t>(worldAnim.data(),0x30)==2&&rootModeCount==0);
 // Also handle a build/runtime state reusing the main mesh as the local visible body.
 set(camera,0x2d8,static_cast<void*>(world.data()));set(prone,0x142,uint8_t(1));set(worldAnim,0x30,uint8_t(3));
 RunCrawlCall(fake+specs[4].rva,worldAnim.data(),incoming.data(),1.f);assert(capturedMontage==forward.data()&&field<uint8_t>(worldAnim.data(),0x30)==1);
 testLocal=false;RunCrawlCall(fake+specs[4].rva,worldAnim.data(),incoming.data(),1.f);assert(capturedMontage==incoming.data());testLocal=true;
 set(prone,0x142,uint8_t(0));stop_crawl(worldAnim.data(),0.3f,incoming.data());assert(rootModeCount==0);set(camera,0x2d8,static_cast<void*>(localBody.data()));
 set(world,0x29c,uint8_t(0));update_owner_view(pawn.data());set(world,0xc,99999);restore_owner_view(pawn.data());assert(field<uint8_t>(world.data(),0x29c)&0x10);assert(ownerViewCount==0); // Recycled object is never restored as the old object.
 auto anchor=steady_target({1,2,100},40,1,36);assert(anchor.x==1&&anchor.y==2&&anchor.z==96);
 auto blended=blend_view({9,8,7},{1,2,3},NAN);assert(blended.x==1&&blended.y==2&&blended.z==3);
 puts("PASS real engine visibility getter regression (actual bit set/old bit clear and inverse), continuous input ownership/root-mode restoration, uninterrupted local cycle, wall clamp, steady view, owner-only duplicate suppression, peer/capture preservation, and restoration.");
 findProne=nullptr;camcorderClass=firstPersonArmsClass=nullptr;ownerViewCount=rootModeCount=0;
}
