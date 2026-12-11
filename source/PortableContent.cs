using System;
using System.IO;
using System.IO.Compression;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

// Reuses the installer's STFS validation and SHD1 decoder. No installer is run.
static class PortableContent {
 internal static string Data(string root, string requested) {
  var path = requested ?? Environment.GetEnvironmentVariable("RECOMPLAUNCHER_DATA");
  if (String.IsNullOrWhiteSpace(path)) path = File.Exists(Path.Combine(root,"content.zip"))
   ? Path.Combine(root,"recompdata") : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"SWOS HD Edition","UserData");
  path=Path.GetFullPath(path); Directory.CreateDirectory(path); return path;
 }
 static readonly JavaScriptSerializer Json = new JavaScriptSerializer { MaxJsonLength=int.MaxValue };
 static Dictionary<string,object> Manifest(ZipArchive zip) {
  return Installer.Obj(Json.DeserializeObject(Encoding.UTF8.GetString(Installer.Read(zip,"manifest.json")))) ;
 }
 static string Output(string root, Dictionary<string,object> row) { return Installer.Safe(root,Installer.Str(row,"path")); }
 static bool Current(string root, string marker, string fingerprint, object[] files) {
  if (!File.Exists(marker) || File.ReadAllText(marker)!=fingerprint) return false;
  return files.All(v=>{var f=Installer.Obj(v);var p=Output(root,f);return File.Exists(p)&&Installer.Hash(File.ReadAllBytes(p))==Installer.Str(f,"sha256");});
 }
 internal static void Prepare(string root,string data,string game,Action<string> progress) {
  string payload=Path.Combine(root,"content.zip"),build=Path.Combine(data,"build");
  if (!File.Exists(payload)) throw new Exception("This build has no portable content payload. Use a complete portable release.");
  Directory.CreateDirectory(build);
  // A killed process releases this handle. A leftover lock file never blocks the next run.
  using(var guard=new FileStream(Path.Combine(build,"prepare.lock"),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None))
  using(var zip=ZipFile.OpenRead(payload)) {
   byte[] manifestBytes=Installer.Read(zip,"manifest.json");var manifest=Manifest(zip);
   var files=(object[])manifest["files"];string fingerprint=Installer.Hash(manifestBytes);
   string marker=Path.Combine(build,"prepared.json"), sourceZip=Path.Combine(build,"source.zip"), stage=Path.Combine(build,"prepare-stage");
   if(!String.IsNullOrEmpty(game)) {
    try {if(Installer.Hash(File.ReadAllBytes(game))!=Installer.Str(manifest,"romSha256"))throw new Exception("Choose the original, unmodified SWOS World Xbox 360 LIVE package (58410869).");}
    catch(Exception error){progress("wrong-input game "+error.Message.Replace('\n',' ').Replace('\r',' '));throw;}
   }
   if(Current(root,marker,fingerprint,files)){progress("progress 1 Already built");return;}
   File.Delete(marker);
   // Only this fixed staging directory is disposable; never touch saves or the selected copy.
   if(Directory.Exists(stage))Directory.Delete(stage,true);
   Directory.CreateDirectory(stage);
   Dictionary<string,byte[]> source;
   if(!String.IsNullOrEmpty(game)) {
    progress("progress 0.05 Checking original Xbox 360 LIVE package");
    try {
     var original=File.ReadAllBytes(game);
     if(Installer.Hash(original)!=Installer.Str(manifest,"romSha256"))throw new Exception("Choose the original, unmodified SWOS World Xbox 360 LIVE package (58410869), not an ISO, ZIP or extracted XEX.");
     source=Installer.Extract(original);
    } catch(Exception error) {progress("wrong-input game "+error.Message.Replace('\n',' ').Replace('\r',' '));throw;}
   } else {
    if(!File.Exists(sourceZip))throw new Exception("Original game data is missing. Set Up again and choose your SWOS World Xbox 360 LIVE package.");
    progress("progress 0.05 Reusing your locally retained game files");
    using(var cached=ZipFile.OpenRead(sourceZip))source=cached.Entries.ToDictionary(e=>e.FullName,e=>Installer.Read(cached,e.FullName),StringComparer.OrdinalIgnoreCase);
   }
   // Check every retained source used by the patch before changing the active content.
   foreach(var v in files){var f=Installer.Obj(v);byte[] b;if(!source.TryGetValue(Installer.Str(f,"source"),out b)||Installer.Hash(b)!=Installer.Str(f,"sourceSha256"))throw new Exception("Retained game data is incomplete or damaged. Set Up again with your original package.");}
   int n=0;
   foreach(var v in files){var f=Installer.Obj(v);var input=source[Installer.Str(f,"source")];var output=Installer.Str(f,"mode")=="copy"?input:Installer.Patch(input,Installer.Read(zip,Installer.Str(f,"entry")));
    if(Installer.Hash(output)!=Installer.Str(f,"sha256"))throw new Exception("HD content verification failed: "+Installer.Str(f,"path"));
    var target=Output(stage,f);Directory.CreateDirectory(Path.GetDirectoryName(target));File.WriteAllBytes(target,output);
    progress("progress "+(0.1+0.7*(++n)/files.Length).ToString("0.000",System.Globalization.CultureInfo.InvariantCulture)+" Preparing and checking HD content");
   }
   string next=Path.Combine(build,"source.next.zip");File.Delete(next);
   using(var retained=ZipFile.Open(next,ZipArchiveMode.Create))foreach(var pair in source){var e=retained.CreateEntry(pair.Key,CompressionLevel.Optimal);using(var s=e.Open())s.Write(pair.Value,0,pair.Value.Length);}
   if(File.Exists(sourceZip))File.Replace(next,sourceZip,null);else File.Move(next,sourceZip);
   foreach(var v in files){var f=Installer.Obj(v);var target=Output(root,f);Directory.CreateDirectory(Path.GetDirectoryName(target));File.Copy(Output(stage,f),target,true);}
   Directory.Delete(stage,true);
   // Last write only: interrupted preparations can never appear complete.
   File.WriteAllText(marker,fingerprint,new UTF8Encoding(false));progress("progress 1 HD content ready");
  }
 }
 internal static Dictionary<string,object> Settings(string data) {
  string file=Path.Combine(data,"settings.json");
  return File.Exists(file)?Installer.Obj(Json.DeserializeObject(File.ReadAllText(file))):new Dictionary<string,object>();
 }
 internal static string Setting(Dictionary<string,object> settings,string key,string fallback) {
  object value;return settings.TryGetValue(key,out value)?Convert.ToString(value,System.Globalization.CultureInfo.InvariantCulture):fallback;
 }
}
