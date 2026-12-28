// swos - ReXGlue Recompiled Project
//
// Customize your app by overriding virtual hooks from rex::ReXApp.

#pragma once

#include <rex/rex_app.h>
#include <rex/filesystem.h>
#include <rex/system/flags.h>
#include <rex/runtime.h>
#include <rex/input/input_system.h>
#include <rex/input/device_assignment.h>
#include <rex/system/kernel_state.h>
#include <rex/system/user_module.h>
#include <fstream>
#include <rex/ui/imgui_dialog.h>
#include <cstdlib>
#include "swos_mod.h"
#include "swos_achievements.h"
void SwosInstallCrashProbe();
void SwosTestSaveBackend(rex::Runtime&);
void SwosTestCompetitionEngine(rex::Runtime&);
void SwosTestGraphicsEngine(rex::Runtime&);
void SwosValidateAppearanceRules();

REXCVAR_DEFINE_STRING(swos_dump_sections, "", "SWOS/Development", "Dump loaded guest sections and exit");
REXCVAR_DEFINE_STRING(swos_mod, "", "SWOS", "Local data profile (2026-27)");
REXCVAR_DEFINE_BOOL(swos_shared_controller, false, "SWOS/Input", "Route every connected gamepad to player one for single-player play");
REXCVAR_DEFINE_BOOL(swos_input_test, false, "SWOS/Development", "Run isolated multi-controller routing checks and exit");
REXCVAR_DEFINE_BOOL(swos_achievement_test, false, "SWOS/Development", "Run isolated offline native achievement bridge checks and exit");
REXCVAR_DEFINE_BOOL(swos_validate_mod_only, false, "SWOS/Development", "Validate and load data patch, then exit");
REXCVAR_DEFINE_STRING(swos_save_backend_test, "", "SWOS/Development", "Isolated content/VFS persistence integration test: create or read");
REXCVAR_DEFINE_BOOL(swos_competition_test, false, "SWOS/Development", "Run isolated original group-qualification code against synthetic standings");
REXCVAR_DEFINE_BOOL(swos_cup_seeding, false, "SWOS/Development", "Use generic group and knockout seeding for expanded modern national cups");
REXCVAR_DEFINE_BOOL(swos_hd, false, "SWOS/Display", "Use the separate HD surface texture profile");
REXCVAR_DEFINE_BOOL(swos_menu_test, false, "SWOS/Development", "Use the isolated unified menu profile and rounded classic panels");
REXCVAR_DEFINE_BOOL(swos_number_probe, false, "SWOS/Development", "Inspect number sprite registration without changing frames");
REXCVAR_DEFINE_BOOL(swos_extended_numbers, false, "SWOS/Development", "Experimental real shirt number sprites for 17 through 99");
REXCVAR_DEFINE_BOOL(swos_replay_corner, false, "SWOS/Display", "Anchor the original animated replay indicator to the output corner");
REXCVAR_DEFINE_BOOL(swos_replay_corner_preview, false, "SWOS/Development", "Preview replay corner placement without entering a replay");
REXCVAR_DEFINE_BOOL(swos_player_probe, false, "SWOS/Development", "Capture bounded read-only player draw/identity diagnostics");
REXCVAR_DEFINE_BOOL(swos_individual_hair, false, "SWOS/Development", "Apply named player hair overrides to verified individual palette slots");
REXCVAR_DEFINE_STRING(swos_hair_rules, "", "SWOS/Development", "Optional named hair-rule TSV path relative to project root");
REXCVAR_DEFINE_STRING(swos_appearance_rules, "", "SWOS/Development", "Optional independent player hair/skin RGB rules; empty preserves the confirmed palette");
REXCVAR_DEFINE_BOOL(swos_club_crests, false, "SWOS/Graphics", "Display registered club crests during matches");
REXCVAR_DEFINE_BOOL(swos_menu_crests, false, "SWOS/Graphics", "Display selected club crests in the classic menu side areas");
REXCVAR_DEFINE_STRING(swos_club_crest_assets, "mods/2026-27/crests", "SWOS/Development", "Club crest asset folder relative to project root");
REXCVAR_DEFINE_BOOL(swos_club_crests_preview, false, "SWOS/Development", "Preview the club crest atlas without a match");
REXCVAR_DEFINE_BOOL(swos_graphics_test, false, "SWOS/Development", "Run isolated independent hair/skin shader-palette integrity tests and exit");
REXCVAR_DEFINE_BOOL(swos_projection_diagnostics, false, "SWOS/Development", "Log distinct projection matrix shapes without changing the image");
REXCVAR_DEFINE_DOUBLE(swos_display_aspect, 0.0, "SWOS/Display", "Target display aspect (0 = original, e.g. 32/9 = 3.55555556)").range(0.0, 4.0);
REXCVAR_DEFINE_DOUBLE(swos_world_aspect, 0.0, "SWOS/Development", "Experimental shared Enhanced world layout; zero preserves original geometry").range(0.0, 4.0);
REXCVAR_DEFINE_STRING(swos_hair_palette_test, "off", "SWOS/Development", "Isolated Enhanced hair palette test: off, brown, auburn, or grey; not individual player assignments");

