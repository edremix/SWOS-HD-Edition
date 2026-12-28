#pragma once
#include <sstream>
static std::atomic<uint64_t> swos_crest_frame{0};
static std::atomic<uint64_t> swos_menu_crest_left{0},swos_menu_crest_right{0};
static std::atomic<uint64_t> swos_menu_competition{0};
static std::atomic<uint64_t> swos_menu_fixture{0};
static std::atomic<uint64_t> swos_menu_lineup{0};
static std::array<std::atomic<uint64_t>,256> swos_menu_table_rows{};
static std::array<std::atomic<uint64_t>,6> swos_menu_cup_rows{};
static std::atomic<bool> swos_menu_overlay_active{false};
static thread_local bool swos_menu_drawing=false;
static void SwosCrestLifetimeTrace(const char* event){
  static std::atomic<unsigned> count{0};
  if(count.fetch_add(1)>1500)return;
  REXLOG_WARN("SWOS crest lifetime: {} active={} drawing={} fixture={} lineup={} left={} right={} match={}",event,swos_menu_overlay_active.load(),swos_menu_drawing,swos_menu_fixture.load(),swos_menu_lineup.load(),swos_menu_crest_left.load(),swos_menu_crest_right.load(),swos_crest_frame.load());
}
void SwosMenuDrawComplete(){swos_menu_drawing=false;}
void SwosMenuOverlayEnd(){swos_menu_drawing=false;swos_menu_overlay_active.store(false,std::memory_order_release);}
// Unpack prepares the next menu while the previous framebuffer is still shown.
// Keep that frame's crests until DrawMenu publishes the replacement or the
// match loop starts. Clearing here removes badges from a still-visible roster.
void SwosMenuUnpackBegin(){SwosCrestLifetimeTrace("unpack-preserves-displayed-menu");}
// Called by the actual match loop, never by the shared player sprite renderer.
void SwosMatchSceneBegin(){if(swos_menu_overlay_active.load())SwosCrestLifetimeTrace("match-loop-before-clear");SwosMenuOverlayEnd();}
void SwosMenuOverlayBegin(){
  if(!REXCVAR_GET(swos_menu_crests)||!REXCVAR_GET(swos_hd))return;
  SwosMenuOverlayEnd();
  swos_menu_crest_left.store(0);swos_menu_crest_right.store(0);swos_menu_competition.store(0);
  swos_menu_fixture.store(0);swos_menu_lineup.store(0);swos_crest_frame.store(0);
  for(auto& row:swos_menu_table_rows)row.store(0);
  for(auto& row:swos_menu_cup_rows)row.store(0);
  swos_menu_overlay_active.store(true,std::memory_order_release);
  swos_menu_drawing=true;
}
static bool SwosMenuOverlayVisible(uint64_t value){return value&&swos_menu_overlay_active.load(std::memory_order_acquire);}
static constexpr unsigned swos_crest_missing=2047;
static std::filesystem::path SwosCrestRoot(){return rex::filesystem::GetExecutableFolder().parent_path()/REXCVAR_GET(swos_club_crest_assets); }
static const std::map<std::string,unsigned>& SwosCrestRegistry(){
  static const auto result=[](){
    std::map<std::string,unsigned> entries;
    std::ifstream input(SwosCrestRoot()/"registry.tsv");
    std::string line;
    while(std::getline(input,line)){
      if(!line.empty()&&line.back()=='\r')line.pop_back();
      const auto tab=line.find('\t');if(tab==std::string::npos)continue;
      const auto key=line.substr(0,tab),number=line.substr(tab+1);
      if(key.empty()||key.size()>16||number.empty()||number.size()>4||number.find_first_not_of("0123456789")!=std::string::npos)continue;
      const auto index=std::stoul(number);if(index<swos_crest_missing)entries.emplace(key,unsigned(index));
    }
    return entries;
  }();return result;
}
static unsigned SwosCrestIndex(const std::string& name){const auto& entries=SwosCrestRegistry();const auto found=entries.find(name);return found==entries.end()?swos_crest_missing:found->second;}
static unsigned SwosCompetitionLogoIndex(std::string text){
  for(auto& c:text)if(c>='a'&&c<='z')c=char(c-'a'+'A');
  while(!text.empty()&&(text.back()=='*'||text.back()==' '))text.pop_back();
  static const auto logos=[](){std::map<std::string,unsigned> result;std::ifstream in(SwosCrestRoot()/"competitions.tsv");std::string line;
    while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();const auto tab=line.find('\t');if(tab==std::string::npos)continue;const auto n=line.substr(tab+1);if(n.empty()||n.size()>4||n.find_first_not_of("0123456789")!=std::string::npos)continue;const auto index=std::stoul(n);if(tab>2&&index<swos_crest_missing)result.emplace(line.substr(0,tab),unsigned(index));}return result;}();
  for(const auto& [key,index]:logos){const auto at=text.find(key);if(at!=std::string::npos&&(at==0||text[at-1]==' '||text[at-1]=='-')&&(at+key.size()==text.size()||text[at+key.size()]==' '||text[at+key.size()]=='-'))return index;}
  return swos_crest_missing;
}
static uint64_t SwosMenuBytesRemaining(uint32_t p){
  if(p>=0x82490000&&p<0x826E4B4C)return 0x826E4B4Cull-p;
  if(swos_mod_blob_begin&&p>=swos_mod_blob_begin&&uint64_t(p)<uint64_t(swos_mod_blob_begin)+swos_mod_blob_size)return uint64_t(swos_mod_blob_begin)+swos_mod_blob_size-p;
  return 0;
}
static uint32_t SwosMenuTextAddress(const uint8_t* entry){
  const auto read=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  // Plain strings have their own pointer. Only string-table entries need the
  // renderer's resolved A0 pointer; other drawing can already have changed A0.
  if((unsigned(entry[34])<<8|entry[35])==2)return read(entry+38);
  return read(swos_guest_memory->TranslateVirtual<const uint8_t*>(0x824F2984));
}
// Two verified layouts: versus entries 2/V/4; competition fixture entries
// 12/-/13 with numeric result entries 14 and 15 (DIYSetTeamNamesAndResults).
// Read their own foreground pointers, never the transient A0 text register.
static bool SwosMenuFixtureCrests(uint32_t item){
  if(!swos_guest_memory||SwosMenuBytesRemaining(item)<56)return false;
  const auto word=[](const uint8_t* p){return unsigned(p[0])<<8|p[1];};
  const auto dword=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  const auto* current=swos_guest_memory->TranslateVirtual<const uint8_t*>(item);
  const unsigned ordinal=word(current+2);if(ordinal!=2&&ordinal!=4&&ordinal!=12&&ordinal!=13)return false;
  if(item<ordinal*56)return false;const auto first=item-ordinal*56;
  const bool versus=ordinal==2||ordinal==4;
  if(SwosMenuBytesRemaining(first)<(versus?5u:16u)*56)return false;
  const auto* entries=swos_guest_memory->TranslateVirtual<const uint8_t*>(first);
  const auto* left=entries+(versus?2:12)*56;
  const auto* right=entries+(versus?4:13)*56;
  const auto* separator=entries+(versus?3:11)*56;
  for(const auto* p:{left,right,separator})if(word(p+4)||word(p+34)!=2||dword(p+42))return false;
  const auto text=[&](const uint8_t* p){const auto address=dword(p+38);const auto size=std::min<uint64_t>(96,SwosMenuBytesRemaining(address));if(!size)return std::string{};const auto* chars=swos_guest_memory->TranslateVirtual<const char*>(address);const auto* end=static_cast<const char*>(std::memchr(chars,0,size_t(size)));if(!end)return std::string{};std::string value(chars,end);while(!value.empty()&&value.back()==' ')value.pop_back();while(!value.empty()&&value.front()==' ')value.erase(value.begin());return value;};
  if(text(separator)!=(versus?"V":"-"))return false;
  if(versus){if(word(left+20)>=word(separator+20)||word(separator+20)>=word(right+20)||word(left+22)!=word(right+22)||!word(left+24)||!word(right+24))return false;}
  else if(word(entries+14*56+34)!=6||word(entries+15*56+34)!=6)return false;
  const auto index=[&](const uint8_t* p){const auto value=text(p);return value.size()>=3&&value.size()<=19?SwosCrestIndex(value.substr(0,16)):swos_crest_missing;};
  swos_menu_fixture.store((SwosReplayClock()<<22)|index(left)|(uint64_t(index(right))<<11),std::memory_order_release);
  SwosCrestLifetimeTrace("fixture-published");
  return true;
}
// DIY_cupMenu has six 8-entry blocks beginning at 18. Each contains a
// centred label, two left names, two right names, two scores and a tie note.
// Capture the first leg once per pair; the second leg must not replace it.
static bool SwosMenuCupRowCrests(uint32_t item){
  if(!swos_guest_memory||SwosMenuBytesRemaining(item)<56)return false;
  const auto word=[](const uint8_t* p){return unsigned(p[0])<<8|p[1];};
  const auto dword=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  const auto* entry=swos_guest_memory->TranslateVirtual<const uint8_t*>(item);
  const unsigned ordinal=word(entry+2);
  if(ordinal<19||ordinal>61)return false;
  const unsigned offset=(ordinal-18)%8,row=(ordinal-18)/8;
  if((offset!=1&&offset!=3)||row>=swos_menu_cup_rows.size()||item<ordinal*56)return false;
  const auto first=item-ordinal*56;
  if(SwosMenuBytesRemaining(first)<(18+row*8+8)*56)return false;
  const auto* block=swos_guest_memory->TranslateVirtual<const uint8_t*>(first+(18+row*8)*56);
  const auto* left=block+56;const auto* right=block+3*56;
  if(word(block+34)!=2||word(block+4)||word(block+5*56+34)!=6||word(block+6*56+34)!=6)return false;
  if(word(left+20)>=word(block+20)||word(block+20)>=word(right+20)||word(left+22)!=word(right+22))return false;
  if((word(left+36)&0xC000)!=0x4000||(word(right+36)&0xC000)!=0x8000)return false;
  for(const auto* p:{left,right})if(word(p+4)||word(p+34)!=2||dword(p+42))return false;
  const auto index=[&](const uint8_t* p){
    const auto address=dword(p+38);const auto size=std::min<uint64_t>(20,SwosMenuBytesRemaining(address));
    if(!size)return swos_crest_missing;
    const auto* chars=swos_guest_memory->TranslateVirtual<const char*>(address);
    const auto* end=static_cast<const char*>(std::memchr(chars,0,size_t(size)));
    if(!end)return swos_crest_missing;
    std::string name(chars,end);while(!name.empty()&&name.back()==' ')name.pop_back();
    return name.size()>=3&&name.size()<=19?SwosCrestIndex(name.substr(0,16)):swos_crest_missing;
  };
  const auto l=index(left),r=index(right);
  swos_menu_cup_rows[row].store((SwosReplayClock()<<22)|l|(uint64_t(r)<<11),std::memory_order_release);
  return true;
}
// PlayMatchMenu: header entry 1; fixed USE MATCH TEAM entry 5 and COACH
// label entry 3. The header is updated by the guest when viewing opponents.
static bool SwosMenuLineupCrest(uint32_t item){
  if(!swos_guest_memory||SwosMenuBytesRemaining(item)<56)return false;
  const auto word=[](const uint8_t* p){return unsigned(p[0])<<8|p[1];};
  const auto dword=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  const auto* entry=swos_guest_memory->TranslateVirtual<const uint8_t*>(item);
  if(word(entry+2)!=1||word(entry+4)||word(entry+34)!=2||item<56||SwosMenuBytesRemaining(item-56)<6*56)return false;
  const auto* first=entry-56;
  const auto text=[&](const uint8_t* p){if(word(p+34)!=2)return std::string{};const auto address=dword(p+38),size=unsigned(std::min<uint64_t>(96,SwosMenuBytesRemaining(address)));if(!size)return std::string{};const auto* chars=swos_guest_memory->TranslateVirtual<const char*>(address);const auto* end=static_cast<const char*>(std::memchr(chars,0,size));if(!end)return std::string{};std::string value(chars,end);while(!value.empty()&&value.back()==' ')value.pop_back();while(!value.empty()&&value.front()==' ')value.erase(value.begin());return value;};
  if(text(first+5*56)!="USE MATCH TEAM"||!text(first+3*56).starts_with("COACH:"))return false;
  const auto name=text(entry);if(name.size()<3||name.size()>19)return false;
  swos_menu_lineup.store((SwosReplayClock()<<11)|SwosCrestIndex(name.substr(0,16)),std::memory_order_release);
  return true;
}
// The competition standings renderer reuses entry 32 for each club. Entry 31
// supplies its rank; entries 24/30 are PL/PTS and 33..39 are numeric stats.
static bool SwosMenuTableCrest(uint32_t item){
  if(!swos_guest_memory||SwosMenuBytesRemaining(item)<56)return false;
  const auto word=[](const uint8_t* p){return unsigned(p[0])<<8|p[1];};
  const auto dword=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
  const auto* row=swos_guest_memory->TranslateVirtual<const uint8_t*>(item);
  if(word(row+2)!=32||word(row+4)||word(row+34)!=2||item<32*56||SwosMenuBytesRemaining(item-32*56)<40*56)return false;
  const auto* first=row-32*56;
  const auto text=[&](const uint8_t* p){if(word(p+34)!=2)return std::string{};const auto address=dword(p+38),size=unsigned(std::min<uint64_t>(96,SwosMenuBytesRemaining(address)));if(!size)return std::string{};const auto* chars=swos_guest_memory->TranslateVirtual<const char*>(address);const auto* end=static_cast<const char*>(std::memchr(chars,0,size));if(!end)return std::string{};std::string value(chars,end);while(!value.empty()&&(value.back()==' '||value.back()=='*'))value.pop_back();return value;};
  if(word(first+24*56+4)||word(first+30*56+4)||text(first+24*56)!="PL"||text(first+30*56)!="PTS"||word(first+31*56+34)!=6)return false;
  for(unsigned i=33;i<40;i++)if(word(first+i*56+34)!=6)return false;
  const unsigned rank=word(first+31*56+38),y=word(row+22);
  if(!rank||rank>127||y>=swos_menu_table_rows.size())return false;
  const auto name=text(row);if(name.size()<3||name.size()>19)return false;
  const auto index=SwosCrestIndex(name.substr(0,16));
  swos_menu_table_rows[y].store((SwosReplayClock()<<18)|(uint64_t(rank)<<11)|index,std::memory_order_release);
  return true;
}
// Called after classic string/table resolution, before text layout. Menu entry
// offsets are verified in sub_8216B...: x20/y22/w24/h26, bg30, type34.
// Only the guest thread reads guest data; the host consumes atomic values.
void SwosMenuCrestText(PPCRegister& item){
  if(!REXCVAR_GET(swos_menu_crests)||!REXCVAR_GET(swos_hd)||!swos_guest_memory)return;
  const auto remaining=SwosMenuBytesRemaining;
  const auto valid=[&](uint32_t p,unsigned n){return remaining(p)>=n;};
  if(!valid(item.u32,46))return;
  const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(item.u32);
  const auto word=[](const uint8_t* b){return unsigned(b[0])<<8|b[1];};
  if(word(p+4)||!(word(p+34)==2||word(p+34)==4))return;
  SwosMenuFixtureCrests(item.u32);
  SwosMenuCupRowCrests(item.u32);
  SwosMenuLineupCrest(item.u32);
  SwosMenuTableCrest(item.u32);
  const auto read32=[](const uint8_t* b){return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];};
  // 4100 selects clubs (821C50F0); 9476 edits selected teams (821C6130).
  // Read the list maintained by AddTeamToBuffer (821C4700), rather than
  // guessing selection or side from reused panel colours or text registers.
  const auto selectionCallback=read32(p+42);
  if(selectionCallback==4100||selectionCallback==9476){
    const unsigned count=word(swos_guest_memory->TranslateVirtual<const uint8_t*>(0x82509E4C));
    const auto buffer=read32(swos_guest_memory->TranslateVirtual<const uint8_t*>(0x824AF270));
    unsigned selected[2]={swos_crest_missing,swos_crest_missing};
    if(count<=64&&(!count||valid(buffer,count*684))){
      unsigned side=0;
      for(unsigned i=0;i<count&&side<2;i++){
        const auto controls=*swos_guest_memory->TranslateVirtual<const uint8_t*>(buffer+i*684+4);
        // In the selected-teams overview, removing a team marks its controls
        // zero before the list is compacted. Keep the remaining order intact.
        if(selectionCallback==9476&&(controls==0||controls>3))continue;
        const auto* name=swos_guest_memory->TranslateVirtual<const char*>(buffer+i*684+5);
        const auto* end=static_cast<const char*>(std::memchr(name,0,19));
        if(end&&end-name>=3)selected[side]=SwosCrestIndex(std::string(name,std::min<size_t>(16,end-name)));
        ++side;
      }
    }
    const auto stamp=SwosReplayClock()<<11;
    swos_menu_crest_left.store(selected[0]==swos_crest_missing?0:stamp|selected[0],std::memory_order_release);
    swos_menu_crest_right.store(selected[1]==swos_crest_missing?0:stamp|selected[1],std::memory_order_release);
  }
  const uint32_t text=SwosMenuTextAddress(p);
  const auto available=std::min<uint64_t>(96,remaining(text));if(!available)return;
  const auto* chars=swos_guest_memory->TranslateVirtual<const char*>(text);
  const auto* end=static_cast<const char*>(std::memchr(chars,0,size_t(available)));if(!end||end-chars<3||end-chars>80)return;
  const auto competition=SwosCompetitionLogoIndex(std::string(chars,end));
  if(competition!=swos_crest_missing)swos_menu_competition.store((SwosReplayClock()<<11)|competition,std::memory_order_release);
}
void SwosMenuSelectedLogo(){
  if(!REXCVAR_GET(swos_menu_crests)||!REXCVAR_GET(swos_hd)||!swos_guest_memory)return;
  const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(0x8253DE9C);
  PPCRegister entry;entry.u64=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
  SwosMenuCrestText(entry);
}
void SwosUpdateClubCrests(unsigned slot){
  if(!REXCVAR_GET(swos_club_crests)||!REXCVAR_GET(swos_hd)||slot>=32)return;
  // The head-to-head roster draws mini players through the same renderer.
  // Animation continues after DrawMenu returns. Only the match loop may end
  // this menu scene; a sprite draw cannot establish which scene owns it.
  if(swos_menu_overlay_active.load(std::memory_order_acquire))return;
  static thread_local uint64_t checked=0;
  static thread_local unsigned left=swos_crest_missing,right=swos_crest_missing;
  const auto now=SwosReplayClock();
  if(!checked||now-checked>=500){
    left=SwosCrestIndex(SwosAppearanceTeamName(0));right=SwosCrestIndex(SwosAppearanceTeamName(16));checked=now;
  }
  swos_crest_frame.store((now<<22)|left|(uint64_t(right)<<11),std::memory_order_release);
}
class SwosCrestOverlay final:public rex::ui::ImGuiDialog{
 public:
  SwosCrestOverlay(rex::ui::ImGuiDrawer* drawer,rex::ui::ImmediateDrawer* immediate):ImGuiDialog(drawer),immediate_(immediate){
    std::ifstream input(SwosCrestRoot()/"atlas.rgba",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    const auto le=[&](unsigned at){return uint32_t(bytes[at])|uint32_t(bytes[at+1])<<8|uint32_t(bytes[at+2])<<16|uint32_t(bytes[at+3])<<24;};
    if(bytes.size()<12||std::memcmp(bytes.data(),"SWCR",4))return;
    width_=le(4);height_=le(8);
    if(!width_||!height_||width_%128||height_%128||width_>4096||height_>16384||bytes.size()!=12+size_t(width_)*height_*4){REXLOG_WARN("SWOS club crests: invalid atlas; overlay disabled");return;}
    rgba_.assign(bytes.begin()+12,bytes.end());
  }
 private:
  void OnDraw(ImGuiIO& io) override{
    if(!immediate_||rgba_.empty())return;
    if(!texture_)texture_=immediate_->CreateTexture(width_,height_,rex::ui::ImmediateTextureFilter::kLinear,false,rgba_.data());
    if(!texture_)return;
    const auto frame=swos_crest_frame.load(std::memory_order_acquire),now=SwosReplayClock();
    const bool preview=REXCVAR_GET(swos_club_crests_preview);
    const auto menuLeft=swos_menu_crest_left.load(std::memory_order_acquire),menuRight=swos_menu_crest_right.load(std::memory_order_acquire);
    const auto competition=swos_menu_competition.load(std::memory_order_acquire);
    const auto fixture=swos_menu_fixture.load(std::memory_order_acquire);
    const bool fixtureFresh=SwosMenuOverlayVisible(fixture);
    const auto lineup=swos_menu_lineup.load(std::memory_order_acquire);
    const bool lineupFresh=SwosMenuOverlayVisible(lineup);
    std::vector<uint64_t> tableRows;
    for(const auto& row:swos_menu_table_rows){const auto value=row.load(std::memory_order_acquire);if(SwosMenuOverlayVisible(value)&&tableRows.size()<24)tableRows.push_back(value);}
    const bool competitionFresh=SwosMenuOverlayVisible(competition);
    std::array<uint64_t,6> cupRows{};bool hasCupRows=false;
    for(unsigned i=0;i<cupRows.size();i++){const auto value=swos_menu_cup_rows[i].load(std::memory_order_acquire);if(SwosMenuOverlayVisible(value)&&((value&2047)!=swos_crest_missing||((value>>11)&2047)!=swos_crest_missing)){cupRows[i]=value;hasCupRows=true;}}
    const bool match=frame&&now-(frame>>22)<=250;
    const bool leftFresh=SwosMenuOverlayVisible(menuLeft),rightFresh=SwosMenuOverlayVisible(menuRight);
    static uint64_t lastState=~uint64_t(0);
    const uint64_t state=uint64_t(swos_menu_overlay_active.load())|(uint64_t(fixtureFresh)<<1)|(uint64_t(lineupFresh)<<2)|(uint64_t(match)<<3)|(uint64_t(!tableRows.empty())<<4)|(uint64_t(leftFresh)<<5)|(uint64_t(rightFresh)<<6)|(uint64_t(competitionFresh)<<7);
    if(state!=lastState){lastState=state;SwosCrestLifetimeTrace("overlay-visibility-changed");}
    if(!preview&&!match&&!hasCupRows&&tableRows.empty()&&!fixtureFresh&&!lineupFresh&&!leftFresh&&!rightFresh&&!competitionFresh)return;
    const auto content=SwosPresenterLayoutAccess::Read(SwosImmediatePresenterAccess::Read(immediate_),unsigned(io.DisplaySize.x),unsigned(io.DisplaySize.y));
    const float scale=content.height/720.f;
    const auto draw=[&](unsigned index,float x,float y,float size){
      if(index==swos_crest_missing||index>=(width_/128)*(height_/128))return;
      auto* list=ImGui::GetForegroundDrawList();
      list->AddRectFilled(ImVec2(x,y),ImVec2(x+size,y+size),IM_COL32(12,20,35,190),6.f*scale);
      const unsigned columns=width_/128;const float u=float((index%columns)*128)/float(width_),v=float((index/columns)*128)/float(height_);
      list->AddImage(reinterpret_cast<ImTextureID>(texture_.get()),ImVec2(x,y),ImVec2(x+size,y+size),ImVec2(u,v),ImVec2(u+128.f/float(width_),v+128.f/float(height_)));
    };
    if(preview){const unsigned count=std::min(36u,unsigned(SwosCrestRegistry().size()));const float top=(720.f-float((count+5)/6)*90.f)*.5f;for(unsigned i=0;i<count;i++)draw(i,content.x+content.width*.5f+(float(i%6)-3.f)*90.f*scale,content.y+(top+float(i/6)*90.f)*scale,76.f*scale);}
    else if(match){draw(frame&2047,content.x+96.f*scale,content.y+16.f*scale,48.f*scale);draw((frame>>11)&2047,content.x+content.width-96.f*scale,content.y+16.f*scale,48.f*scale);}
    else{if(competitionFresh)draw(competition&2047,content.x+16.f*scale,content.y+(hasCupRows?24.f:120.f)*scale,(hasCupRows?64.f:100.f)*scale);if(hasCupRows){for(unsigned i=0;i<cupRows.size();i++){if(!cupRows[i])continue;const float y=content.y+(140.f+72.f*float(i))*scale;draw(cupRows[i]&2047,content.x+24.f*scale,y,48.f*scale);draw((cupRows[i]>>11)&2047,content.x+content.width-72.f*scale,y,48.f*scale);}}else if(!tableRows.empty()){const unsigned half=(unsigned(tableRows.size())+1)/2;for(unsigned i=0;i<tableRows.size();i++){const bool right=i>=half;const float x=content.x+(right?content.width/scale-96.f:24.f)*scale,y=content.y+(240.f+float(right?i-half:i)*32.f)*scale;draw(tableRows[i]&2047,x,y,24.f*scale);const auto label=std::to_string((tableRows[i]>>11)&127);ImGui::GetForegroundDrawList()->AddText(nullptr,14.f*scale,ImVec2(x+29.f*scale,y+4.f*scale),IM_COL32(255,255,255,255),label.c_str());}}else if(fixtureFresh){draw(fixture&2047,content.x+24.f*scale,content.y+300.f*scale,72.f*scale);draw((fixture>>11)&2047,content.x+content.width-96.f*scale,content.y+300.f*scale,72.f*scale);}else if(lineupFresh){draw(lineup&2047,content.x+24.f*scale,content.y+300.f*scale,72.f*scale);}else{if(leftFresh)draw(menuLeft&2047,content.x+24.f*scale,content.y+300.f*scale,72.f*scale);if(rightFresh)draw(menuRight&2047,content.x+content.width-96.f*scale,content.y+300.f*scale,72.f*scale);}}
  }
  rex::ui::ImmediateDrawer* immediate_;
  unsigned width_=0,height_=0;
  std::vector<uint8_t> rgba_;
  std::unique_ptr<rex::ui::ImmediateTexture> texture_;
};
std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateCrestOverlay(rex::ui::ImGuiDrawer* drawer,rex::ui::ImmediateDrawer* immediate){return std::make_unique<SwosCrestOverlay>(drawer,immediate);}
