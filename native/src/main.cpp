// swos - ReXGlue Recompiled Project

#include "generated/default/swos_init.h"

#include "swos_app.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <windows.h>
#include <rex/exception_handler.h>
#include <rex/system/thread.h>
#include <rex/system/thread_state.h>
#include "swos_replay_overlay.h"
#include "swos_save_backend_test.h"
#include "swos_competition_test.h"

static thread_local uint32_t swos_seed_state=0;
static thread_local uint8_t swos_seed_original_id=0;
static void SwosModernSeedBegin(bool groupStage){
  if(!REXCVAR_GET(swos_cup_seeding)||REXCVAR_GET(swos_mod)!="2026-27"||!swos_guest_memory||swos_seed_state)return;
  auto* base=swos_guest_memory->TranslateVirtual<uint8_t*>(0);
  const auto read32=[&](uint32_t at){return uint32_t(base[at])<<24|uint32_t(base[at+1])<<16|uint32_t(base[at+2])<<8|base[at+3];};
  const auto read16=[&](uint32_t at){return unsigned(base[at])<<8|base[at+1];};
  const auto state=read32(0x824F298C),stage=read32(0x824F2990);
  if(state!=0x82538358||stage!=state+read16(state+84)*118||read16(state+82)!=5)return;
  const auto id=base[state+46];const auto round=read16(state+84);
  if(id!=4&&id!=21&&id!=22)return;
  if(groupStage){
    if(round!=0||read16(stage+350)==0||read16(stage+354)!=(id==4?32u:24u))return;
  }else if(round<1||round>4||read16(stage+350)!=0||read16(stage+354)!=(32u>>round))return;
  // Only this pairing call sees the generic ID; all other cup logic keeps its ID.
  swos_seed_state=state;swos_seed_original_id=id;base[state+46]=255;
}
void SwosModernCupSeedBegin(){SwosModernSeedBegin(false);}
void SwosModernGroupSeedBegin(){SwosModernSeedBegin(true);}
void SwosModernCupSeedEnd(){
  if(!swos_seed_state)return;
  swos_guest_memory->TranslateVirtual<uint8_t*>(swos_seed_state)[46]=swos_seed_original_id;
  swos_seed_state=0;
}

void SwosModernSeasonYear(PPCRegister& year) {
  // The saved career stores an elapsed-season index, not a calendar year.
  // Shift both displayed year components; progression and old saves retain it.
  if(REXCVAR_GET(swos_mod)=="2026-27")year.s64+=30;
}

void SwosCareerCalendar(PPCRegister& yearByte,PPCRegister& yearStorage) {
  if(REXCVAR_GET(swos_mod)!="2026-27"||!swos_guest_memory||yearStorage.u32!=0x824F2964)return;
  // The live career header uses a legacy two-digit calendar byte, whereas
  // the management-history screen above uses an elapsed-season index.
  auto* p=swos_guest_memory->TranslateVirtual<uint8_t*>(yearStorage.u32+2);
  const unsigned original=unsigned(p[0])<<8|p[1];
  if(original<1996||original>2095||yearByte.u32>99)return;
  const unsigned modern=original+30;p[0]=uint8_t(modern>>8);p[1]=uint8_t(modern);
  yearByte.u64=(yearByte.u32+30)%100;
}

void SwosCareerSeedValidate(PPCRegister& stack) {
  if(REXCVAR_GET(swos_mod)!="2026-27"||!swos_guest_memory)return;
  (void)stack;
  // Career and cup initialization share this loader. Preserve every valid
  // entrant, and repair only references outside the current country file.
  auto* base=swos_guest_memory->TranslateVirtual<uint8_t*>(0);
  const auto word=[&](uint32_t at){return unsigned(base[at])<<8|base[at+1];};
  const auto pointer=[&](uint32_t at){return uint32_t(base[at])<<24|uint32_t(base[at+1])<<16|uint32_t(base[at+2])<<8|base[at+3];};
  const unsigned count=word(0x824F2982);uint32_t list=pointer(0x824F299C);
  // The career copies cup descriptors into adjacent fixed-size buffers, then
  // runs legacy qualification writes there. Expanded 36-team descriptors have
  // a longer header, so their inline entrant area overlaps the next buffer.
  // Import the configured modern entrants from separate process-lifetime
  // storage instead of treating the neighbouring descriptor as extra teams.
  static std::array<uint32_t,3> careerEntrants{};
  const std::array<uint32_t,3> careerBuffers={0x82504188,0x825041D8,0x82504258};
  const std::array<uint32_t,3> originalCups={0x824A4E30,0x824A4E80,0x824A4EE8};
  if(count==36)for(unsigned cup=0;cup<3;cup++){
    const uint32_t descriptor=careerBuffers[cup];
    if(list!=descriptor+47||base[descriptor]!=cup||base[descriptor+14]!=5||base[descriptor+15]!=36)continue;
    const auto found=swos_relocated_addresses.find(originalCups[cup]);
    if(found==swos_relocated_addresses.end())throw std::runtime_error("Career cup descriptor missing");
    const uint32_t source=found->second;
    if(source<swos_mod_blob_begin||uint64_t(source)+119>uint64_t(swos_mod_blob_begin)+swos_mod_blob_size||base[source+15]!=36)
      throw std::runtime_error("Invalid career cup descriptor");
    if(!careerEntrants[cup])careerEntrants[cup]=swos_guest_memory->SystemHeapAlloc(72);
    if(!careerEntrants[cup])throw std::runtime_error("Career participant allocation failed");
    list=careerEntrants[cup];std::memcpy(base+list,base+source+47,72);
    for(unsigned byte=0;byte<4;byte++)base[0x824F299C+byte]=uint8_t(list>>(24-8*byte));
    REXLOG_INFO("SWOS career expanded cup {}: 36 configured entrants in separate storage",cup);
    return; // Configured entrants were validated by the competition-data audit.
  }
  if(!count||count>256||list<0x82490000||uint64_t(list)+count*2>0x826E4B4C)return;
  std::array<unsigned,256> sizes{};std::array<bool,65536> used{};
  for(unsigned country=0;country<255;country++){
    const unsigned begin=word(0x8249B870+2*country),end=word(0x8249B872+2*country);
    if(end>=begin&&end-begin<=256)sizes[country]=end-begin;
  }
  for(unsigned i=0;i<count;i++){
    const unsigned country=base[list+2*i],slot=base[list+2*i+1];
    if(slot<sizes[country])used[country*256+slot]=true;
  }
  for(unsigned i=0;i<count;i++){
    const unsigned country=base[list+2*i],old=base[list+2*i+1];
    if(old<sizes[country])continue;
    unsigned replacement=0;
    while(replacement<sizes[country]&&used[country*256+replacement])++replacement;
    if(replacement==sizes[country])throw std::runtime_error("Career qualification has no available club in country "+std::to_string(country));
    base[list+2*i+1]=uint8_t(replacement);used[country*256+replacement]=true;
    REXLOG_INFO("SWOS career qualification repaired: country={} legacy slot={} current slot={} available={}",country,old,replacement,sizes[country]);
  }
}

