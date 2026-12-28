using System;using System.IO;using System.Diagnostics;using System.Drawing;using System.Windows.Forms;
static partial class Launcher {
 const string Title="Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix";
 [STAThread] static int Main(string[] args){
 var root=AppDomain.CurrentDomain.BaseDirectory;bool integrated=Array.IndexOf(args,"--ui")<0&&(args.Length>0||Environment.GetEnvironmentVariable("RECOMPLAUNCHER")=="1");
 try{var data=PortableContent.Data(root,Argument(args,"--data"));
 if(integrated)return Integrated(args,root,data);
 Application.EnableVisualStyles();
 Application.SetCompatibleTextRenderingDefault(false);
 using(var window=new LauncherWindow(root,data))Application.Run(window);
 return 0;
 }catch(Exception error){if(integrated)Console.Error.WriteLine(error.Message);else MessageBox.Show(error.Message,"Unable to start game");return 2;}
 }
 static int RenderScale(string render){switch(render){case "720p":return 1;case "1440p":return 2;case "2160p":return 3;default:throw new Exception("Unknown internal rendering preset in settings.json.");}}
 static string LaunchArguments(string root,string data,int i,bool fullscreen,bool fxaa,bool keyboard,bool shared,bool portable,string render="720p"){
 int[] widths={1920,2560,3840,3440,5120,1280},heights={1080,1440,2160,1440,1440,720};int scale=RenderScale(render);
 Directory.CreateDirectory(Path.Combine(data,"logs"));
 string profile=File.Exists(Path.Combine(root,"source-profile.json"))
  ? "--game_data_root="+Quote(Path.Combine(root,"mods","2026-27-menu","game"))
  : "--swos_mod=2026-27 --swos_hd=true --swos_club_crests=true --swos_menu_crests=true --swos_menu_test=true --swos_individual_hair=true --swos_appearance_rules="+Quote(Path.Combine(root,"mods","2026-27","appearance-reviewed.tsv"))+" --swos_hair_rules="+Quote(Path.Combine(root,"mods","2026-27","appearance-hair.tsv"))+" --swos_extended_numbers=true --swos_replay_corner=true --swos_cup_seeding=true --swos_graphics_test=false --swos_player_probe=false --swos_projection_diagnostics=false";
 return profile+" --swos_display_aspect=0 --gpu_plugin=swos-hd --async_shader_compilation=false --input_backend=xinput --mnk_mode="+keyboard.ToString().ToLowerInvariant()+" --swos_shared_controller="+(shared?"true":"false")+" --video_mode_width=1280 --video_mode_height=720 --resolution_scale="+scale+" --draw_resolution_scale_x="+scale+" --draw_resolution_scale_y="+scale+" --present_letterbox=true --present_safe_area_x=100 --present_safe_area_y=100 --anisotropic_override=5 --window_width="+widths[i]+" --window_height="+heights[i]+" --fullscreen="+fullscreen.ToString().ToLowerInvariant()+" --swap_post_effect="+(fxaa?"fxaa":"none")+" --user_data_root="+Quote(portable?Path.Combine(data,"saves"):data)+" --cache_root="+Quote(Path.Combine(data,"cache"))+" --log_file="+Quote(portable?Path.Combine(data,"logs","swos.log"):Path.Combine(data,"swos.log"));
 }
}