std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateReplayOverlay(rex::ui::ImGuiDrawer*,rex::ui::ImmediateDrawer*);
#include "swos_input_test.h"
std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateCrestOverlay(rex::ui::ImGuiDrawer*,rex::ui::ImmediateDrawer*);
class SwosApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<SwosApp>(new SwosApp(ctx, "swos",
        PPCImageConfig));
  }
  void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {
    achievement_pump_=SwosCreateAchievementPump(drawer);
    if(REXCVAR_GET(swos_club_crests)&&REXCVAR_GET(swos_hd))
      crest_overlay_=SwosCreateCrestOverlay(drawer,immediate_drawer());
    if(REXCVAR_GET(swos_replay_corner)&&REXCVAR_GET(swos_hd))
      replay_overlay_=SwosCreateReplayOverlay(drawer,immediate_drawer());
  }
  void OnShutdown() override { achievement_pump_.reset(); SwosShutdownAchievements(); crest_overlay_.reset(); replay_overlay_.reset(); }
  std::unique_ptr<rex::ui::AchievementNotificationDialog> CreateAchievementNotificationDialog() override {
    return SwosWrapAchievementNotification(imgui_drawer(),rex::ReXApp::CreateAchievementNotificationDialog());
  }

  void OnPreSetup(rex::RuntimeConfig& config) override {
    if (config.gpu_plugin.empty()) config.gpu_plugin = "xenos";
    REXCVAR_SET(license_mask, uint32_t{1});
    REXLOG_INFO("SWOS XBLA runtime license mask: {}", REXCVAR_GET(license_mask));
  }

  void OnConfigurePaths(rex::PathConfig& paths) override {
    const auto root = rex::filesystem::GetExecutableFolder().parent_path();
    if (paths.game_data_root.empty()) paths.game_data_root = root / "private" / "game";
    if (REXCVAR_GET(swos_mod) == "2026-27") paths.game_data_root = root / "mods" / "2026-27" / "game";
    if (REXCVAR_GET(swos_mod) == "2026-27" && REXCVAR_GET(swos_hd))
      paths.game_data_root = root / "mods" / "2026-27-hd" / "game";
    if (REXCVAR_GET(swos_mod) == "2026-27" && REXCVAR_GET(swos_menu_test))
      paths.game_data_root = root / "mods" / "2026-27-menu" / "game";
    if (REXCVAR_GET(user_data_root).empty()) paths.user_data_root = root / "userdata";
    if (REXCVAR_GET(swos_mod) == "2026-27" && REXCVAR_GET(user_data_root).empty()) paths.user_data_root /= "2026-27";
    if (REXCVAR_GET(cache_root).empty()) paths.cache_root = paths.user_data_root / "cache";
  }

  void OnPostSetup() override {
    {
      const auto iconPath=rex::filesystem::GetExecutableFolder().parent_path()/"assets"/"icons"/"swos-original-style-v2.ico";
      std::ifstream iconFile(iconPath,std::ios::binary);
      if(iconFile){std::vector<char> icon((std::istreambuf_iterator<char>(iconFile)),std::istreambuf_iterator<char>());if(!icon.empty())window()->SetIcon(icon.data(),icon.size());}
    }
    if(REXCVAR_GET(swos_shared_controller)) {
      auto* input=static_cast<rex::input::InputSystem*>(runtime()->input_system());
      input->SetDeviceAssignment(std::make_unique<rex::input::SharedAssignment>());
      REXLOG_INFO("SWOS controller routing: all connected gamepads share player one");
    } else {
      REXLOG_INFO("SWOS controller routing: separate gamepad slots for local multiplayer");
    }
    const auto buildFolder=rex::filesystem::GetExecutableFolder().filename().string();
    if(buildFolder.starts_with("bin-career-")) {
      window()->SetTitle("SWOS KARRIERE-DIAGNOSE - "+buildFolder);
      REXLOG_INFO("SWOS career diagnostic executable folder: {}",buildFolder);
    }
    SwosInstallCrashProbe();
    const auto dump_path = REXCVAR_GET(swos_dump_sections);
    if (!dump_path.empty()) {
      std::filesystem::create_directories(dump_path);
      const auto module = runtime()->kernel_state()->GetExecutableModule();
      for (const auto& section : module->xex_module()->binary_sections()) {
        if (!section.host_data || !section.virtual_size) continue;
        const auto file = std::filesystem::path(dump_path) /
            fmt::format("{:08X}-{}.bin", section.virtual_address, section.name);
        std::ofstream out(file, std::ios::binary);
        out.write(reinterpret_cast<const char*>(section.host_data), section.virtual_size);
        if (!out) throw std::runtime_error("Guest section dump failed");
      }
      std::exit(0);
    }
    if (REXCVAR_GET(swos_mod) == "2026-27") {
      const auto root = rex::filesystem::GetExecutableFolder().parent_path();
      SwosLoadDataMod(*runtime(), root / "mods" / "2026-27" / "engine-patch.bin");
      if (REXCVAR_GET(swos_validate_mod_only)) std::exit(0);
    }
    SwosValidateAppearanceRules();
    // Source-build acceptance trace, before isolated tests exit OnPostSetup.
    // This diagnostic is new to the public source build, not a legacy hook.
    REXLOG_INFO("SWOS source-build smoke options: scale={} post={} keyboard={} shared={}",
      rex::cvar::GetFlagByName("draw_resolution_scale_x"),
      rex::cvar::GetFlagByName("swap_post_effect"),
      rex::cvar::GetFlagByName("mnk_mode"),REXCVAR_GET(swos_shared_controller));
    if(REXCVAR_GET(swos_achievement_test))SwosTestAchievements(*runtime());
    if(REXCVAR_GET(swos_input_test))SwosTestControllerRouting(*runtime());
    if(REXCVAR_GET(swos_graphics_test))SwosTestGraphicsEngine(*runtime());
    if(!REXCVAR_GET(swos_save_backend_test).empty())SwosTestSaveBackend(*runtime());
    if(REXCVAR_GET(swos_competition_test))SwosTestCompetitionEngine(*runtime());
    SwosInitializeAchievements(runtime(),REXCVAR_GET(swos_player_probe)||REXCVAR_GET(swos_projection_diagnostics)||REXCVAR_GET(swos_number_probe));
    for (const auto* flag : {"async_shader_compilation", "render_target_path_d3d12",
                             "d3d12_bindless", "mnk_mode", "input_backend",
                             "readback_resolve", "audio_maxqframes", "audio_mute",
                             "video_mode_width", "video_mode_height", "resolution_scale",
                             "draw_resolution_scale_x", "draw_resolution_scale_y", "swos_display_aspect",
                             "present_letterbox", "swap_post_effect", "anisotropic_override", "swos_hd"}) {
      REXLOG_INFO("SWOS effective option {}={}", flag, rex::cvar::GetFlagByName(flag));
    }
  }

  // Override virtual hooks for customization:
  // void OnPostInitLogging() override {}
  // void OnPreSetup(rex::RuntimeConfig& config) override {}
  // void OnLoadXexImage(std::string& xex_image) override {}
  // void OnPostLoadXexImage() override {}
  // void OnPostSetup() override {}
  // void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {}
  // std::unique_ptr<rex::ui::ImGuiDialog> CreateAchievementsOverlay() override;
  // std::unique_ptr<rex::ui::AchievementNotificationDialog>
  // CreateAchievementNotificationDialog() override;
  // void OnShutdown() override {}
  // void OnConfigurePaths(rex::PathConfig& paths) override {}
 private:
  std::unique_ptr<rex::ui::ImGuiDialog> achievement_pump_;
  std::unique_ptr<rex::ui::ImGuiDialog> crest_overlay_;
  std::unique_ptr<rex::ui::ImGuiDialog> replay_overlay_;
};