static bool SwosCrashProbe(rex::arch::Exception* exception,void*) {
  if(exception->code()!=rex::arch::Exception::Code::kAccessViolation ||
     !swos_guest_memory)return false;
  std::ofstream out("logs/swos-null-access.txt",std::ios::trunc);
  out<<std::hex<<"fault_address="<<exception->fault_address()<<"\n";
  out<<std::hex<<"native_pc="<<exception->pc()<<"\nnative_rva="<<(exception->pc()-reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))<<"\n";
  // Keep the original mapped image for offline reconstruction of the career
  // country-file lookup. Do not dereference the pointer which faulted.
  std::ofstream snapshot("logs/swos-crash-data.bin",std::ios::binary);
  snapshot.write(reinterpret_cast<const char*>(swos_guest_memory->TranslateVirtual<const uint8_t*>(0x82490000)),0x254B4C);
#if REX_ARCH_AMD64
  const auto* host=exception->thread_context();
  for(unsigned i=0;i<16;i++)out<<"host_r"<<std::dec<<i<<"="<<std::hex<<host->int_registers[i]<<"\n";
#endif
  auto* thread=rex::runtime::Thread::GetCurrentThread();
  if(thread&&thread->thread_state()){
    const auto* c=thread->thread_state()->context();
    out<<"guest_lr="<<c->lr<<"\nstack="<<c->r1.u32<<"\n";
    const PPCRegister* registers[]={&c->r0,&c->r1,&c->r2,&c->r3,&c->r4,&c->r5,&c->r6,&c->r7,&c->r8,&c->r9,&c->r10,&c->r11,&c->r12,&c->r13,&c->r14,&c->r15,&c->r16,&c->r17,&c->r18,&c->r19,&c->r20,&c->r21,&c->r22,&c->r23,&c->r24,&c->r25,&c->r26,&c->r27,&c->r28,&c->r29,&c->r30,&c->r31};
    for(unsigned i=0;i<32;i++)out<<"r"<<std::dec<<i<<"="<<std::hex<<registers[i]->u64<<"\n";
  }
  out.flush();
  return false; // Observe only; never suppress or resume an invalid access.
}

void SwosInstallCrashProbe(){
  if(!REXCVAR_GET(swos_player_probe))return;
  static bool installed=false;if(installed)return;
  rex::arch::ExceptionHandler::Install(SwosCrashProbe,nullptr);installed=true;
}

extern void sub_820AB3A8(PPCContext&, uint8_t*);

void SwosPlayerDrawProbe(PPCRegister& stack, PPCRegister& sprite,
    PPCRegister& x, PPCRegister& y, PPCRegister& flags) {
  if(!REXCVAR_GET(swos_player_probe)||!swos_guest_memory||sprite.u32<341||sprite.u32>946)return;
  static unsigned count=0;if(count>=48)return;
  const auto* context=reinterpret_cast<const PPCContext*>(reinterpret_cast<const uint8_t*>(&stack)-offsetof(PPCContext,r1));
  if(context->lr!=0x8216C82C && context->lr!=0x8216C844 && context->lr!=0x8216C850)return;
  const auto* regs=swos_guest_memory->TranslateVirtual<const uint8_t*>(0x824F2964);
  const auto u32=[](const uint8_t* b){return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];};
  const uint32_t a0=u32(regs+32),a1=u32(regs+36),a2=u32(regs+40),a3=u32(regs+44),a4=u32(regs+48),a5=u32(regs+52),a6=u32(regs+56);
  REXLOG_INFO("SWOS player identity probe {}: sprite={} x={} y={} flags={} caller={:08X} A0={:08X} A1={:08X} A2={:08X} A3={:08X} A4={:08X} A5={:08X} A6={:08X}",
      count,sprite.u32,x.s32,y.s32,flags.u32,uint32_t(context->lr),a0,a1,a2,a3,a4,a5,a6);
  if(count==0){
    std::filesystem::create_directories("logs");
    // Only the original mapped .data section is copied. No guest heap pointer
    // is dereferenced speculatively, and no guest bytes are modified.
    std::ofstream out("logs/player-identity-data.bin",std::ios::binary);
    out.write(reinterpret_cast<const char*>(swos_guest_memory->TranslateVirtual<const uint8_t*>(0x82490000)),0x254B4C);
    if(!out)REXLOG_WARN("SWOS player identity snapshot could not be written");
  }
  ++count;
}

