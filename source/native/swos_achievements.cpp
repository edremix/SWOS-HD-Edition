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
}¶âÚ$z{-®éÜj×°Ğ¢òò&Vf÷&R†Ô6öçFVçD7&VFTWƒ¢Ö&²âW†—7F–ær6fR&V–ær÷VæVBÂ&Vf÷&R—G0Ğ¢òò7–æ6‡&öæ÷W2&VB6â–×÷'B&öw&W72â7&VFW2ö÷fW'w&—FW2æB÷F†W"6öçFVç@Ğ¢òòFòæ÷B6–væÂÆöBâf–ÆVB÷Vâ6öç6W'fF—fVÇ’Ö&·2F†RÆöBv–æF÷rFöòàĞ¢7FC£¦Æö6µöwV&BÆö6²‡6Fµö×WFW‚“°Ğ¢–b‚–æ—F–Æ—¦VGÇÂÆ—fU÷'VçF–ÖWÇÆ6öçFVçBçS3#ÃƒÇÆ6öçFVçBçS3#ã„$ddddc—&WGW&ã°Ğ¢6öç7BWFò¢ÖÆ—fU÷'VçF–ÖRÓæÖVÖ÷'’‚’ÓåG&ç6ÆFUf—'GVÃÆ6öç7BV–çC…÷B£â†6öçFVçBçS3"³B“°Ğ¢6öç7BV–çC3%÷BG—S×V–çC3%÷B‡³Ò“ÃÃ#GÇV–çC3%÷B‡³Ò“ÃÃgÇV–çC3%÷B‡³%Ò“ÃÃ‡Ç³5Ó°Ğ¢–b„—56fT÷Vâ‡G—RÆfÆw2çS3"’—&Åö6…÷6fUöÆöFVB‚“°Ğ§ĞĞ Ğ§fö–B7v÷5FW7D6†–WfVÖVçG2‡&Wƒ£¥'VçF–ÖRb'VçF–ÖR—°Ğ¢òòæWfW"f'&–6FRâVæÆö6²–âÆ–W"w26W76–öâ÷"W'6öæÂ&öf–ÆRàĞ¢6öç7B6†"¢FW7C×7FC£¦vWFVçb‚%$Åô4…õDU5B"“°Ğ¢6öç7B6†"¢6W76–öã×7FC£¦vWFVçb‚%$Åõ4U54”ôâ"“°Ğ¢6öç7B&ööÂf¶U÷6W76–öã×6W76–öâbg7FC£§7G&–ær‡6W76–öâ’ç7F'G5÷v—F‚‚'7v÷2Ö6‚×FW7BÒ"“°Ğ¢–b‡'VçF–ÖRçW6W%öFF÷&ö÷B‚’æf–ÆVæÖR‚’Ò&6†–WfVÖVçBÖVæv–æR×FW7B'ÇÂFW7GÇÇ7FC£§7G&–ær‡FW7B’Ò#'ÇÂ‡6W76–öâbbf¶U÷6W76–öâ’—F‡&÷r7FC£§'VçF–ÖUöW'&÷"‚$6†–WfVÖVçBFW7B&WV—&W2—6öÆFVB6†–WfVÖVçBÖVæv–æR×FW7BFFÂ$Åô4…õDU5CÓæBæò&VÂ$Åõ4U54”ôâ"“°Ğ¢WFòbÓ×'VçF–ÖRæ¶W&æVÅ÷7FFR‚’Óæ6†–WfVÖVçG2‚“¶6öç7BWFò6FÆösÖÒäÆ—7D6†–WfVÖVçG2‚“°Ğ¢7FC£§6WCÇVç6–væVCâ–G3·Vç6–væVB66÷&SÓ¶f÷"†6öç7BWFòb¦6FÆör—¶–G2æ–ç6W'B†æ–B“·66÷&R³ÖævÖW'66÷&S·ĞĞ¢–b†6FÆörç6—¦R‚’Ó'ÇÆ–G2ç6—¦R‚’Ó'ÇÇ66÷&RÓ#—F‡&÷r7FC£§'VçF–ÖUöW'&÷"‚$÷&–v–æÂ5tõ26†–WfVÖVçB6FÆörÖ—6ÖF6‚"“°Ğ¢–b‚—56fT÷VâƒÃ2—ÇÂ—56fT÷VâƒÃƒ2—ÇÄ—56fT÷VâƒÃ"—ÇÄ—56fT÷VâƒÃB—ÇÄ—56fT÷Vâƒ"Ã2’—F‡&÷r7FC£§'VçF–ÖUöW'&÷"‚%6fRÖ÷Vâf–ÇFW&–ærf–ÆVB"“°Ğ¢òòW†—7F–æræBæWvÇ’V&æVBF‡2W6RF†R&VÂÖævW"Â'WBöæÇ’–âF†—2FW7B&öf–ÆRàĞ¢ÒåVæÆö6´6†–WfVÖVçB†6FÆöu³Òæ–B“µ7v÷4–æ—F–Æ—¦T6†–WfVÖVçG2‚g'VçF–ÖRÇG'VR“µ6fTÆöFVB‚“°Ğ¢6öç7BWFòV&æVCÖÒåVæÆö6´6†–WfVÖVçB†6FÆöu³Òæ–B“°Ğ¢6öç7BWFòGWÆ–6FSÖÒåVæÆö6´6†–WfVÖVçB†6FÆöu³Òæ–B“°Ğ¢–b†V&æVB×&Wƒ£§7—7FVÓ£¤6†–WfVÖVçEVæÆö6µ&W7VÇC£¦µVæÆö6¶VGÇÆGWÆ–6FR×&Wƒ£§7—7FVÓ£¤6†–WfVÖVçEVæÆö6µ&W7VÇC£¦´Ç&VG•VæÆö6¶VB—F‡&÷r7FC£§'VçF–ÖUöW'&÷"‚$æF—fR6ÆÆ&6²öFVGWÆ–6F–öâFW7Bf–ÆVC²W6Rg&W6‚—6öÆFVBFW7B&öf–ÆR"“°Ğ¢·7FC£¦Æö6µöwV&BÆö6²‡6Fµö×WFW‚“·&Åö6…ög&ÖR‚“·ĞĞ¢òò–æ6ÇVFRF†R4D²w2Gvò×6V6öæB&V6öææV7B&6¶öfb–âF†R6†ææVÂFW7BàĞ¢–b†f¶U÷6W76–öâ–f÷"†–çBãÓ¶ãÃ3S²²¶â—°Ğ¢·7FC£¦Æö6µöwV&BÆö6²‡6Fµö×WFW‚“·&Åö6…ög&ÖR‚“·ĞĞ¢7FC£§F†—5÷F‡&VC£§6ÆVWöf÷"‡7FC£¦6‡&öæó£¦Ö–ÆÆ—6V6öæG2ƒ’“°Ğ¢ĞĞ¢$U„Äôuô”ädò‚%5tõ26†–WfVÖVçBFW7B6†ææVÃ¢f¶S×·Ò6öææV7FVC×·ÒV–WC×·Ò"Æf¶U÷6W76–öâÇ&Åö6…ö6öææV7FVB‚’Ç&Åö6…÷V–WE÷Fö7G2‚’“°Ğ¢7FC£¦f–ÆW7—7FVÓ£¦7&VFUöF—&V7F÷&–W2‡'VçF–ÖRçW6W%öFF÷&ö÷B‚’“°Ğ¢7FC£¦ög7G&VÒ÷WB‡'VçF–ÖRçW6W%öFF÷&ö÷B‚’ò&6†–WfVÖVçBÖ'&–FvRæ§6öâ"“°Ğ¢÷WCÃÂ'µÂ&6FÆöuÂ#£"ÅÂ&vÖW'66÷&UÂ#£#ÅÂ'Væ—VT–G5Â#£"ÅÂ'6fT÷Väf–ÇFW&–æuÂ#§G'VRÅÂ&æF—fT6ÆÆ&6´æDFVGWÆ–6F–öåÂ#§G'VRÅÂ&Æö6ÅFW7DöæÇ•Â#§G'VRÅÂ'V–WEFö7G5Â#¢#ÃÂ‡&Åö6…÷V–WE÷Fö7G2‚“ò'G'VR#¢&fÇ6R"“ÃÂ'Ò#°Ğ¢÷WBæ6Æ÷6R‚“µ7v÷56‡WFF÷vä6†–WfVÖVçG2‚“·7FC£¦W†—Bƒ“°Ğ§ĞĞ 