// Native Xbox IDs, metadata and conditions belong to the player's original game.
// Recomp Achievements SDK bridge, following sdk/bridges/rexglue.cpp.
#include "swos_achievements.h"
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/achievement_manager.h>
#include <rex/ppc/context.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/logging.h>
#include <rl_achievements.h>
#include <mutex>
#include <cstdlib>
#include <fstream>
#include <numeric>
#include <set>
#include <stdexcept>
#include <thread>
#include <chrono>

namespace {
std::mutex sdk_mutex;
rex::system::AchievementManager* manager=nullptr;
rex::Runtime* live_runtime=nullptr;
rex::system::AchievementListenerHandle listener=0;
bool initialized=false;
class Pump final : public rex::ui::ImGuiDialog {
 public: explicit Pump(rex::ui::ImGuiDrawer* drawer):ImGuiDialog(drawer){}
 protected: void OnDraw(ImGuiIO&) override {
  std::lock_guard lock(sdk_mutex);if(initialized)rl_ach_frame();
 }
};
class Toast final : public rex::ui::AchievementNotificationDialog {
 std::unique_ptr<rex::ui::AchievementNotificationDialog> original_;
 public:
 Toast(rex::ui::ImGuiDrawer* drawer,std::unique_ptr<rex::ui::AchievementNotificationDialog> original)
  :AchievementNotificationDialog(drawer),original_(std::move(original)){}
 void Push(const rex::system::AchievementEvent& event) override {
  bool quiet;{std::lock_guard lock(sdk_mutex);quiet=initialized&&rl_ach_quiet_toasts();}
  if(!quiet&&original_)original_->Push(event);
 }
};
bool IsSaveOpen(uint32_t type,uint32_t flags){return type==1&&(flags&15)==3;}
void SaveLoaded(){std::lock_guard lock(sdk_mutex);if(initialized)rl_ach_save_loaded();}
}

void SwosInitializeAchievements(rex::Runtime* runtime,bool developer_session){
 manager=&runtime->kernel_state()->achievements();live_runtime=runtime;
 const auto catalog=manager->ListAchievements();unsigned score=0;
 {std::lock_guard lock(sdk_mutex);
  for(const auto& a:catalog){score+=a.gamerscore;rl_ach_native_define(a.id,a.label.c_str(),a.description.c_str(),a.gamerscore);}
  // Keep this bridge byte-identical in native/src and source/native.
  // Match the public RecompLauncher game key and the 1.0.6 release.
  // Native achievement metadata remains sourced from the player's own original game.
  rl_ach_set_info("swos-hd-edition","1.0.6");const bool connected=rl_ach_init("x360",nullptr,nullptr)!=0;initialized=true;
  if(developer_session)rl_ach_casual("developer_test");
  for(const auto& a:catalog)if(manager->IsUnlocked(a.id))rl_ach_native_earlier(a.id);
  REXLOG_INFO("SWOS Recomp Achievements: original catalog={} gamerscore={} connected={}",catalog.size(),score,connected);
 }
 listener=manager->RegisterUnlockCallback([](const rex::system::AchievementEvent& event){
  std::lock_guard lock(sdk_mutex);if(initialized)rl_ach_native(event.achievement.id);
 });
}
void SwosShutdownAchievements(){
 if(manager&&listener)manager->UnregisterCallback(listener);
 std::lock_guard lock(sdk_mutex);initialized=false;rl_ach_shutdown();listener=0;manager=nullptr;live_runtime=nullptr;
}
std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateAchievementPump(rex::ui::ImGuiDrawer* drawer){return std::make_unique<Pump>(drawer);}
std::unique_ptr<rex::ui::AchievementNotificationDialog> SwosWrapAchievementNotification(rex::ui::ImGuiDrawer* drawer,std::unique_ptr<rex::ui::AchievementNotificationDialog> original){return std::make_unique<Toast>(drawer,std::move(original));}

void SwosAchievementContentOpen(PPCRegister& content,PPCRegister& flags){
 // Before XamContentCreateEx: mark an existing save being opened, before its
 // asynchronous read can import progress. Creates/overwrites and other content
 // do not signal a load. A failed open conservatively marks the load window too.
 std::lock_guard lock(sdk_mutex);
 if(!initialized||!live_runtime||content.u32<0x10000||content.u32>0xBFFFFF00)return;
 const auto* p=live_runtime->memory()->TranslateVirtual<const uint8_t*>(content.u32+4);
 const uint32_t type=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
 if(IsSaveOpen(type,flags.u32))rl_ach_save_loaded();
}

void SwosTestAchievements(rex::Runtime& runtime){
 // Never fabricate an unlock in a player's session or personal profile.
 const char* test=std::getenv("RL_ACH_TEST");
 const char* session=std::getenv("RL_SESSION");
 const bool fake_session=session&&std::string(session).starts_with("swos-ach-test-");
 if(runtime.user_data_root().filename()!="achievement-engine-test"||!test||std::string(test)!="1"||(session&&!fake_session))throw std::runtime_error("Achievement test requires isolated achievement-engine-test data, RL_ACH_TEST=1 and no real RL_SESSION");
 auto& m=runtime.kernel_state()->achievements();const auto catalog=m.ListAchievements();
 std::set<unsigned> ids;unsigned score=0;for(const auto& a:catalog){ids.insert(a.id);score+=a.gamerscore;}
 if(catalog.size()!=12||ids.size()!=12||score!=200)throw std::runtime_error("Original SWOS achievement catalog mismatch");
 if(!IsSaveOpen(1,3)||!IsSaveOpen(1,0x13)||IsSaveOpen(1,2)||IsSaveOpen(1,4)||IsSaveOpen(2,3))throw std::runtime_error("Save-open filtering failed");
 // Existing and newly earned paths use the real manager, but only in this test profile.
 m.UnlockAchievement(catalog[0].id);SwosInitializeAchievements(&runtime,true);SaveLoaded();
 const auto earned=m.UnlockAchievement(catalog[1].id);
 const auto duplicate=m.UnlockAchievement(catalog[1].id);
 if(earned!=rex::system::AchievementUnlockResult::kUnlocked||duplicate!=rex::system::AchievementUnlockResult::kAlreadyUnlocked)throw std::runtime_error("Native callback/deduplication test failed; use a fresh isolated test profile");
 {std::lock_guard lock(sdk_mutex);rl_ach_frame();}
 // Include the SDK's two-second reconnect backoff in the channel test.
 if(fake_session)for(int n=0;n<350;++n){
  {std::lock_guard lock(sdk_mutex);rl_ach_frame();}
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
 }
 REXLOG_INFO("SWOS achievement test channel: fake={} connected={} quiet={}",fake_session,rl_ach_connected(),rl_ach_quiet_toasts());
 std::filesystem::create_directories(runtime.user_data_root());
 std::ofstream out(runtime.user_data_root()/"achievement-bridge.json");
 out<<"{\"catalog\":12,\"gamerscore\":200,\"uniqueIds\":12,\"saveOpenFiltering\":true,\"nativeCallbackAndDeduplication\":true,\"localTestOnly\":true,\"quietToasts\":"<<(rl_ach_quiet_toasts()?"true":"false")<<"}";
 out.close();SwosShutdownAchievements();std::exit(0);
}