bool SwosUnifiedMenuPanel(PPCRegister& stack, PPCRegister& object,
    PPCRegister& x, PPCRegister& y, PPCRegister& width, PPCRegister& height,
    PPCRegister& colour, PPCRegister& alpha) {
  if (!REXCVAR_GET(swos_menu_test) || !swos_guest_memory) return false;
  const int w=width.s32,h=height.s32;
  if (w<20 || w>640 || h<7 || h>64 || object.u32<0x10000 || object.u32>0xBFFFF000) return false;
  auto* p=swos_guest_memory->TranslateVirtual<uint8_t*>(object.u32);
  const auto be32=[](const uint8_t* b){return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];};
  if (!be32(p+448)) return true;
  const unsigned paletteOffset=((colour.u32&255)*3)&255;
  const auto* source=p+452+paletteOffset;
  const int r=source[0]*4,g=source[1]*4,b=source[2]*4;
  if (r>252||g>252||b>252) return false;
  std::array<int,3> base;
  const int hi=std::max({r,g,b}),lo=std::min({r,g,b});
  if(hi-lo<28) base=hi<50?std::array<int,3>{25,40,73}:std::array<int,3>{57,74,104};
  else if(g>r*1.3&&g>b*1.2) base={20,139,83};
  else if(b>r*1.3&&b>g*1.2) base={39,80,183};
  else if(r>g*1.8) base=hi>180?std::array<int,3>{191,43,66}:std::array<int,3>{118,27,61};
  else base={151,91,29};
  // r1 is explicitly passed from the generated PPCContext. Clone it for nested
  // guest calls: the caller's registers and LR must survive this entry hook.
  static_assert(std::is_standard_layout_v<PPCContext>);
  const auto* original=reinterpret_cast<const PPCContext*>(reinterpret_cast<const uint8_t*>(&stack)-offsetof(PPCContext,r1));
  PPCContext call=*original;
  auto* memoryBase=swos_guest_memory->TranslateVirtual<uint8_t*>(0);
  auto* scratch=p+452+240;const std::array<uint8_t,3> saved={scratch[0],scratch[1],scratch[2]};
  // The original panel uses at most six instances. Per-row geometry exhausted
  // the shared instance pool in the two-team screen. Keep the same upper bound.
  const uint8_t shadowMode=p[1288];p[1288]=0;
  unsigned instances=0;
  const auto rectangle=[&](int sx,int sy,int sw,int sh,const std::array<int,3>& rgb,int opacity){
    for(unsigned c=0;c<3;c++)scratch[c]=uint8_t(std::clamp(rgb[c]/4,0,63));
    call.r1=stack;call.r3=object;call.r4.s64=sx;call.r5.s64=sy;
    call.r6.s64=sw;call.r7.s64=sh;call.r8.u64=80;call.r9.u64=opacity;
    sub_820AB3A8(call,memoryBase);
    ++instances;
  };
  const int opacity=std::min(255u,alpha.u32&255);
  rectangle(x.s32+1,y.s32+2,w-2,h,{5,12,28},opacity*2/3);
  const auto band=[&](int row,int bandHeight,int inset,double factor,int bias){
    std::array<int,3> rgb;
    for(unsigned c=0;c<3;c++)rgb[c]=std::clamp(int(base[c]*factor)+bias,0,252);
    rectangle(x.s32+inset,y.s32+row,w-2*inset,bandHeight,rgb,opacity);
  };
  band(0,1,2,1.13,28);band(1,1,1,1.08,0);
  band(2,h-4,0,1.0,0);
  band(h-2,1,1,.94,0);band(h-1,1,2,.89,-15);
  p[1288]=shadowMode;
  std::copy(saved.begin(),saved.end(),scratch);
  static unsigned reports=0;if(reports++<6)REXLOG_INFO("SWOS unified menu panel: {}x{}, palette {}, bounded instances={}",w,h,colour.u32&255,instances);
  return true;
}

void SwosRelocatePointer(PPCRegister& value) {
  const auto found = swos_relocated_addresses.find(value.u32);
  if (found != swos_relocated_addresses.end()) value.u64 = found->second;
}

static std::map<uint32_t,unsigned> swos_number_sprites;
static uint32_t swos_number_atlas=0;
static bool swos_numbers_ready=false;
void SwosSafeNumberSprite(PPCRegister& value) {
  if(REXCVAR_GET(swos_extended_numbers)&&swos_guest_memory){
    const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(0x824F2984);
    const uint32_t sprite=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
    if(sprite>=0x10000&&sprite<=0xBFFFFF90){
      if(value.u32>=1204&&value.u32<=1286)swos_number_sprites[sprite]=value.u32-1187;
      else swos_number_sprites.erase(sprite);
    }
  }
  // BENCH has only 16 number sprites. Higher real shirt numbers otherwise
  // select goal parts or replay frames. Keep the real number in the roster,
  // but use the supported player marker until a 17..99 atlas is available.
  if (!swos_relocated_addresses.empty() && value.u32 >= 1204 && value.u32 <= 1286) {
    static unsigned reports = 0;
    if (reports++ < 16) REXLOG_INFO("SWOS safe shirt-number marker: {}", value.u32 - 1187);
    value.u64 = 1204;
  }
}

