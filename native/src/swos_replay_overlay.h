#pragma once
#include <atomic>
#include <chrono>
#include <imgui.h>
#include <rex/ui/imgui_dialog.h>

static std::atomic<uint64_t> swos_replay_stamp{0};
static std::atomic<bool> swos_replay_overlay_ready{false};
static std::atomic<bool> swos_wide_scene_prepared{false};
static std::atomic<uint64_t> swos_wide_scene_stamp{0};
static std::atomic<uint64_t> swos_wide_aspect{0};
static std::atomic<bool> swos_wide_configured{false};
static uint64_t SwosReplayClock(){
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Only the replay animation IDs are intercepted. The guest retains its
// original animation timing; the host changes only the presentation location.
bool SwosReplayCorner(PPCRegister& image,PPCRegister& x,PPCRegister& y){
  if(!REXCVAR_GET(swos_replay_corner)||!REXCVAR_GET(swos_hd)||image.u32<1209||image.u32>1240)return false;
  swos_replay_stamp.store((SwosReplayClock()<<5)|(image.u32-1209),std::memory_order_release);
  static bool reported=false;if(!reported){reported=true;REXLOG_INFO("SWOS replay corner capture: frame={} original position={},{}",image.u32,x.s32,y.s32);}
  return swos_replay_overlay_ready.load(std::memory_order_acquire);
}

// Read the same letterbox geometry the presenter uses. Form base-member
// pointers in a derived access scope; invoke them on the actual Presenter.
// No downcast, private-memory inspection or GPU image readback is involved.
struct SwosPresenterLayoutAccess:rex::ui::Presenter{
  struct Rect {float x,y,width,height;};
  static Rect Read(rex::ui::Presenter* presenter,unsigned width,unsigned height){
    Rect result{0,0,float(width),float(height)};if(!presenter||!width||!height)return result;
    const auto consume=&SwosPresenterLayoutAccess::ConsumeGuestOutput;
    const auto calculate=&SwosPresenterLayoutAccess::GetGuestOutputPaintFlow;
    uint32_t mailbox;GuestOutputProperties properties;GuestOutputPaintConfig config;
    {auto lock=(presenter->*consume)(mailbox,&properties,&config);}
    if(mailbox==UINT32_MAX)return result;
    const auto flow=(presenter->*calculate)(properties,width,height,16384,16384,config);
    if(!flow.effect_count)return result;
    const auto size=flow.effect_output_sizes[flow.effect_count-1];
    return {float(flow.output_x),float(flow.output_y),float(size.first),float(size.second)};
  }
};
struct SwosImmediatePresenterAccess:rex::ui::ImmediateDrawer{
  static rex::ui::Presenter* Read(rex::ui::ImmediateDrawer* drawer){
    if(!drawer)return nullptr;
    const auto getter=&SwosImmediatePresenterAccess::presenter;
    return (drawer->*getter)();
  }
};
class SwosReplayOverlay final:public rex::ui::ImGuiDialog{
 public:
  SwosReplayOverlay(rex::ui::ImGuiDrawer* drawer,rex::ui::ImmediateDrawer* immediate,rex::ui::Presenter* presenter):ImGuiDialog(drawer),immediate_(immediate),presenter_(presenter){
    const auto file=rex::filesystem::GetExecutableFolder().parent_path()/"mods/2026-27-menu/game/data/grafs/enhanced/SOCCER_2.dds";
    std::ifstream input(file,std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    const auto le=[&](unsigned at){return uint32_t(bytes[at])|uint32_t(bytes[at+1])<<8|uint32_t(bytes[at+2])<<16|uint32_t(bytes[at+3])<<24;};
    if(bytes.size()!=128+640*512*4||std::memcmp(bytes.data(),"DDS ",4)||le(12)!=512||le(16)!=640||le(84)!=0||le(88)!=32||le(92)!=0x00FF0000||le(100)!=0xFF){
      REXLOG_WARN("SWOS replay corner: unexpected atlas; retaining original indicator");return;
    }
    rgba_.resize(640*512*4);
    for(size_t at=0;at<rgba_.size();at+=4){rgba_[at]=bytes[128+at+2];rgba_[at+1]=bytes[128+at+1];rgba_[at+2]=bytes[128+at];rgba_[at+3]=bytes[128+at+3];}
  }
  ~SwosReplayOverlay() override {swos_replay_overlay_ready.store(false,std::memory_order_release);}
 private:
  void OnDraw(ImGuiIO& io) override{
    if(!immediate_||rgba_.empty())return;
    if(!texture_){
      texture_=immediate_->CreateTexture(640,512,rex::ui::ImmediateTextureFilter::kLinear,false,rgba_.data());
      swos_replay_overlay_ready.store(bool(texture_),std::memory_order_release);
    }
    if(!texture_)return;
    const auto now=SwosReplayClock(),stamp=swos_replay_stamp.load(std::memory_order_acquire);
    const bool preview=REXCVAR_GET(swos_replay_corner_preview);
    if(!preview&&(!stamp||now-(stamp>>5)>250))return;
    const unsigned frame=preview?(now/40)%32:stamp&31;
    const auto content=SwosPresenterLayoutAccess::Read(presenter_,unsigned(io.DisplaySize.x),unsigned(io.DisplaySize.y));
    const float scale=content.height/720.f;
    const float x=std::max(0.f,content.x)+48.f*scale,y=std::max(0.f,content.y)+16.f*scale;
    const float left=float((frame%8)*64+16),top=float((frame/8)*50+40);
    ImGui::GetForegroundDrawList()->AddImage(reinterpret_cast<ImTextureID>(texture_.get()),
      ImVec2(x,y),ImVec2(x+36.f*scale,y+46.f*scale),
      ImVec2(left/640.f,top/512.f),ImVec2((left+36.f)/640.f,(top+46.f)/512.f));
    if(last_width_!=io.DisplaySize.x||last_height_!=io.DisplaySize.y||last_content_x_!=content.x||last_content_y_!=content.y||last_content_width_!=content.width||last_content_height_!=content.height){
      last_width_=io.DisplaySize.x;last_height_=io.DisplaySize.y;
      last_content_x_=content.x;last_content_y_=content.y;last_content_width_=content.width;last_content_height_=content.height;
      REXLOG_INFO("SWOS replay content corner: output={}x{} content={},{},{}x{} position={},{} size={}x{}",last_width_,last_height_,content.x,content.y,content.width,content.height,x,y,36.f*scale,46.f*scale);
    }
  }
  rex::ui::ImmediateDrawer* immediate_;
  rex::ui::Presenter* presenter_;
  std::vector<uint8_t> rgba_;
  std::unique_ptr<rex::ui::ImmediateTexture> texture_;
  float last_width_=0,last_height_=0;
  float last_content_x_=-1,last_content_y_=-1,last_content_width_=0,last_content_height_=0;
};
std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateReplayOverlay(rex::ui::ImGuiDrawer* drawer,rex::ui::ImmediateDrawer* immediate){
  return std::make_unique<SwosReplayOverlay>(drawer,immediate,SwosImmediatePresenterAccess::Read(immediate));
}
