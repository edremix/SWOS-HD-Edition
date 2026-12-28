#pragma once
#include <optional>
#include <sstream>

// The Enhanced shader has separate hair (13,9,12) and skin (4,5,6)
// entries. Never edit the shared RGB palette to change an individual player.
struct SwosRgb { unsigned r,g,b; };
struct SwosAppearanceRule {
  std::optional<SwosRgb> hair,skin;
  bool bald=false;
};
static thread_local const SwosAppearanceRule* swos_current_appearance=nullptr;

static std::array<float,3> SwosAppearanceHsl(SwosRgb colour) {
  const float r=colour.r/255.0f,g=colour.g/255.0f,b=colour.b/255.0f;
  const float hi=std::max({r,g,b}),lo=std::min({r,g,b}),d=hi-lo,l=(hi+lo)*0.5f;
  float h=0,s=0;
  if(d>0){
    s=d/(1.0f-std::abs(2.0f*l-1.0f));
    h=hi==r?std::fmod((g-b)/d,6.0f):hi==g?(b-r)/d+2.0f:(r-g)/d+4.0f;
    h/=6.0f;if(h<0)h+=1.0f;
  }
  return {h-0.00195f,s-0.00195f,l};
}
static std::optional<SwosRgb> SwosParseAppearanceRgb(const std::string& text) {
  if(text=="keep")return std::nullopt;
  if(text.size()!=6||text.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)
    throw std::runtime_error("Appearance RGB must be six hexadecimal digits or keep");
  const auto value=std::stoul(text,nullptr,16);
  return SwosRgb{unsigned(value>>16),unsigned(value>>8)&255u,unsigned(value)&255u};
}
static const std::map<std::string,SwosAppearanceRule>& SwosAppearanceRules() {
  static const auto rules=[](){
    std::map<std::string,SwosAppearanceRule> result;
    const auto file=REXCVAR_GET(swos_appearance_rules);if(file.empty())return result;
    const auto root=rex::filesystem::GetExecutableFolder().parent_path();
    std::ifstream input(root/file);if(!input)throw std::runtime_error("Missing independent player appearance rules");
    std::string line;
    while(std::getline(input,line)){
      if(!line.empty()&&line.back()=='\r')line.pop_back();
      if(line.empty()||line.front()=='#')continue;
      std::istringstream row(line);std::string name,hair,skin,style,scope,extra;
      if(!std::getline(row,name,'\t')||!std::getline(row,hair,'\t')||!std::getline(row,skin,'\t')||!std::getline(row,style,'\t'))
        throw std::runtime_error("Incomplete independent appearance rule");
      const bool scoped=bool(std::getline(row,scope,'\t'));
      const auto key=scoped?name+'\t'+scope:name;
      if(std::getline(row,extra,'\t')||name.empty()||name.size()>23||(style!="keep"&&style!="bald")||
         (scoped&&(scope.empty()||scope.size()>16))||result.contains(key))
        throw std::runtime_error("Invalid or duplicate independent appearance rule");
      result.emplace(key,SwosAppearanceRule{SwosParseAppearanceRgb(hair),SwosParseAppearanceRgb(skin),style=="bald"});
    }
    REXLOG_INFO("SWOS independent player appearance rules loaded: {}",result.size());
    return result;
  }();return rules;
}
static const SwosAppearanceRule* SwosFindAppearanceRule(const std::map<std::string,SwosAppearanceRule>& rules,const std::string& name,const std::string& team) {
  auto found=rules.find(name+'\t'+team);
  if(found==rules.end())found=rules.find(name);
  return found==rules.end()?nullptr:&found->second;
}
static std::string SwosAppearanceTeamName(unsigned slot){
  if(slot>=32||!SwosReadableGuest(0x825433C4+(slot/16)*4,4))return {};
  const auto* p=swos_guest_memory->TranslateVirtual<const uint8_t*>(0x825433C4+(slot/16)*4);
  const uint32_t team=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
  if(!team||!SwosReadableGuest(team+22,17))return {};
  const char* text=swos_guest_memory->TranslateVirtual<const char*>(team+22);
  size_t size=0;while(size<16&&text[size])++size;
  return std::string(text,size);
}
static void SwosSelectAppearanceRule(uint32_t table) {
  swos_current_appearance=nullptr;
  if(REXCVAR_GET(swos_appearance_rules).empty()||table<0x824E50F0||table>=0x824E54F0||(table-0x824E50F0)%32)return;
  const auto slot=(table-0x824E50F0)/32;
  swos_current_appearance=SwosFindAppearanceRule(SwosAppearanceRules(),SwosPlayerName(slot),SwosAppearanceTeamName(slot));
}
static void SwosApplyAppearanceRule(uint32_t hues) {
  if(!swos_current_appearance||!SwosReadableGuest(hues,256))return;
  auto* data=swos_guest_memory->TranslateVirtual<uint8_t*>(hues);
  const auto put=[&](unsigned slot,SwosRgb rgb){const auto values=SwosAppearanceHsl(rgb);for(unsigned i=0;i<3;i++){uint32_t bits;std::memcpy(&bits,&values[i],4);for(unsigned b=0;b<4;b++)data[slot*16+i*4+b]=uint8_t(bits>>(24-8*b));}};
  const auto& rule=*swos_current_appearance;
  if(rule.skin){
    const auto c=*rule.skin;
    const auto shade=[&](float f){return SwosRgb{unsigned(std::clamp(std::lround(c.r*f),0l,255l)),unsigned(std::clamp(std::lround(c.g*f),0l,255l)),unsigned(std::clamp(std::lround(c.b*f),0l,255l))};};
    put(4,shade(0.64f));put(5,shade(0.84f));put(6,c);
  }
  if(rule.hair)for(unsigned slot:{13u,9u,12u})put(slot,*rule.hair);
  // Keep head silhouette and animation. This is a shaved-head palette, not
  // a new head mesh or a different hairstyle. Skin follows that player.
  if(rule.bald){std::memcpy(data+13*16,data+6*16,12);std::memcpy(data+9*16,data+6*16,12);std::memcpy(data+12*16,data+5*16,12);}
}