static bool SwosReadableGuest(uint32_t address,size_t bytes){
  if(!swos_guest_memory||address<0x10000||address>0xBFFFFFFF-bytes)return false;
  MEMORY_BASIC_INFORMATION info{};const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(address);
  return VirtualQuery(p,&info,sizeof(info)) && info.State==MEM_COMMIT &&
    !(info.Protect&(PAGE_NOACCESS|PAGE_GUARD)) &&
    reinterpret_cast<uintptr_t>(p)+bytes<=reinterpret_cast<uintptr_t>(info.BaseAddress)+info.RegionSize;
}
static std::string SwosPlayerName(unsigned slot){
  if(slot>=32||!swos_guest_memory)return {};
  const auto* q=swos_guest_memory->TranslateVirtual<const uint8_t*>(0x825433C4+(slot/16)*4);
  const uint32_t team=uint32_t(q[0])<<24|uint32_t(q[1])<<16|uint32_t(q[2])<<8|q[3];
  // TeamGame header 42 bytes; PlayerInfo is 61 bytes, fullName at +38.
  const uint32_t address=team+80+(slot%16)*61;
  if(!SwosReadableGuest(address,23))return {};
  const char* name=swos_guest_memory->TranslateVirtual<const char*>(address);
  size_t length=0;while(length<23&&name[length])length++;
  if(!length||length==23)return {};
  for(size_t i=0;i<length;i++)if(uint8_t(name[i])<32)return {};
  return std::string(name,length);
}
void SwosNumberRegistrationProbe(PPCRegister& object,PPCRegister& id){
  if((!REXCVAR_GET(swos_number_probe)&&!REXCVAR_GET(swos_extended_numbers))||id.u32!=1188||!SwosReadableGuest(object.u32,64))return;
  swos_number_atlas=object.u32;
  if(!REXCVAR_GET(swos_number_probe))return;
  const auto read=[](uint32_t address){const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(address);return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  const auto vtable=read(object.u32);if(!SwosReadableGuest(vtable,32))return;
  REXLOG_INFO("SWOS number atlas: object={:08X} vtable={:08X} register={:08X} draw={:08X}",object.u32,vtable,read(vtable+4),read(vtable+8));
  for(unsigned offset=4;offset<64;offset+=4)REXLOG_INFO("SWOS number atlas field +{}={:08X}",offset,read(object.u32+offset));
  const auto slots=read(object.u32+8);
  if(SwosReadableGuest(slots,2001*4))for(unsigned sprite:{1188u,1197u,1400u,1482u,1900u}){
    const auto frame=read(slots+sprite*4);REXLOG_INFO("SWOS number frame {}={:08X}",sprite,frame);
    if(!SwosReadableGuest(frame,64))continue;
    const auto vt=read(frame);if(SwosReadableGuest(vt,8))REXLOG_INFO("SWOS number frame vtable={:08X} initialize={:08X}",vt,read(vt+4));
    for(unsigned offset=4;offset<64;offset+=4)REXLOG_INFO("SWOS number frame {} field +{}={:08X}",sprite,offset,read(frame+offset));
  }
}
extern void sub_820B7328(PPCContext&,uint8_t*);
extern void sub_820B7698(PPCContext&,uint8_t*);
void SwosRegisterExtendedNumbers(PPCRegister& stack){
  if(!REXCVAR_GET(swos_extended_numbers)||!SwosReadableGuest(swos_number_atlas,24))return;
  auto* base=swos_guest_memory->TranslateVirtual<uint8_t*>(0);
  const auto read=[&](uint32_t address){const auto* p=base+address;return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  if(read(swos_number_atlas)!=0x82015D00||read(swos_number_atlas+20)<1483)return;
  const auto frames=read(swos_number_atlas+8);
  if(!SwosReadableGuest(frames,1483*4))return;
  for(unsigned i=1400;i<=1482;i++){
    const auto frame=read(frames+i*4);
    if(!SwosReadableGuest(frame,64)||read(frame)!=0x82015CB0)return;
    if(!swos_numbers_ready&&read(frame+8)!=0){REXLOG_WARN("SWOS extended numbers: occupied frame {}; retaining safe marker",i);return;}
  }
  const auto* original=reinterpret_cast<const PPCContext*>(reinterpret_cast<const uint8_t*>(&stack)-offsetof(PPCContext,r1));
  static uint32_t filename=0;if(!filename){filename=swos_guest_memory->SystemHeapAlloc(32);if(!filename)return;std::memcpy(base+filename,"shirt99.dds",12);}
  const auto previous=read(swos_number_atlas+4);
  PPCContext call=*original;call.r3.u64=filename;sub_820B7328(call,base);
  const auto texture=read(swos_number_atlas+4);
  if(texture){
    for(unsigned number=17;number<=99;number++){
      const unsigned cell=number-17;call=*original;
      call.r3.u64=1400+cell;call.r4.u64=(cell%16)*10+1;call.r5.u64=(cell/16)*8+1;
      call.r6.u64=7;call.r7.u64=5;call.r8.u64=3;call.r9.u64=2;
      sub_820B7698(call,base);
    }
    swos_numbers_ready=true;
    REXLOG_INFO("SWOS extended numbers registered: 17..99, frames 1400..1482, texture={:08X}",texture);
  }
  // +4 holds the resolved current texture, not an asset handle. Restore the
  // exact field instead of passing that pointer through the asset resolver.
  auto* p=base+swos_number_atlas+4;for(unsigned b=0;b<4;b++)p[b]=uint8_t(previous>>(24-8*b));
}
void SwosDrawExtendedNumber(PPCRegister& sprite,PPCRegister& image){
  if(!REXCVAR_GET(swos_extended_numbers)||!swos_numbers_ready||image.u32!=1204)return;
  const auto found=swos_number_sprites.find(sprite.u32);if(found==swos_number_sprites.end())return;
  image.u64=1400+found->second-17;
  static std::map<unsigned,bool> seen;if(seen.emplace(found->second,true).second)REXLOG_INFO("SWOS real shirt number rendered: {} frame={}",found->second,image.u32);
}
void SwosUpdateClubCrests(unsigned);
void SwosWorldPlayerIdentity(PPCRegister& sprite,PPCRegister& slot){
  SwosUpdateClubCrests(slot.u32);
  if(slot.u32<32&&swos_wide_scene_prepared.load(std::memory_order_acquire))swos_wide_scene_stamp.store(SwosReplayClock(),std::memory_order_release);
  if(!REXCVAR_GET(swos_player_probe)||slot.u32>=32)return;
  static std::array<bool,32> seen{};if(seen[slot.u32])return;seen[slot.u32]=true;
  REXLOG_INFO("SWOS world player identity: slot={} sprite={} name={}",slot.u32,sprite.u32,SwosPlayerName(slot.u32));
}
static thread_local bool swos_test_black_hair_palette = false;
static thread_local std::string swos_named_hair;
static thread_local std::string swos_named_player;
static thread_local bool swos_capture_blond=false;
static std::array<std::array<uint8_t,12>,3> swos_blond_hair{};
static bool swos_blond_hair_ready=false;
struct SwosHairRule {std::string mode,skin;};
#include "swos_individual_appearance.h"
#include "swos_club_crests.h"
#include "swos_graphics_test.h"
extern void sub_82154BF0(PPCContext&, uint8_t*);
static void SwosSeedBlondHair(PPCRegister& table,const uint8_t* palette){
  if(swos_blond_hair_ready)return;
  // Use the original RGB converter and its quantization, independently of
  // whether a naturally blond player happens to participate in this match.
  static uint32_t scratch=0;
  if(!scratch)scratch=swos_guest_memory->SystemHeapAlloc(512);
  if(!scratch)return;
  auto* bytes=swos_guest_memory->TranslateVirtual<uint8_t*>(scratch);
  const auto* original=reinterpret_cast<const PPCContext*>(reinterpret_cast<const uint8_t*>(&table)-offsetof(PPCContext,r4));
  auto* base=swos_guest_memory->TranslateVirtual<uint8_t*>(0);
  const auto readFloat=[&](uint32_t address){const auto* p=base+address;uint32_t bits=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];float value;std::memcpy(&value,&bits,4);return value;};
  const float scale=readFloat(0x82004220),bias=readFloat(0x820046F0);
  unsigned i=0;
  for(unsigned index:{15u,15u,6u}){
    bytes[0]=255;for(unsigned c=0;c<3;c++)bytes[c+1]=palette[index*3+c]*4;
    PPCContext call=*original;call.r1.u64=scratch+480;
    call.r3.u64=scratch;call.r4.u64=scratch+4;call.r5.u64=scratch+5;call.r6.u64=scratch+6;
    sub_82154BF0(call,base);
    const float values[]={std::fma(float(bytes[4]),scale,-bias),std::fma(float(bytes[6]),scale,-bias),float(bytes[5])*scale};
    for(unsigned c=0;c<3;c++){uint32_t bits;std::memcpy(&bits,&values[c],4);for(unsigned b=0;b<4;b++)swos_blond_hair[i][c*4+b]=uint8_t(bits>>(24-8*b));}
    ++i;
  }
  swos_blond_hair_ready=true;
  REXLOG_INFO("SWOS blond hair seeded from original RGB converter; skin and kit slots untouched");
}
static const std::map<std::string,SwosHairRule>& SwosHairRules(){
  static const auto rules=[](){
    std::map<std::string,SwosHairRule> result={
      {"JONAS URBIG",{"brown","light"}},{"JOSIP STANISIC",{"darkbrown","light"}},
      {"ALEKSANDAR PAVLOVIC",{"darkbrown","light"}},{"HARRY KANE",{"brown","light"}}};
    const auto file=REXCVAR_GET(swos_hair_rules);if(file.empty())return result;
    const auto rulePath=rex::filesystem::GetExecutableFolder().parent_path()/file;
    std::ifstream input(rulePath);if(!input)throw std::runtime_error("Missing individual hair-rule file");
    std::string line;unsigned count=0;
    while(std::getline(input,line)){
      if(!line.empty()&&line.back()=='\r')line.pop_back();
      if(line.empty()||line[0]=='#')continue;
      const auto a=line.find('\t'),b=a==std::string::npos?a:line.find('\t',a+1);
      if(a==std::string::npos||b==std::string::npos)throw std::runtime_error("Invalid individual hair-rule row");
      const auto name=line.substr(0,a),mode=line.substr(a+1,b-a-1),skin=line.substr(b+1);
      if(name.empty()||name.size()>23||
         (mode!="brown"&&mode!="darkbrown"&&mode!="blond"&&mode!="auburn"&&mode!="grey")||
         (skin!="light"&&skin!="dark"))throw std::runtime_error("Unsupported individual hair rule");
      result[name]={mode,skin};++count;
    }
    REXLOG_INFO("SWOS named hair rules loaded: {} rows",count);return result;
  }();return rules;
}

void SwosNaturalSkinPalette(PPCRegister& colour_table) {
  SwosSelectAppearanceRule(colour_table.u32);
  swos_test_black_hair_palette = false;
  swos_named_hair.clear();swos_named_player.clear();
  swos_capture_blond=false;
  const auto test=REXCVAR_GET(swos_hair_palette_test);
  if(swos_guest_memory && (REXCVAR_GET(swos_individual_hair) || test=="brown" || test=="grey" || test=="auburn") &&
     colour_table.u32>=0x10000 && colour_table.u32<=0xBFFFFFE0) {
    const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(colour_table.u32);
    const auto at=[&](unsigned i){return unsigned(p[i*2])<<8|p[i*2+1];};
    // Restrict this diagnostic to the existing light-skin / black-hair set.
    // The dark-skin set keeps its original black hair. These are renderer
    // palette identities, not inferred nationalities or individual likenesses.
    bool valid=true;for(unsigned i=0;i<16;i++)if(at(i)>255)valid=false;
    const bool light_skin=at(6)==6&&at(5)==5&&at(4)==4;
    const bool dark_skin=at(6)==4&&at(5)==4&&at(4)==3;
    const bool black_hair=at(13)==3&&at(9)==3&&at(12)==3;
    swos_capture_blond=valid&&at(13)==15&&at(9)==15&&at(12)==6;
    swos_test_black_hair_palette=valid&&light_skin&&black_hair;
    if(REXCVAR_GET(swos_individual_hair)&&valid&&colour_table.u32>=0x824E50F0&&colour_table.u32<0x824E54F0&&((colour_table.u32-0x824E50F0)%32)==0){
      const unsigned slot=(colour_table.u32-0x824E50F0)/32;
      swos_named_player=SwosPlayerName(slot);
      const auto& overrides=SwosHairRules();
      const auto found=overrides.find(swos_named_player);
      if(found!=overrides.end()&&black_hair&&
          ((found->second.skin=="light"&&light_skin)||(found->second.skin=="dark"&&dark_skin))){
        swos_named_hair=found->second.mode;swos_test_black_hair_palette=true;
      }
      static std::array<bool,32> seen{};if(!seen[slot]){seen[slot]=true;REXLOG_INFO("SWOS individual hair binding: slot={} name={} mode={} table={:08X}",slot,swos_named_player,swos_named_hair.empty()?"original":swos_named_hair,colour_table.u32);}
    }
    static unsigned preserved_reports=0;
    if(valid&&dark_skin&&black_hair&&swos_named_hair.empty()&&preserved_reports++<3)
      REXLOG_INFO("SWOS hair test: dark-skin palette excluded; original black hair preserved");
  }
  if (!swos_guest_memory || swos_relocated_addresses.empty()) return;
  // sub_820B0A98 builds the Enhanced shader's hues[16] from this palette
  // object, independently of the classic .256 palette files. Patch its three
  // skin entries before the RGB -> HLS conversion, preserving all kit slots.
  const auto* pointer = swos_guest_memory->TranslateVirtual<const uint8_t*>(0x824E30C8);
  const uint32_t address = uint32_t(pointer[0]) << 24 | uint32_t(pointer[1]) << 16 |
      uint32_t(pointer[2]) << 8 | uint32_t(pointer[3]);
  if (address < 0x10000 || address > 0xBFFFFFFF) return;
  auto* palette = swos_guest_memory->TranslateVirtual<uint8_t*>(address + 452);
  // The source uses six-bit RGB. Refuse to touch an unexpected object layout.
  for (unsigned i = 12; i < 21; ++i) if (palette[i] > 63) return;
  static unsigned reports = 0;
  if (reports++ < 3) REXLOG_INFO("SWOS Enhanced skin palette at {:08X}: light {}/{}/{} -> 61/48/39",
      address, palette[18], palette[19], palette[20]);
  static constexpr uint8_t skin[9] = {22,12,7,45,29,20,61,48,39};
  std::memcpy(palette + 12, skin, sizeof(skin));
  if(REXCVAR_GET(swos_individual_hair))SwosSeedBlondHair(colour_table,palette);
}

void SwosHairPaletteUpload(PPCRegister& hues) {
  struct ApplyLast {uint32_t address;~ApplyLast(){SwosApplyAppearanceRule(address);}} applyLast{hues.u32};
  if(swos_capture_blond&&swos_guest_memory&&hues.u32>=0x10000&&hues.u32<=0xBFFFFF00){
    unsigned i=0;for(unsigned slot:{13u,9u,12u}){
      std::memcpy(swos_blond_hair[i++].data(),swos_guest_memory->TranslateVirtual<const uint8_t*>(hues.u32+slot*16),12);
    }swos_blond_hair_ready=true;
  }
  if(!swos_test_black_hair_palette || !swos_guest_memory ||
     hues.u32<0x10000 || hues.u32>0xBFFFFF00)return;
  const auto test=swos_named_hair.empty()?REXCVAR_GET(swos_hair_palette_test):swos_named_hair;
  if(test=="blond"){
    // Reuse the game's confirmed blond hair values exactly; do not guess a
    // new yellow, and never copy any skin or kit slots from the light palette.
    if(!swos_blond_hair_ready)return;
    unsigned i=0;for(unsigned slot:{13u,9u,12u})
      std::memcpy(swos_guest_memory->TranslateVirtual<uint8_t*>(hues.u32+slot*16),swos_blond_hair[i++].data(),12);
    static std::map<std::string,bool> seen;
    if(seen.emplace(swos_named_player,true).second)REXLOG_INFO("SWOS named dark-blond hair: {}; preserved original skin and kit slots",swos_named_player);
    return;
  }
  if(test!="brown" && test!="darkbrown" && test!="grey" && test!="auburn")return;
  // Brighter diagnostic colors: Recolour.fx multiplies the selected color
  // by texture lightness. The first dark-brown test had no visible effect;
  // the brighter auburn test is confirmed by GPU captures and user feedback.
  // Brown RGB 220/150/85; auburn RGB 240/85/35; grey RGB 140/140/140.
  constexpr float bias=0.00195f;
  const float h=(test=="brown"||test=="darkbrown")?0.080246914f-bias:test=="auburn"?0.040650407f-bias:0.0f;
  const float s=(test=="brown"||test=="darkbrown")?0.658536585f-bias:test=="auburn"?0.872340426f-bias:0.0f;
  const float l=test=="brown"?0.598039216f:test=="darkbrown"?0.45f:test=="auburn"?0.539215686f:0.549019608f;
  for(unsigned slot:{13u,9u,12u}) {
    auto* p=swos_guest_memory->TranslateVirtual<uint8_t*>(hues.u32+slot*16);
    const float values[3]={h,s,l};
    for(unsigned j=0;j<3;j++){
      uint32_t bits;std::memcpy(&bits,&values[j],4);
      p[j*4]=uint8_t(bits>>24);p[j*4+1]=uint8_t(bits>>16);
      p[j*4+2]=uint8_t(bits>>8);p[j*4+3]=uint8_t(bits);
    }
  }
  static unsigned reports=0;
  if(reports++<6)REXLOG_INFO("SWOS isolated hair test {}: HLS={}/{}/{}; changed only slots 13,9,12",test,h,s,l);
}

REX_DEFINE_APP(swos, SwosApp::Create)

static void SwosProjectionDiagnostic(unsigned origin, PPCRegister& name, PPCRegister& matrix) {
  if (!REXCVAR_GET(swos_projection_diagnostics) || !swos_guest_memory ||
      name.u32 != 0x82015778 || matrix.u32 < 0x10000 || matrix.u32 > 0xBFFFFFC0) return;
  const auto* p = swos_guest_memory->TranslateVirtual<const uint8_t*>(matrix.u32);
  float v[16];
  for (unsigned i=0;i<16;++i) {
    const unsigned o=i*4;
    uint32_t bits=uint32_t(p[o])<<24|uint32_t(p[o+1])<<16|uint32_t(p[o+2])<<8|uint32_t(p[o+3]);
    std::memcpy(&v[i], &bits, 4);
  }
  // Ignore moving translation terms when de-duplicating, so a panning world
  // cannot exhaust the log before another menu/render pass is reached.
  static std::map<std::string, bool> seen;
  const auto key=fmt::format("{}:{:.7g}:{:.7g}:{:.7g}:{:.7g}:{:.7g}:{:.7g}",origin,v[0],v[5],v[10],v[15],v[3],v[11]);
  if (seen.size()<96 && seen.emplace(key,true).second)
    REXLOG_INFO("SWOS projection {} @{:08X}: [{},{},{},{}] [{},{},{},{}] [{},{},{},{}] [{},{},{},{}]",
      origin,matrix.u32,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15]);
}

