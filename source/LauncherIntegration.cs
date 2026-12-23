using System;
using System.IO;
using System.Linq;
using System.Diagnostics;
using System.Collections.Generic;
using System.Text;
using System.Web.Script.Serialization;

static partial class Launcher {
 static string Argument(string[] args,string name) {
  for(int i=0;i<args.Length;i++){if(args[i].StartsWith(name+"=",StringComparison.Ordinal))return args[i].Substring(name.Length+1);if(args[i]==name&&i+1<args.Length)return args[i+1];}return null;
 }
 // Windows command-line quoting, including trailing slashes and embedded quotes.
 static string Quote(string value) {
  var b=new StringBuilder("\"");int slashes=0;
  foreach(char c in value){if(c=='\\'){slashes++;continue;}b.Append('\\',c=='"'?slashes*2+1:slashes);b.Append(c);slashes=0;}
  b.Append('\\',slashes*2);return b.Append('"').ToString();
 }
 static int Integrated(string[] args,string root,string data) {
  // A WinExe has no console code page; write UTF-8 directly to inherited pipes.
  Console.SetOut(new StreamWriter(Console.OpenStandardOutput(),new UTF8Encoding(false)){AutoFlush=true});
  Console.SetError(new StreamWriter(Console.OpenStandardError(),new UTF8Encoding(false)){AutoFlush=true});
  if(args.Contains("--prepare")){PortableContent.Prepare(root,data,Argument(args,"--game"),Console.WriteLine);return 0;}
  if(args.Contains("--help")){Console.WriteLine("SWOS HD Launcher: --prepare --game=<original LIVE package> [--data=<folder>], --play [--data=<folder>], --print-launch. Without arguments, opens the normal launcher. RecompLauncher uses RECOMPLAUNCHER_DATA.");return 0;}
  var s=PortableContent.Settings(data);
  string command=ConfiguredArguments(root,data,s);
  var exe=Path.Combine(root,"bin-hd-menu","swos.exe");
  if(args.Contains("--print-launch")){Console.WriteLine(new JavaScriptSerializer().Serialize(new{program=exe,arguments=command,workingDirectory=data}));return 0;}
  // Skip Easy Setup still starts this same shipped program. Never run a separate installer.
  if(File.Exists(Path.Combine(root,"content.zip")))PortableContent.Prepare(root,data,Argument(args,"--game"),Console.WriteLine);
  else if(!File.Exists(Path.Combine(root,"mods","2026-27-menu","game","default.xex")))throw new Exception("Game data is missing. Use the complete portable release and Set Up again.");
  var info=GameProcess(root,data,command);
  using(var game=Process.Start(info)){game.WaitForExit();return game.ExitCode;}
 }
 internal static string ConfiguredArguments(string root,string data,Dictionary<string,object> s,bool portable=true) {
  var presets=new[]{"1920x1080","2560x1440","3840x2160","3440x1440","5120x1440","1280x720"};
  int preset=Array.IndexOf(presets,PortableContent.Setting(s,"display","1920x1080"));if(preset<0)throw new Exception("Unknown display preset in settings.json.");
  string window=PortableContent.Setting(s,"window","auto");if(window!="auto"&&window!="fullscreen"&&window!="windowed")throw new Exception("Unknown window mode in settings.json.");
  Func<string,bool,bool> boolean=(key,fallback)=>{bool v;if(!Boolean.TryParse(PortableContent.Setting(s,key,fallback.ToString()),out v))throw new Exception("Invalid "+key+" setting.");return v;};
  bool fullscreen=window=="fullscreen"||(window=="auto"&&Environment.GetEnvironmentVariable("RECOMPLAUNCHER_MODE")=="bigpicture");
  return LaunchArguments(root,data,preset,fullscreen,boolean("fxaa",false),boolean("keyboard",false),boolean("shared_controller",true),portable,PortableContent.Setting(s,"render","720p"));
 }
 internal static ProcessStartInfo GameProcess(string root,string data,string command) {
  Directory.CreateDirectory(Path.Combine(data,"logs"));
  var exe=Path.Combine(root,"bin-hd-menu","swos.exe");
  File.WriteAllText(Path.Combine(data,"logs","launcher.log"),"Program: "+exe+Environment.NewLine+"Settings: "+Path.Combine(data,"settings.json")+Environment.NewLine+"Arguments: "+command+Environment.NewLine,new UTF8Encoding(false));
  var info=new ProcessStartInfo(exe,command){WorkingDirectory=data,UseShellExecute=false};
  info.EnvironmentVariables["SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS"]="0";
  return info;
 }
}
