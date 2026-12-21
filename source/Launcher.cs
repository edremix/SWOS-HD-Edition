using System;using System.IO;using System.Diagnostics;using System.Drawing;using System.Windows.Forms;
static partial class Launcher {
 const string Title="Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix";
 [STAThread] static int Main(string[] args){
 var root=AppDomain.CurrentDomain.BaseDirectory;bool integrated=args.Length>0||Environment.GetEnvironmentVariable("RECOMPLAUNCHER")=="1";
 try{var data=PortableContent.Data(root,Argument(args,"--data"));
 if(integrated)return Integrated(args,root,data);
 Application.EnableVisualStyles();

 var f=new Form{Text="SWOS HD Edition Launcher",ClientSize=new Size(740,505),StartPosition=FormStartPosition.CenterScreen,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,Font=new Font("Segoe UI",10),Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath)};
 f.Controls.Add(new Label{Text=Title,Location=new Point(24,22),Size=new Size(690,64),Font=new Font("Segoe UI",16,FontStyle.Bold)});
 f.Controls.Add(new Label{Text="Display preset",Location=new Point(24,110),AutoSize=true});var preset=new ComboBox{Location=new Point(200,106),Size=new Size(400,30),DropDownStyle=ComboBoxStyle.DropDownList};preset.Items.AddRange(new object[]{"1920 x 1080 (16:9)","2560 x 1440 (16:9)","3840 x 2160 (16:9)","3440 x 1440 (21:9)","5120 x 1440 (32:9)","1280 x 720 (16:9)"});preset.SelectedIndex=0;f.Controls.Add(preset);
 f.Controls.Add(new Label{Text="Internal rendering",Location=new Point(24,154),AutoSize=true});var render=new ComboBox{Location=new Point(200,150),Size=new Size(490,30),DropDownStyle=ComboBoxStyle.DropDownList};render.Items.AddRange(new object[]{"720p — Performance (recommended)","1440p — Quality","2160p — Ultra (previous rendering quality)"});var renderModes=new[]{"720p","1440p","2160p"};var savedSettings=PortableContent.Settings(data);render.SelectedIndex=Math.Max(0,Array.IndexOf(renderModes,PortableContent.Setting(savedSettings,"render","720p")));f.Controls.Add(render);
 var fullscreen=new CheckBox{Text="Fullscreen",Location=new Point(200,200),AutoSize=true};var fxaa=new CheckBox{Text="FXAA edge smoothing",Location=new Point(350,200),AutoSize=true};f.Controls.Add(fullscreen);f.Controls.Add(fxaa);
 f.Controls.Add(new Label{Text="Controller mode",Location=new Point(24,246),AutoSize=true});var controller=new ComboBox{Location=new Point(200,242),Size=new Size(490,30),DropDownStyle=ComboBoxStyle.DropDownList};controller.Items.AddRange(new object[]{"Any connected gamepad — single player","Separate gamepads — local multiplayer"});controller.SelectedIndex=0;f.Controls.Add(controller);
 var keyboard=new CheckBox{Text="Enable keyboard emulation (optional)",Location=new Point(200,282),AutoSize=true,Checked=false};f.Controls.Add(keyboard);
 f.Controls.Add(new Label{Text="For higher frame rates, use 720p internal rendering and FXAA off.\nUltrawide retains side bars and the original pitch camera.",Location=new Point(24,330),Size=new Size(690,50)});
 var guide=new Button{Text="Setup guide",Location=new Point(24,400),Size=new Size(150,35)};guide.Click+=(s,e)=>Process.Start(new ProcessStartInfo(Path.Combine(root,"docs","SETUP.html")){UseShellExecute=true});f.Controls.Add(guide);
 var saves=new Button{Text="Open save folder",Location=new Point(190,400),Size=new Size(170,35)};saves.Click+=(s,e)=>Process.Start(new ProcessStartInfo(data){UseShellExecute=true});f.Controls.Add(saves);
 var start=new Button{Text="Play",Location=new Point(550,400),Size=new Size(150,45)};f.Controls.Add(start);f.Controls.Add(new Label{Text="Release 1.0.4 • Xbox controller recommended",Location=new Point(24,465),Size=new Size(690,25)});
 start.Click+=(s,e)=>{try{int i=preset.SelectedIndex;var exe=Path.Combine(root,"bin-hd-menu","swos.exe");if(!File.Exists(Path.Combine(root,"mods","2026-27-menu","game","default.xex"))){
 if(!File.Exists(Path.Combine(root,"content.zip")))throw new Exception("Game data is missing. Run the installer and select your original Xbox 360 package.");
 using(var pick=new OpenFileDialog{Title="Select original SWOS World Xbox 360 LIVE package",Filter="Xbox 360 package|*.*"}){if(pick.ShowDialog()!=DialogResult.OK)return;PortableContent.Prepare(root,data,pick.FileName,t=>{});}}

 string quality=renderModes[render.SelectedIndex];savedSettings["render"]=quality;File.WriteAllText(Path.Combine(data,"settings.json"),new System.Web.Script.Serialization.JavaScriptSerializer().Serialize(savedSettings));
 string command=LaunchArguments(root,data,i,fullscreen.Checked,fxaa.Checked,keyboard.Checked,controller.SelectedIndex==0,File.Exists(Path.Combine(root,"content.zip")),quality);
 Process.Start(new ProcessStartInfo(exe,command){WorkingDirectory=File.Exists(Path.Combine(root,"content.zip"))?data:Path.GetDirectoryName(exe),UseShellExecute=false});}catch(Exception error){MessageBox.Show(f,error.Message,"Unable to start game",MessageBoxButtons.OK,MessageBoxIcon.Error);}};Application.Run(f);return 0;
 }catch(Exception error){if(integrated)Console.Error.WriteLine(error.Message);else MessageBox.Show(error.Message,"Unable to start game");return 2;}
 }
 static int RenderScale(string render){switch(render){case "720p":return 1;case "1440p":return 2;case "2160p":return 3;default:throw new Exception("Unknown internal rendering preset in settings.json.");}}
 static string LaunchArguments(string root,string data,int i,bool fullscreen,bool fxaa,bool keyboard,bool shared,bool portable,string render="720p"){
 int[] widths={1920,2560,3840,3440,5120,1280},heights={1080,1440,2160,1440,1440,720};int scale=RenderScale(render);
 Directory.CreateDirectory(Path.Combine(data,"logs"));
 return "--swos_mod=2026-27 --swos_hd=true --swos_club_crests=true --swos_menu_crests=true --swos_menu_test=true --swos_individual_hair=true --swos_appearance_rules="+Quote(Path.Combine(root,"mods","2026-27","appearance-reviewed.tsv"))+" --swos_hair_rules="+Quote(Path.Combine(root,"mods","2026-27","appearance-hair.tsv"))+" --swos_extended_numbers=true --swos_replay_corner=true --swos_cup_seeding=true --swos_graphics_test=false --swos_player_probe=false --swos_projection_diagnostics=false --swos_display_aspect=0 --gpu_plugin=swos-hd --async_shader_compilation=false --input_backend=xinput --mnk_mode="+keyboard.ToString().ToLowerInvariant()+" --swos_shared_controller="+(shared?"true":"false")+" --video_mode_width=1280 --video_mode_height=720 --resolution_scale="+scale+" --draw_resolution_scale_x="+scale+" --draw_resolution_scale_y="+scale+" --present_letterbox=true --present_safe_area_x=100 --present_safe_area_y=100 --anisotropic_override=5 --window_width="+widths[i]+" --window_height="+heights[i]+" --fullscreen="+fullscreen.ToString().ToLowerInvariant()+" --swap_post_effect="+(fxaa?"fxaa":"none")+" --user_data_root="+Quote(portable?Path.Combine(data,"saves"):data)+" --cache_root="+Quote(Path.Combine(data,"cache"))+" --log_file="+Quote(portable?Path.Combine(data,"logs","swos.log"):Path.Combine(data,"swos.log"));
 }
}