// A/C also render intermediate 1024x512 canvases and atlases. Correcting
// them as well as final presentation shrinks UI content multiple times.
void SwosAspectMatrixA(PPCRegister& name, PPCRegister& matrix) { SwosProjectionDiagnostic(0,name,matrix); }
void SwosAspectMatrixB(PPCRegister& name, PPCRegister& matrix) { SwosProjectionDiagnostic(1,name,matrix); SwosAspectMatrix(name,matrix); }
void SwosAspectMatrixC(PPCRegister& name, PPCRegister& matrix) { SwosProjectionDiagnostic(2,name,matrix); }

// Enhanced camera only. The viewport is embedded in its world surface;
// deriving width from unchanged height avoids cumulative widening on updates.
static uint32_t SwosWorldSurface(PPCRegister& camera) {
  if (!swos_guest_memory || camera.u32<0x10000 || camera.u32>0xBFFFFF80) return 0;
  const auto read=[](uint32_t at) {
    const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(at);
    return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);
  };
  if(read(camera.u32)!=0x82015B90 || read(camera.u32+4)!=0x04E84D74)return 0;
  const uint32_t surface=read(camera.u32+32);
  if(surface<0x10000 || surface>0xBFFFFF00 || read(surface)!=0x82015B30 ||
     read(surface+48)!=0x82015AA0)return 0;
  return surface;
}

// Called while CJC creates ALL game surfaces, before the world camera's
// zoom/clamp setup. Do not mutate one existing viewport: that leaves furniture,
// crowds, grass and player layers in different coordinate systems.
static thread_local uint32_t swos_layout_object=0;
static thread_local float swos_layout_original=0,swos_layout_expanded=0;
void SwosWorldLayoutBegin(PPCRegister&,PPCRegister&){
  if(REXCVAR_GET(swos_world_aspect)<=16.0/9.0)return;
  swos_wide_scene_prepared.store(false,std::memory_order_release);
  swos_wide_scene_stamp.store(0,std::memory_order_release);
  swos_layout_object=0;
}
extern "C" __declspec(dllexport) bool SwosQueryWorldAspect(uint32_t* width,uint32_t* height){
  if(!width||!height||!swos_wide_configured.load(std::memory_order_acquire))return false;
  // The runtime may infer the video mode from the HOST window when explicit
  // 1280x720 equals its defaults. Keep menus at their actual 16:9 geometry.
  *width=1280;*height=720;
  if(!swos_wide_scene_prepared.load(std::memory_order_acquire))return false;
  const auto stamp=swos_wide_scene_stamp.load(std::memory_order_acquire);
  if(!stamp||SwosReplayClock()-stamp>=250)return false;
  const auto aspect=swos_wide_aspect.load(std::memory_order_acquire);
  if(!aspect)return false;
  *width=uint32_t(aspect>>32);*height=uint32_t(aspect);return true;
}
void SwosPrepareWorldLayout(PPCRegister& stack,PPCRegister& object){
  const double aspect=REXCVAR_GET(swos_world_aspect);
  if(!(aspect>16.0/9.0&&aspect<=4.0)||!SwosReadableGuest(object.u32,1289)||
      swos_guest_memory->TranslateVirtual<const uint8_t*>(object.u32)[1288]!=1)return;
  auto* context=reinterpret_cast<PPCContext*>(reinterpret_cast<uint8_t*>(&stack)-offsetof(PPCContext,r1));
  const float height=float(context->f30.f64),previous=float(context->f29.f64);
  if(!std::isfinite(previous)||std::abs(height-256.0f)>0.01f||previous<319.0f||previous>1024.0f)return;
  if(swos_layout_object!=object.u32){swos_layout_object=object.u32;swos_layout_original=previous;}
  const float width=height*float(aspect);context->f29.f64=double(width);
  swos_layout_expanded=width;
  swos_wide_aspect.store((uint64_t(std::lround(aspect*720.0))<<32)|720u,std::memory_order_release);
  swos_wide_scene_prepared.store(true,std::memory_order_release);
  REXLOG_INFO("SWOS shared world layout: object={:08X} width {} -> {} height {}; all game surfaces constructed together",object.u32,previous,width,height);
}
// Preserve menu dimensions before each viewport caches its projection.
void SwosMenuLayoutWidth(PPCRegister& value){
  if(!swos_layout_object)return;
  for(float factor:{1.0f,1.1f})if(std::abs(value.f64-swos_layout_expanded*factor)<0.1){
    value.f64=double(swos_layout_original*factor);return;
  }
}
void SwosMenuLayoutOffset(PPCRegister& value){
  if(!swos_layout_object)return;
  for(float factor:{1.0f,1.1f})if(std::abs(value.f64-(swos_layout_expanded*factor-320.0f)*0.5f)<0.1){
    value.f64=double((swos_layout_original*factor-320.0f)*0.5f);return;
  }
}
void SwosFinishWorldLayout(PPCRegister& object){
  if(object.u32==swos_layout_object){
    REXLOG_INFO("SWOS shared world layout: menu constructor arguments preserved at {} logical width",swos_layout_original);
    swos_layout_object=0;
  }
}

void SwosWorldViewport(PPCRegister& camera) {
  const double aspect=REXCVAR_GET(swos_world_aspect);
  if(aspect<=16.0/9.0 || aspect>4.0)return;
  const uint32_t surface=SwosWorldSurface(camera);
  if(!surface)return;
  auto* p=swos_guest_memory->TranslateVirtual<uint8_t*>(surface+52);
  uint32_t height_bits=uint32_t(p[4])<<24|uint32_t(p[5])<<16|uint32_t(p[6])<<8|uint32_t(p[7]);
  float height; std::memcpy(&height,&height_bits,4);
  if(!(height>0.0f && height<2048.0f))return;
  const float width=float(height*aspect);
  uint32_t bits; std::memcpy(&bits,&width,4);
  p[0]=uint8_t(bits>>24);p[1]=uint8_t(bits>>16);p[2]=uint8_t(bits>>8);p[3]=uint8_t(bits);
  static unsigned reports=0;
  if(reports++<4)REXLOG_INFO("SWOS world viewport: camera={:08X} surface={:08X} width={} height={} aspect={}",camera.u32,surface,width,height,aspect);
}

void SwosWorldCameraClamp(PPCRegister& camera, PPCRegister& left) {
  if(REXCVAR_GET(swos_world_aspect)<=16.0/9.0)return;
  const uint32_t surface=SwosWorldSurface(camera);
  if(!surface)return;
  const auto read_float=[](uint32_t at) {
    const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(at);
    uint32_t bits=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);
    float value;std::memcpy(&value,&bits,4);return value;
  };
  const float zoom=read_float(camera.u32+40);
  if(!(zoom>0.0f))return;
  const float visible=read_float(surface+52)/zoom;
  const float bounds=read_float(surface+92);
  // A view wider than the stadium cannot satisfy both original edge clamps.
  // Center the excess around it instead of pinning to the far edge.
  if(visible>bounds && bounds>0.0f)left.f64=double((bounds-visible)*0.5f);
}

static void SwosDumpWorldLayout(uint32_t camera) {
  if(!REXCVAR_GET(swos_projection_diagnostics))return;
  const auto word=[](uint32_t at){const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(at);return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  struct Node{uint32_t address,parent;unsigned field,depth;};
  std::vector<Node> nodes={{camera,0,0,0}};std::set<uint32_t> seen={camera};
  for(uint32_t global:{0x824E30C8u,0x824ED914u})if(SwosReadableGuest(global,4)){
    const auto object=word(global);if(SwosReadableGuest(object,256)&&seen.insert(object).second)nodes.push_back({object,global,0,0});
  }
  for(size_t i=0;i<nodes.size()&&nodes.size()<96;i++){
    const auto node=nodes[i];if(node.depth>=2)continue;
    const unsigned bytes=node.depth==0?512:256;
    if(!SwosReadableGuest(node.address,bytes))continue;
    for(unsigned offset=4;offset<bytes&&nodes.size()<96;offset+=4){
      const auto child=word(node.address+offset);if(!SwosReadableGuest(child,256))continue;
      const auto table=word(child);if(table<0x82000400||table>=0x82071800||!SwosReadableGuest(table,16))continue;
      const auto method=word(table);if(method<0x82080000||method>=0x82490000)continue;
      if(seen.insert(child).second)nodes.push_back({child,node.address,offset,node.depth+1});
    }
  }
  std::filesystem::create_directories("logs");std::ofstream out(fmt::format("logs/swos-world-layout-{:08X}.json",camera));
  out<<"{\"readOnly\":true,\"camera\":\""<<fmt::format("{:08X}",camera)<<"\",\"nodes\":[";
  bool comma=false;
  for(const auto& node:nodes){if(!SwosReadableGuest(node.address,256))continue;if(comma)out<<',';comma=true;
    out<<"{\"address\":\""<<fmt::format("{:08X}",node.address)<<"\",\"vtable\":\""<<fmt::format("{:08X}",word(node.address))<<"\",\"parent\":\""<<fmt::format("{:08X}",node.parent)<<"\",\"parentField\":"<<node.field<<",\"words\":[";
    for(unsigned offset=0;offset<256;offset+=4){if(offset)out<<',';const auto bits=word(node.address+offset);float value;std::memcpy(&value,&bits,4);out<<"{\"offset\":"<<offset<<",\"hex\":\""<<fmt::format("{:08X}",bits)<<"\",\"float\":";if(std::isfinite(value))out<<value;else out<<"null";out<<'}';}out<<"]}";
  }
  out<<"]}\n";REXLOG_INFO("SWOS read-only world layout captured: {} objects, camera {:08X}",nodes.size(),camera);
}

void SwosCameraProbe(PPCRegister& camera) {
  if (!REXCVAR_GET(swos_projection_diagnostics) || !swos_guest_memory ||
      camera.u32 < 0x10000 || camera.u32 > 0xBFFFFF80) return;
  const auto read=[&](uint32_t at) {const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(at);
    return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);};
  const uint32_t table=read(camera.u32);
  // SetTargetSurface shares its implementation with unrelated classes. Only
  // camera instances should consume the bounded diagnostic capture slots.
  if(table != 0x82015B90)return;
  const uint32_t surface=read(camera.u32+32);
  // The shared setter also clears this field during camera construction.
  // Wait until a usable render surface exists before marking it captured.
  if(surface<0x10000 || surface>0xBFFFFF00)return;
  const uint32_t surface_table=read(surface);
  if(surface_table<0x82000400 || surface_table>0x826E4B00)return;
  static std::map<uint32_t,bool> seen;
  if (seen.size() >= 8 || !seen.emplace(camera.u32,true).second) return;
  SwosDumpWorldLayout(camera.u32);
  REXLOG_INFO("SWOS camera object {:08X} vtable {:08X}: methods {:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X}",
    camera.u32,table,read(table),read(table+4),read(table+8),read(table+12),read(table+16),read(table+20),read(table+24),read(table+28),read(table+32),read(table+36),read(table+40),read(table+44));
  std::ofstream out(fmt::format("logs/swos-camera-{:08X}.bin",camera.u32),std::ios::binary);
  out.write(reinterpret_cast<const char*>(swos_guest_memory->TranslateVirtual<const uint8_t*>(camera.u32)),128);
  if(surface>=0x10000 && surface<=0xBFFFFF00) {
    if(surface_table>=0x82000400 && surface_table<=0x826E4B00) {
      REXLOG_INFO("SWOS camera surface {:08X} vtable {:08X}: methods {:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X},{:08X}",
        surface,surface_table,read(surface_table),read(surface_table+4),read(surface_table+8),read(surface_table+12),read(surface_table+16),read(surface_table+20),read(surface_table+24),read(surface_table+28),read(surface_table+32),read(surface_table+36),read(surface_table+40),read(surface_table+44),read(surface_table+48),read(surface_table+52),read(surface_table+56),read(surface_table+60));
      std::ofstream surface_out(fmt::format("logs/swos-surface-{:08X}.bin",surface),std::ios::binary);
      surface_out.write(reinterpret_cast<const char*>(swos_guest_memory->TranslateVirtual<const uint8_t*>(surface)),256);
    }
  }
}

void SwosAspectMatrix(PPCRegister& name, PPCRegister& matrix) {
  const double aspect = REXCVAR_GET(swos_display_aspect);
  if (!swos_guest_memory || name.u32 != 0x82015778 || aspect <= 16.0 / 9.0 || aspect > 4.0) return;
  if (matrix.u32 < 0x10000 || matrix.u32 > 0xBFFFFFC0) return;
  static thread_local uint32_t copy_address = 0;
  if (!copy_address) copy_address = swos_guest_memory->SystemHeapAlloc(64);
  if (!copy_address) return;
  const auto* source = swos_guest_memory->TranslateVirtual<const uint8_t*>(matrix.u32);
  auto* destination = swos_guest_memory->TranslateVirtual<uint8_t*>(copy_address);
  std::memcpy(destination, source, 64);
  const float correction = float((16.0 / 9.0) / aspect);
  // Row-vector convention (mul(position, matViewProjection)): first column
  // contributes clip X. Preserve Y and clip W. The source matrix is untouched,
  // so repeated uploads cannot accumulate the correction.
  for (unsigned offset : {0u, 16u, 32u, 48u}) {
    uint32_t bits = uint32_t(source[offset]) << 24 | uint32_t(source[offset+1]) << 16 |
        uint32_t(source[offset+2]) << 8 | uint32_t(source[offset+3]);
    float value; std::memcpy(&value, &bits, 4); value *= correction;
    std::memcpy(&bits, &value, 4);
    destination[offset] = uint8_t(bits >> 24); destination[offset+1] = uint8_t(bits >> 16);
    destination[offset+2] = uint8_t(bits >> 8); destination[offset+3] = uint8_t(bits);
  }
  static unsigned reports = 0;
  if (reports++ < 6) REXLOG_INFO("SWOS aspect projection: target={} horizontal correction={} matrix={:08X}", aspect, correction, matrix.u32);
  matrix.u64 = copy_address;
}
